#include "Engine.h"

#include <cstring>

namespace ur
{
int paramIndex (const char* id)
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i)
        if (std::strcmp (d[i].id, id) == 0) return i;
    return -1;
}

namespace
{
// Wooden body: the air resonance and the first plate modes of a double bass, scaled by size.
constexpr float kModeHz[kBodyModes] = { 62.0f, 104.0f, 148.0f, 214.0f, 318.0f, 470.0f };
constexpr float kModeGain[kBodyModes] = { 0.60f, 0.48f, 0.38f, 0.30f, 0.22f, 0.15f };
constexpr float kModeQ[kBodyModes] = { 6.5f, 9.0f, 9.0f, 10.0f, 10.0f, 8.0f };
} // namespace

Engine::Engine()
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) values[(size_t) i] = d[i].def;
    settingsFromParams();
}

void Engine::prepare (double sampleRate, int)
{
    fs = sampleRate > 0 ? sampleRate : 48000.0;
    for (auto& s : strings) s.prepare (fs);
    micHp.setHz (fs, 55.0);
    pickLp1.setHz (fs, 420.0);
    pickLp2.setHz (fs, 600.0);
    airHp.setHz (fs, 900.0);
    shelf.setHz (fs, 110.0);
    smCoef = expCoef (fs, 8.0);
    reset();
}

void Engine::reset()
{
    for (auto& s : strings) s.reset();
    cur = 0; numHeld = 0; finger = 0;
    sampleClock = 0; lastPluckAt = -1.0e12;
    settingsFromParams();
    shownBody = -1;
    updateBody (values[BodySize]);
    for (auto& m : modes) m.reset();
    micHp.z = airHp.z = pickLp1.z = pickLp2.z = shelf.z = 0;
    blendSm = values[Blend]; boostSm = values[LowBoost]; outSm = dbToGain (values[Output]);
    bendSm = bendTarget = 0;
    scope.fill (0.0f);
}

void Engine::settingsFromParams()
{
    ss.pluckPos = values[PluckPos]; ss.strength = values[Strength]; ss.fingerNoise = values[FingerNoise];
    ss.sustainS = values[Sustain]; ss.releaseMs = values[Release]; ss.slideMs = values[Slide];
}

void Engine::updateBody (float size)
{
    if (size == shownBody) return;
    shownBody = size;
    const double scale = 1.15 - 0.35 * size;   // bigger body, lower modes
    for (int k = 0; k < kBodyModes; ++k)
    {
        modes[(size_t) k].set (fs, kModeHz[k] * scale, kModeQ[k]);
        modeGain[(size_t) k] = kModeGain[k] * (k < 2 ? 0.5f + 1.1f * size : 1.15f - 0.6f * size);   // big body: more boom, less box
    }
}

double Engine::noteFor (int midiNote) const { return midiNote + 12.0 * values[Octave]; }

bool Engine::isGhostVelocity (float velocity) const
{
    return velocity < values[Ghost] * 0.5f;   // Ghost at 100%: everything under velocity 64 is a muted note
}

void Engine::handle (const MidiEvent& e)
{
    switch (e.type)
    {
        case MidiEvent::NoteOn:
        {
            for (int i = 0; i < numHeld; ++i)
                if (held[(size_t) i] == e.note)
                {
                    for (int j = i; j < numHeld - 1; ++j) held[(size_t) j] = held[(size_t) j + 1];
                    --numHeld; break;
                }
            const bool overlap = numHeld > 0 && strings[(size_t) cur].gated();
            if (numHeld == (int) held.size())
            {
                for (int j = 0; j < numHeld - 1; ++j) held[(size_t) j] = held[(size_t) j + 1];
                --numHeld;
            }
            held[(size_t) numHeld++] = e.note;
            const double target = noteFor (e.note);
            uiNote.store (e.note);

            if (overlap)   // legato: slide on the string, no new pluck
            {
                strings[(size_t) cur].slideTo (target, ss);
                break;
            }

            // fast repeats alternate index and middle finger; a pause resets to the index finger
            const double windowSamples = values[RollWindow] * 0.001 * fs;
            finger = (nowSample - lastPluckAt < windowSamples) ? finger ^ 1 : 0;
            lastPluckAt = nowSample;

            const bool ghost = isGhostVelocity (e.value);
            auto* s = &strings[(size_t) cur];
            if (s->active() && std::abs (s->currentPitch() - target) < 0.01)
                s->pluck (target, e.value, finger, ghost, 0.35f, ss);   // same string again: re-pluck it while it moves
            else
            {
                if (s->active()) { s->release (ss); cur ^= 1; s = &strings[(size_t) cur]; }
                s->pluck (target, e.value, finger, ghost, 0.02f, ss);
            }
            uiFinger.store (finger);
            uiGhost.store (ghost);
            break;
        }
        case MidiEvent::NoteOff:
        {
            int idx = -1;
            for (int i = 0; i < numHeld; ++i) if (held[(size_t) i] == e.note) { idx = i; break; }
            if (idx < 0) break;
            const bool wasTop = idx == numHeld - 1;
            for (int j = idx; j < numHeld - 1; ++j) held[(size_t) j] = held[(size_t) j + 1];
            --numHeld;
            if (numHeld == 0) strings[(size_t) cur].release (ss);
            else if (wasTop) strings[(size_t) cur].slideTo (noteFor (held[(size_t) numHeld - 1]), ss);   // slide back down
            break;
        }
        case MidiEvent::Bend: bendTarget = e.value * values[BendRange]; break;
        case MidiEvent::ModWheel: break;
        case MidiEvent::AllOff: numHeld = 0; for (auto& s : strings) s.release (ss); break;
    }
}

void Engine::process (float* outL, float* outR, int n, const MidiEvent* events, int numEvents)
{
    settingsFromParams();
    updateBody (values[BodySize]);
    const float blendT = values[Blend], boostT = values[LowBoost], outT = dbToGain (values[Output]);

    int ev = 0, w = scopeWrite.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        while (ev < numEvents && events[ev].offset <= i) { nowSample = sampleClock + i; handle (events[ev++]); }
        blendSm = blendT + (blendSm - blendT) * smCoef;
        boostSm = boostT + (boostSm - boostT) * smCoef;
        outSm = outT + (outSm - outT) * smCoef;
        bendSm = bendTarget + (bendSm - bendTarget) * smCoef;

        float n0, n1;
        const float x = strings[0].render (ss, bendSm, n0) + strings[1].render (ss, bendSm, n1);
        const float noise = n0 + n1;

        // mic: the string plus the wooden body and the finger noise, lows a little lean
        float body = 0;
        for (int k = 0; k < kBodyModes; ++k) body += modes[(size_t) k].process (x) * modeGain[(size_t) k];
        const float mic = 0.5f * micHp.hp (x) + body + 1.6f * airHp.hp (x) + noise;

        // pickup: the bridge signal only, rounded off and gently squashed
        float pk = pickLp2.lp (pickLp1.lp (x)) * 1.7f;
        pk = fastTanh (pk * 1.2f) / 1.2f + noise * 0.2f;

        float y = mic + (pk - mic) * blendSm;
        y += (std::pow (10.0f, boostSm / 20.0f) - 1.0f) * shelf.lp (y);
        y = fastTanh (y * outSm * 1.1f) / 1.1f;

        outL[i] = y;
        if (outR != nullptr && outR != outL) outR[i] = y;
        scope[(size_t) w] = y; w = (w + 1) & (kScopeSize - 1);
    }
    while (ev < numEvents) { nowSample = sampleClock + n; handle (events[ev++]); }
    scopeWrite.store (w, std::memory_order_release);
    sampleClock += n;
    uiGate.store (strings[(size_t) cur].gated());
}

void Engine::copyScope (float* dest, int count) const
{
    count = std::min (count, kScopeSize);
    const int w = scopeWrite.load (std::memory_order_acquire);
    for (int i = 0; i < count; ++i) dest[i] = scope[(size_t) ((w - count + i + kScopeSize) & (kScopeSize - 1))];
}
} // namespace ur
