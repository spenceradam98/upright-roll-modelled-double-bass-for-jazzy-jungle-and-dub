// One plucked double-bass string: a digital waveguide (fractional delay line + loss filter)
// excited by a finger-shaped pulse, with the pluck position as a comb on the excitation.
// The string keeps vibrating when it is plucked again, so repeated notes sound like a finger
// stopping and re-plucking a moving string rather than a sample restarting.
#pragma once

#include "Dsp.h"

#include <array>
#include <vector>

namespace ur
{
struct StringSettings
{
    float pluckPos = 0.2f;     // fraction of the string from the bridge
    float strength = 0.55f;    // 0 soft, round thumb .. 1 hard, bright dig-in
    float fingerNoise = 0.35f;
    float sustainS = 2.8f;     // T60 of the fundamental while the note is held
    float releaseMs = 140;     // T60 once the finger lifts
    float slideMs = 90;
};

class StringVoice
{
public:
    static constexpr int kBuf = 16384;   // > one period of MIDI 12 at 192 kHz

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        buf.assign ((size_t) kBuf, 0.0f);
        flick.set (fs, 2600.0, 1.4);
        squeak.set (fs, 1700.0, 2.5);
        lift.set (fs, 900.0, 1.8);
        dc.setHz (fs, 15.0);
        contactCoef = expCoef (fs, 2.0);
        updateRates();
        reset();
    }

    void reset()
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        w = 0; lp = 0; scale = 1; scaleTarget = 1;
        excPos = -1; excDelay = 0; env = 0;
        sounding = false; gate = false; ghost = false;
        pitch = target = 36; slideRate = 0; shownPitch = -1000; attackBend = 0;
        flickEnv = squeakLevel = liftEnv = 0;
        flick.reset(); squeak.reset(); lift.reset(); dc.z = 0;
    }

    // A new pluck. keep = how much of the current vibration survives the finger
    // touching the string first (0 = fully stopped).
    void pluck (double note, float velocity, int finger, bool isGhost, float keep, const StringSettings& s)
    {
        const bool wasSounding = sounding && env > 1.0e-5f;
        pitch = target = note; slideRate = 0;
        gate = true; ghost = isGhost; sounding = true;
        vel = velocity;

        // finger 0 = index, finger 1 = middle: a little further from the bridge, a slightly
        // wider, softer pad and a touch less force. Enough that alternating rolls don't repeat.
        const float pos = std::clamp (s.pluckPos + (finger ? 0.035f : 0.0f), 0.03f, 0.5f);
        const float strength = std::clamp (s.strength * (finger ? 0.88f : 1.0f), 0.0f, 1.0f);
        float widthMs = 4.6f - 3.4f * strength;          // hard plucks are short and bright
        if (finger) widthMs *= 1.18f;
        if (isGhost) widthMs = 6.0f;
        excLen = std::max (4, (int) (widthMs * 0.001 * fs));
        excAmp = (0.22f + 0.78f * velocity) * (0.5f + 0.5f * strength) * (isGhost ? 0.65f : 1.0f)
               * std::pow (3.0f / widthMs, 0.6f);   // a short, hard pluck puts in as much push as a wide soft one
        excGrit = (isGhost ? 0.1f : 0.06f + 0.18f * strength);
        excComb = (int) std::lround (pos * fs / noteHz (note));
        excComb = std::max (1, excComb);
        excPos = 0;

        // the finger damps the moving string for a couple of ms before it lets go
        if (wasSounding)
        {
            scaleTarget = scale * std::clamp (keep, 0.02f, 1.0f);
            excDelay = (int) (0.002 * fs);
        }
        else
        {
            std::fill (buf.begin(), buf.end(), 0.0f);
            lp = 0; scale = scaleTarget = 1; excDelay = 0;
        }

        attackBend = strength * strength * 0.22f * (0.4f + 0.6f * velocity) * (isGhost ? 0.3f : 1.0f);
        flickEnv = s.fingerNoise * (0.25f + 0.75f * velocity) * (0.4f + 0.6f * strength) * (isGhost ? 1.6f : 1.0f);
        updateLoss (s);
    }

    void slideTo (double note, const StringSettings& s)
    {
        if (! sounding) { pitch = target = note; return; }
        target = note;
        slideRate = std::abs (target - pitch) / std::max (1.0, s.slideMs * 0.001 * fs);
    }

    void release (const StringSettings& s)
    {
        if (! gate) return;
        gate = false;
        liftEnv = s.fingerNoise * 0.55f * (0.3f + 0.7f * vel) * std::min (1.0f, env * 4.0f + 0.2f);
        updateLoss (s);
    }

    void kill() { gate = false; sounding = false; reset(); }

    bool active() const { return sounding; }
    bool gated() const { return gate; }
    bool isGhost() const { return ghost; }
    double currentPitch() const { return pitch; }

    // One sample. Returns the bridge signal; `noise` receives the finger noise for this sample.
    float render (const StringSettings& s, float bendSemis, float& noise)
    {
        noise = 0;
        if (! sounding) return 0.0f;

        // ---- pitch: linear slide in semitones, plus the short sharp "dig in" of a hard pluck
        double slideSpeed = 0;
        if (pitch != target)
        {
            if (std::abs (target - pitch) <= slideRate || slideRate <= 0) pitch = target;
            else { pitch += target > pitch ? slideRate : -slideRate; slideSpeed = slideRate * fs; }
        }
        attackBend *= bendCoef;
        const double p = std::clamp (pitch + bendSemis + attackBend, 12.0, 120.0);
        if (p != shownPitch) setPitch (p);

        // ---- the finger contact ramp (stored values are real values / scale)
        if (scale != scaleTarget)
        {
            scale = scaleTarget + (scale - scaleTarget) * contactCoef;
            if (std::abs (scale - scaleTarget) < 1.0e-4f * std::max (1.0e-3f, scaleTarget)) scale = scaleTarget;
        }

        // ---- read the delay line (4-point Lagrange)
        const double rp = (double) w - delay;
        const int i0 = (int) std::floor (rp);
        const float f = (float) (rp - i0);   // position between i0 and i0+1
        const float xm1 = buf[(size_t) ((i0 - 1) & (kBuf - 1))], x0 = buf[(size_t) (i0 & (kBuf - 1))];
        const float x1 = buf[(size_t) ((i0 + 1) & (kBuf - 1))], x2 = buf[(size_t) ((i0 + 2) & (kBuf - 1))];
        const float c0 = -f * (f - 1) * (f - 2) / 6.0f, c1 = (f + 1) * (f - 1) * (f - 2) * 0.5f;
        const float c2 = -(f + 1) * f * (f - 2) * 0.5f, c3 = (f + 1) * f * (f - 1) / 6.0f;
        const float y = (c0 * xm1 + c1 * x0 + c2 * x1 + c3 * x2) * scale;

        // ---- loss filter and loop gain
        lp = (1.0f - pole) * y + pole * lp;
        float v = gain * lp;

        // ---- excitation: a half-sine finger pulse minus itself one pluck-position later
        float e = 0;
        if (excPos >= 0)
        {
            if (excDelay > 0) --excDelay;
            else
            {
                auto pulse = [this] (int k) { return (k >= 0 && k < excLen) ? (float) std::sin (kPi * (k + 0.5) / excLen) : 0.0f; };
                const float a = pulse (excPos), b = pulse (excPos - excComb);
                e = excAmp * ((a - b) + excGrit * rng.bi() * (a + b));
                if (++excPos >= excLen + excComb) excPos = -1;
            }
        }
        buf[(size_t) w] = (v + e) / scale;
        w = (w + 1) & (kBuf - 1);

        if (scale == scaleTarget && scale < 0.25f) renormalise();

        // ---- finger noise: pluck flick, slide squeak, key-up lift
        if (flickEnv > 1.0e-5f) { noise += flick.process (rng.bi()) * flickEnv * 1.4f; flickEnv *= flickCoef; }
        const float sq = s.fingerNoise * (float) std::min (1.0, slideSpeed / 40.0) * 0.6f;
        squeakLevel = sq + (squeakLevel - sq) * squeakCoef;
        if (squeakLevel > 1.0e-5f) noise += squeak.process (rng.bi()) * squeakLevel;
        if (liftEnv > 1.0e-5f) { noise += lift.process (rng.bi()) * liftEnv; liftEnv *= liftCoef; }

        // ---- idle detection
        const float ay = std::abs (y);
        env = std::max (ay, env * envCoef);
        if (! gate && excPos < 0 && env < 2.0e-6f && flickEnv < 1.0e-5f && liftEnv < 1.0e-5f) { sounding = false; reset(); return 0.0f; }
        return dc.hp (y);
    }

    float level() const { return env; }

    void updateRates()
    {
        bendCoef = expCoef (fs, 70.0);
        flickCoef = expCoef (fs, 7.0);
        liftCoef = expCoef (fs, 22.0);
        squeakCoef = expCoef (fs, 15.0);
        envCoef = expCoef (fs, 60.0);
    }

private:
    void setPitch (double p)
    {
        shownPitch = p;
        f0 = noteHz (p);
        recalcLoop();
    }

    void updateLoss (const StringSettings& s)
    {
        if (ghost) { t60 = gate ? 0.09f : 0.05f; lossHz = 380.0f; }
        else if (gate) { t60 = s.sustainS; lossHz = 2300.0f + 1800.0f * s.strength; }
        else { t60 = s.releaseMs * 0.001f; lossHz = 650.0f; }
        recalcLoop();
    }

    void recalcLoop()
    {
        const double wv = kTwoPi * f0 / fs;
        pole = (float) std::exp (-kTwoPi * std::min ((double) lossHz, fs * 0.45) / fs);
        const double pd = std::atan2 (pole * std::sin (wv), 1.0 - pole * std::cos (wv)) / wv;   // loss filter phase delay
        delay = std::clamp (fs / f0 - pd, 2.5, (double) kBuf - 4);
        const double mag = (1.0 - pole) / std::sqrt (1.0 - 2.0 * pole * std::cos (wv) + (double) pole * pole);
        gain = (float) (std::pow (0.001, 1.0 / std::max (0.01, (double) t60 * f0)) / mag);
        gain = std::min (gain, 0.99995f);
    }

    void renormalise()
    {
        for (auto& x : buf) x *= scale;
        scale = scaleTarget = 1.0f;
    }

    double fs = 48000;
    std::vector<float> buf;
    int w = 0;
    double delay = 100, f0 = 65.4, pitch = 36, target = 36, slideRate = 0, shownPitch = -1000;
    float lp = 0, pole = 0.5f, gain = 0.99f, t60 = 2.8f, lossHz = 2300.0f;
    float scale = 1, scaleTarget = 1, contactCoef = 0;
    int excPos = -1, excDelay = 0, excLen = 100, excComb = 10;
    float excAmp = 0, excGrit = 0, vel = 1, attackBend = 0, env = 0;
    bool sounding = false, gate = false, ghost = false;

    BandPass flick, squeak, lift;
    OnePole dc;
    Rng rng;
    float flickEnv = 0, squeakLevel = 0, liftEnv = 0;
    float bendCoef = 0, flickCoef = 0, liftCoef = 0, squeakCoef = 0, envCoef = 0;
};
} // namespace ur
