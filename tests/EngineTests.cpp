// Engine tests: parameter table, pitch accuracy, slides only between overlapping notes,
// finger alternation on fast repeats, re-plucks that keep the string moving, ghost notes,
// mic vs pickup tone, pluck position / strength / body / low boost / sustain doing what
// they say, block-size independence, every preset stable at every common sample rate,
// and CPU headroom.
#include "Engine.h"
#include "Presets.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

using namespace ur;

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (! (cond)) { ++failures; std::printf ("FAIL %s:%d: ", __FILE__, __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

struct Ev { double t; MidiEvent::Type type; int note; float value; };

static std::vector<float> render (Engine& e, double fs, double seconds, const std::vector<Ev>& evs, int block = 256,
                                  std::vector<double>* pitchTrace = nullptr, std::vector<int>* fingers = nullptr)
{
    const int total = (int) (seconds * fs);
    std::vector<float> out ((size_t) total, 0.0f);
    std::vector<MidiEvent> blockEv;
    size_t next = 0;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        blockEv.clear();
        bool hadOn = false;
        while (next < evs.size() && (int) (evs[next].t * fs) < pos + n)
        {
            MidiEvent m; m.offset = std::max (0, (int) (evs[next].t * fs) - pos); m.type = evs[next].type; m.note = evs[next].note; m.value = evs[next].value;
            hadOn |= m.type == MidiEvent::NoteOn;
            blockEv.push_back (m); ++next;
        }
        e.process (out.data() + pos, nullptr, n, blockEv.data(), (int) blockEv.size());
        if (pitchTrace) pitchTrace->push_back (e.voicePitch());
        if (fingers && hadOn) fingers->push_back (e.lastFinger());
    }
    return out;
}

static double rms (const std::vector<float>& x, double fs, double t0, double t1)
{
    double s = 0; size_t a = (size_t) (t0 * fs), b = std::min (x.size(), (size_t) (t1 * fs));
    for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i];
    return std::sqrt (s / (double) std::max<size_t> (1, b - a));
}
static double hfRms (const std::vector<float>& x, double fs, double t0, double t1)
{
    double s = 0; size_t a = (size_t) (t0 * fs) + 1, b = std::min (x.size(), (size_t) (t1 * fs));
    for (size_t i = a; i < b; ++i) { const double d = x[i] - x[i - 1]; s += d * d; }
    return std::sqrt (s / (double) std::max<size_t> (1, b - a));
}
static double bright (const std::vector<float>& x, double fs, double t0, double t1) { return hfRms (x, fs, t0, t1) / std::max (1e-12, rms (x, fs, t0, t1)); }
// energy below ~100 Hz (two one-pole low-passes)
static double lowRms (const std::vector<float>& x, double fs, double t0, double t1)
{
    const double a = std::exp (-2.0 * 3.14159265358979 * 100.0 / fs);
    double z1 = 0, z2 = 0, s = 0; size_t from = (size_t) (t0 * fs), to = std::min (x.size(), (size_t) (t1 * fs)), cnt = 0;
    for (size_t i = 0; i < to; ++i) { z1 = x[i] + a * (z1 - x[i]); z2 = z1 + a * (z2 - z1); if (i >= from) { s += z2 * z2; ++cnt; } }
    return std::sqrt (s / (double) std::max<size_t> (1, cnt));
}
static bool finite (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }
static float peak (const std::vector<float>& x) { float p = 0; for (float v : x) p = std::max (p, std::abs (v)); return p; }

// pitch by normalised autocorrelation with parabolic interpolation
static double pitchHz (const std::vector<float>& x, double fs, double t0, double t1, double lo, double hi)
{
    const size_t a = (size_t) (t0 * fs), b = (size_t) (t1 * fs);
    const int minLag = (int) (fs / hi), maxLag = (int) (fs / lo);
    std::vector<double> r ((size_t) maxLag + 2, 0.0);
    for (int L = minLag - 1; L <= maxLag + 1; ++L)
    {
        double s = 0, e1 = 0, e2 = 0;
        for (size_t i = a; i + (size_t) L < b; ++i) { s += (double) x[i] * x[i + (size_t) L]; e1 += (double) x[i] * x[i]; e2 += (double) x[i + (size_t) L] * x[i + (size_t) L]; }
        r[(size_t) L] = s / std::sqrt (e1 * e2 + 1e-30);
    }
    int best = minLag;
    for (int L = minLag; L <= maxLag; ++L) if (r[(size_t) L] > r[(size_t) best]) best = L;
    const double y0 = r[(size_t) best - 1], y1 = r[(size_t) best], y2 = r[(size_t) best + 1];
    const double d = 0.5 * (y0 - y2) / (y0 - 2 * y1 + y2);
    return fs / (best + d);
}

static void setup (Engine& e, double fs, std::initializer_list<std::pair<P, float>> set = {})
{
    for (const auto& s : set) e.setParam (s.first, s.second);
    e.prepare (fs, 512);
}

int main()
{
    const double fs = 48000.0;
    using T = MidiEvent::Type;

    // ---- parameter table
    {
        std::set<std::string> ids;
        const auto* d = paramDefs();
        for (int i = 0; i < NumParams; ++i)
        {
            CHECK (ids.insert (d[i].id).second, "duplicate id %s", d[i].id);
            CHECK (d[i].def >= d[i].min && d[i].def <= d[i].max, "default out of range for %s", d[i].id);
            CHECK (paramIndex (d[i].id) == i, "paramIndex(%s)", d[i].id);
            if (d[i].centre != 0) CHECK (d[i].centre > d[i].min && d[i].centre < d[i].max, "centre out of range for %s", d[i].id);
        }
        CHECK (paramIndex ("nope") == -1, "unknown id");
    }

    // ---- silence without notes, sound with one, silence after release
    {
        Engine e; setup (e, fs);
        auto x = render (e, fs, 0.2, {});
        CHECK (peak (x) == 0.0f, "silent without notes (peak %g)", peak (x));
        auto y = render (e, fs, 2.0, { { 0.0, T::NoteOn, 36, 0.8f }, { 0.6, T::NoteOff, 36, 0 } });
        CHECK (finite (y), "finite");
        CHECK (rms (y, fs, 0.0, 0.5) > 0.04, "note sounds (rms %g)", rms (y, fs, 0.0, 0.5));
        CHECK (rms (y, fs, 1.6, 2.0) < 1e-4, "release dies away (rms %g)", rms (y, fs, 1.6, 2.0));
    }

    // ---- pitch accuracy at several notes and sample rates (pickup only, after the pluck's bend settles)
    for (double rate : { 44100.0, 48000.0, 96000.0 })
        for (int note : { 28, 33, 40, 45, 52 })
        {
            Engine e; setup (e, rate, { { Blend, 1 }, { FingerNoise, 0 }, { Sustain, 8 } });
            auto x = render (e, rate, 1.0, { { 0.0, T::NoteOn, note, 0.8f } });
            const double want = 440.0 * std::pow (2.0, (note - 69) / 12.0);
            const double got = pitchHz (x, rate, 0.4, 0.9, want * 0.7, want * 1.4);
            CHECK (std::abs (got / want - 1.0) < 0.003, "note %d @%g measures %.3f Hz, want %.3f", note, rate, got, want);
        }

    // ---- slide only when notes overlap
    {
        Engine e; setup (e, fs, { { Slide, 100 } });
        std::vector<double> tr;
        render (e, fs, 0.6, { { 0.0, T::NoteOn, 36, 0.7f }, { 0.2, T::NoteOff, 36, 0 }, { 0.3, T::NoteOn, 43, 0.7f } }, 64, &tr);
        const size_t after = (size_t) (0.302 * fs / 64);
        CHECK (std::abs (tr[after] - 43) < 1e-9, "detached note jumps (pitch %.3f)", tr[after]);
    }
    {
        Engine e; setup (e, fs, { { Slide, 100 } });
        std::vector<double> tr;
        render (e, fs, 1.0, { { 0.0, T::NoteOn, 36, 0.7f }, { 0.3, T::NoteOn, 43, 0.7f }, { 0.6, T::NoteOff, 43, 0 } }, 64, &tr);
        auto at = [&] (double t) { return tr[(size_t) (t * fs / 64)]; };
        CHECK (at (0.35) > 36.5 && at (0.35) < 42.5, "legato note slides (pitch %.3f at 50 ms)", at (0.35));
        CHECK (std::abs (at (0.42) - 43) < 1e-9, "slide lands after Slide ms (pitch %.3f)", at (0.42));
        CHECK (at (0.65) < 42.5 && at (0.65) > 36.5, "releasing the top note slides back (pitch %.3f)", at (0.65));
        CHECK (std::abs (at (0.75) - 36) < 1e-9, "back on the held note (pitch %.3f)", at (0.75));
    }
    {
        // legato slide has no new pluck: much less attack energy than a re-pluck
        Engine e1; setup (e1, fs, { { FingerNoise, 0 } });
        auto legato = render (e1, fs, 0.6, { { 0.0, T::NoteOn, 36, 0.8f }, { 0.3, T::NoteOn, 38, 0.8f } });
        Engine e2; setup (e2, fs, { { FingerNoise, 0 } });
        auto plucked = render (e2, fs, 0.6, { { 0.0, T::NoteOn, 36, 0.8f }, { 0.28, T::NoteOff, 36, 0 }, { 0.3, T::NoteOn, 38, 0.8f } });
        const double l = hfRms (legato, fs, 0.3, 0.33), p = hfRms (plucked, fs, 0.3, 0.33);
        CHECK (p > 1.5 * l, "detached note is plucked, legato isn't (hf %.5f vs %.5f)", p, l);
    }

    // ---- finger alternation: fast repeats alternate, a pause resets to the index finger
    {
        Engine e; setup (e, fs, { { RollWindow, 200 } });
        std::vector<Ev> roll;
        for (int k = 0; k < 6; ++k) { roll.push_back ({ k * 0.1, T::NoteOn, 38, 0.8f }); roll.push_back ({ k * 0.1 + 0.07, T::NoteOff, 38, 0 }); }
        roll.push_back ({ 1.2, T::NoteOn, 38, 0.8f }); roll.push_back ({ 1.3, T::NoteOff, 38, 0 });
        std::vector<int> f;
        auto x = render (e, fs, 1.6, roll, 256, nullptr, &f);
        CHECK (f.size() == 7, "7 plucks seen (%d)", (int) f.size());
        if (f.size() == 7)
            CHECK (f[0] == 0 && f[1] == 1 && f[2] == 0 && f[3] == 1 && f[4] == 0 && f[5] == 1 && f[6] == 0,
                   "fingers %d%d%d%d%d%d then %d", f[0], f[1], f[2], f[3], f[4], f[5], f[6]);
        // index and middle finger plucks don't sound identical
        const double b0 = bright (x, fs, 0.2, 0.26), b1 = bright (x, fs, 0.3, 0.36);
        CHECK (std::abs (b0 - b1) > 0.03 * b0, "fingers differ in tone (%.4f vs %.4f)", b0, b1);
        // the string never stops between rolled notes (re-pluck, not retrigger from silence)
        double minWin = 1e9;
        for (int k = 1; k < 6; ++k) minWin = std::min (minWin, rms (x, fs, k * 0.1 - 0.004, k * 0.1 + 0.001));
        CHECK (minWin > 0.01, "string keeps moving through the roll (min rms %.4f)", minWin);

        Engine s; setup (s, fs, { { RollWindow, 0 } });
        std::vector<int> f2;
        render (s, fs, 0.7, roll, 256, nullptr, &f2);
        bool allIndex = true; for (int v : f2) allIndex &= v == 0;
        CHECK (allIndex, "Roll Window 0 always uses the index finger");
    }

    // ---- ghost notes: low velocity becomes a short muted note, loud notes are untouched
    {
        Engine g; setup (g, fs, { { Ghost, 1 } });
        CHECK (g.isGhostVelocity (0.3f) && ! g.isGhostVelocity (0.6f), "ghost threshold at 100%%");
        Engine o; setup (o, fs, { { Ghost, 0 } });
        CHECK (! o.isGhostVelocity (0.05f), "ghost off");
        auto gx = render (g, fs, 0.8, { { 0.0, T::NoteOn, 36, 0.3f } });
        auto ox = render (o, fs, 0.8, { { 0.0, T::NoteOn, 36, 0.3f } });
        CHECK (rms (gx, fs, 0.0, 0.05) > 0.003, "ghost note is audible (%.4f)", rms (gx, fs, 0.0, 0.05));
        CHECK (rms (gx, fs, 0.3, 0.6) < 0.05 * rms (ox, fs, 0.3, 0.6), "ghost note is muted (%.5f vs %.5f)", rms (gx, fs, 0.3, 0.6), rms (ox, fs, 0.3, 0.6));
        Engine g2; setup (g2, fs, { { Ghost, 1 } });
        Engine o2; setup (o2, fs, { { Ghost, 0 } });
        auto a = render (g2, fs, 0.5, { { 0.0, T::NoteOn, 36, 0.9f } });
        auto b = render (o2, fs, 0.5, { { 0.0, T::NoteOn, 36, 0.9f } });
        CHECK (std::abs (rms (a, fs, 0, 0.5) - rms (b, fs, 0, 0.5)) < 1e-6, "loud notes unaffected by Ghost");
    }

    // ---- tone controls
    auto one = [&] (std::initializer_list<std::pair<P, float>> set, float vel = 0.8f, double secs = 1.0)
    {
        Engine e; setup (e, fs, set);
        return render (e, fs, secs, { { 0.0, T::NoteOn, 33, vel } });
    };
    {
        auto mic = one ({ { Blend, 0 }, { FingerNoise, 0 } }), pick = one ({ { Blend, 1 }, { FingerNoise, 0 } });
        CHECK (bright (pick, fs, 0.05, 0.4) < 0.7 * bright (mic, fs, 0.05, 0.4), "pickup is rounder than mic (%.4f vs %.4f)",
               bright (pick, fs, 0.05, 0.4), bright (mic, fs, 0.05, 0.4));
        const double lm = rms (mic, fs, 0, 0.5), lp = rms (pick, fs, 0, 0.5);
        CHECK (lm / lp < 2.0 && lp / lm < 2.0, "mic and pickup at similar levels (%.3f vs %.3f)", lm, lp);
    }
    {
        auto bridge = one ({ { PluckPos, 0.05f }, { Blend, 0 }, { FingerNoise, 0 } }), middle = one ({ { PluckPos, 0.5f }, { Blend, 0 }, { FingerNoise, 0 } });
        CHECK (bright (bridge, fs, 0.02, 0.3) > 1.3 * bright (middle, fs, 0.02, 0.3), "plucking near the bridge is brighter (%.4f vs %.4f)",
               bright (bridge, fs, 0.02, 0.3), bright (middle, fs, 0.02, 0.3));
    }
    {
        auto soft = one ({ { Strength, 0 }, { FingerNoise, 0 } }), hard = one ({ { Strength, 1 }, { FingerNoise, 0 } });
        CHECK (rms (hard, fs, 0, 0.3) > 1.3 * rms (soft, fs, 0, 0.3), "harder pluck is louder");
        CHECK (bright (hard, fs, 0.01, 0.2) > 1.2 * bright (soft, fs, 0.01, 0.2), "harder pluck is brighter (%.4f vs %.4f)",
               bright (hard, fs, 0.01, 0.2), bright (soft, fs, 0.01, 0.2));
    }
    {
        auto small = one ({ { BodySize, 0 }, { Blend, 0 }, { FingerNoise, 0 } }), big = one ({ { BodySize, 1 }, { Blend, 0 }, { FingerNoise, 0 } });
        const double rs = lowRms (small, fs, 0.05, 0.6) / rms (small, fs, 0.05, 0.6), rb = lowRms (big, fs, 0.05, 0.6) / rms (big, fs, 0.05, 0.6);
        CHECK (rb > 1.1 * rs, "bigger body has more low end (%.3f vs %.3f)", rb, rs);
        auto bigPick = one ({ { BodySize, 1 }, { Blend, 1 }, { FingerNoise, 0 } }), smallPick = one ({ { BodySize, 0 }, { Blend, 1 }, { FingerNoise, 0 } });
        CHECK (std::abs (rms (bigPick, fs, 0, 0.5) - rms (smallPick, fs, 0, 0.5)) < 1e-6, "body size doesn't touch the pickup");
    }
    {
        auto flat = one ({ { LowBoost, 0 } }), boosted = one ({ { LowBoost, 12 } });
        CHECK (lowRms (boosted, fs, 0.05, 0.6) > 1.6 * lowRms (flat, fs, 0.05, 0.6), "low boost lifts the lows (%.4f vs %.4f)",
               lowRms (boosted, fs, 0.05, 0.6), lowRms (flat, fs, 0.05, 0.6));
    }
    {
        auto shortS = one ({ { Sustain, 0.5f } }, 0.8f, 2.0), longS = one ({ { Sustain, 8 } }, 0.8f, 2.0);
        CHECK (rms (longS, fs, 1.2, 1.6) > 5 * rms (shortS, fs, 1.2, 1.6), "sustain sets the ring (%.5f vs %.5f)", rms (longS, fs, 1.2, 1.6), rms (shortS, fs, 1.2, 1.6));
    }
    {
        auto quiet = one ({ { FingerNoise, 0 } }), noisy = one ({ { FingerNoise, 1 } });
        CHECK (hfRms (noisy, fs, 0, 0.01) > 1.3 * hfRms (quiet, fs, 0, 0.01), "finger noise adds attack grit");
        Engine e0; setup (e0, fs, { { FingerNoise, 0 }, { Slide, 300 } });
        auto s0 = render (e0, fs, 0.8, { { 0.0, T::NoteOn, 33, 0.8f }, { 0.3, T::NoteOn, 40, 0.8f } });
        Engine e1; setup (e1, fs, { { FingerNoise, 1 }, { Slide, 300 } });
        auto s1 = render (e1, fs, 0.8, { { 0.0, T::NoteOn, 33, 0.8f }, { 0.3, T::NoteOn, 40, 0.8f } });
        CHECK (hfRms (s1, fs, 0.35, 0.55) > 1.2 * hfRms (s0, fs, 0.35, 0.55), "slides squeak with finger noise (%.5f vs %.5f)",
               hfRms (s1, fs, 0.35, 0.55), hfRms (s0, fs, 0.35, 0.55));
    }

    // ---- block-size independence
    {
        std::vector<Ev> evs = { { 0.0, T::NoteOn, 36, 0.9f }, { 0.1, T::NoteOn, 39, 0.6f }, { 0.2, T::NoteOff, 39, 0 }, { 0.21, T::Bend, 0, 0.5f },
                                { 0.3, T::NoteOff, 36, 0 }, { 0.35, T::NoteOn, 31, 1.0f }, { 0.4, T::NoteOff, 31, 0 }, { 0.45, T::NoteOn, 31, 0.2f } };
        Engine a; setup (a, fs); auto xa = render (a, fs, 0.8, evs, 64);
        Engine b; setup (b, fs); auto xb = render (b, fs, 0.8, evs, 512);
        double maxd = 0;
        for (size_t i = 0; i < xa.size(); ++i) maxd = std::max (maxd, (double) std::abs (xa[i] - xb[i]));
        CHECK (maxd < 1e-6, "64 vs 512 sample blocks agree (max diff %g)", maxd);
    }

    // ---- every preset stable at every sample rate with a busy rolling line
    {
        std::vector<Ev> line;
        const int notes[] = { 28, 28, 40, 31, 31, 43, 33, 45, 35, 28, 36, 29 };
        for (int k = 0; k < 28; ++k)
        {
            const double t = k * 0.11;
            line.push_back ({ t, T::NoteOn, notes[k % 12], (k % 4 == 3) ? 0.2f : (k % 3 == 0 ? 1.0f : 0.65f) });
            line.push_back ({ t + ((k % 5 == 1) ? 0.15 : 0.08), T::NoteOff, notes[k % 12], 0 });
        }
        line.push_back ({ 1.5, T::Bend, 0, -1.0f }); line.push_back ({ 2.2, T::Bend, 0, 0.0f });
        for (double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
            for (const auto& p : factoryPresets())
            {
                Engine e;
                for (int i = 0; i < NumParams; ++i) e.setParam (i, p.values[(size_t) i]);
                e.prepare (rate, 512);
                auto x = render (e, rate, 3.6, line, 512);
                CHECK (finite (x), "%s @%g finite", p.name.c_str(), rate);
                CHECK (peak (x) < 1.5f, "%s @%g peak %.2f", p.name.c_str(), rate, peak (x));
                CHECK (rms (x, rate, 0, 3) > 0.03, "%s @%g audible (rms %.3f)", p.name.c_str(), rate, rms (x, rate, 0, 3));
            }
        CHECK (factoryPresets().size() >= 16, "16 factory presets");
        std::set<std::string> names;
        for (const auto& p : factoryPresets()) CHECK (names.insert (p.name).second, "duplicate preset %s", p.name.c_str());
    }

    // ---- extreme settings stay bounded
    {
        Engine e; setup (e, fs, { { Strength, 1 }, { LowBoost, 12 }, { Output, 12 }, { Sustain, 12 }, { FingerNoise, 1 }, { PluckPos, 0.04f }, { Octave, -2 } });
        std::vector<Ev> evs;
        for (int k = 0; k < 40; ++k) evs.push_back ({ k * 0.03, T::NoteOn, 24 + (k % 3), 1.0f });
        evs.push_back ({ 1.5, T::NoteOn, 96, 1.0f });
        auto x = render (e, fs, 2.5, evs);
        CHECK (finite (x) && peak (x) < 1.5f, "extreme settings bounded (peak %.2f)", peak (x));
    }

    // ---- CPU: 20 s of a busy line far faster than real time
    {
        Engine e; setup (e, fs);
        std::vector<Ev> evs;
        for (int k = 0; k < 160; ++k) { evs.push_back ({ k * 0.125, T::NoteOn, 30 + (k * 7) % 19, 0.8f }); evs.push_back ({ k * 0.125 + 0.1, T::NoteOff, 30 + (k * 7) % 19, 0 }); }
        const auto t0 = std::chrono::steady_clock::now();
        auto x = render (e, fs, 20.0, evs, 512);
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("cpu: 20 s rendered in %.3f s (%.0fx real time)\n", secs, 20.0 / secs);
        CHECK (20.0 / secs > 20.0, "at least 20x real time (%.1fx)", 20.0 / secs);
    }

    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
