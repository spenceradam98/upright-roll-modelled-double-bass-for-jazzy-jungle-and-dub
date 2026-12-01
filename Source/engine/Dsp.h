// Small scalar DSP building blocks (no SIMD intrinsics, no -march flags).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ur
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;

inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
inline double noteHz (double note) { return 440.0 * std::pow (2.0, (note - 69.0) / 12.0); }

// Time constant for an exponential segment that covers ~99% (-40 dB) in `ms`.
inline float expCoef (double fs, double ms) { return (float) std::exp (-4.6 / std::max (1.0, ms * 0.001 * fs)); }

inline float fastTanh (float x)
{
    x = std::clamp (x, -4.5f, 4.5f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// 2-sample polynomial band-limited step residual.
inline float polyBlep (double t, double dt)
{
    if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
    return 0.0f;
}

// Saw / pulse oscillator with PolyBLEP edges.
struct BlepOsc
{
    double phase = 0;
    float saw (double dt) const
    {
        return (float) (2.0 * phase - 1.0) - polyBlep (phase, dt);
    }
    float pulse (double dt, double pw) const
    {
        double p2 = phase + (1.0 - pw); if (p2 >= 1.0) p2 -= 1.0;
        float y = phase < pw ? 1.0f : -1.0f;
        y += polyBlep (phase, dt);
        y -= polyBlep (p2, dt);
        return y - (float) (2.0 * pw - 1.0);   // remove DC
    }
    void advance (double dt) { phase += dt; if (phase >= 1.0) phase -= 1.0; }
};

// Zero-delay-feedback 4-pole ladder low-pass with a saturating input stage.
// k = 0 .. 4 (self-oscillation around 4).
struct Ladder
{
    float s[4] {};
    void reset() { for (auto& v : s) v = 0; }
    float process (float x, float g, float k, float drive)
    {
        const float G = g / (1.0f + g);
        const float G2 = G * G, G4 = G2 * G2;
        const float inv = 1.0f / (1.0f + g);
        const float S = G2 * G * s[0] * inv + G2 * s[1] * inv + G * s[2] * inv + s[3] * inv;
        float u = (x * (1.0f + 0.35f * k) - k * S) / (1.0f + k * G4);
        u = fastTanh (u * drive) / drive;
        for (int i = 0; i < 4; ++i)
        {
            const float v = (u - s[i]) * G;
            const float y = v + s[i];
            s[i] = y + v;
            u = y;
        }
        return u;
    }
};

// Biquad band-pass (RBJ, constant 0 dB peak) for the slap click.
struct BandPass
{
    float b0 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set (double fs, double hz, double q)
    {
        hz = std::clamp (hz, 20.0, fs * 0.45);
        const double w = kTwoPi * hz / fs, al = std::sin (w) / (2.0 * q), a0 = 1.0 + al;
        b0 = (float) (al / a0); b2 = -b0;
        a1 = (float) (-2.0 * std::cos (w) / a0); a2 = (float) ((1.0 - al) / a0);
    }
    void reset() { z1 = z2 = 0; }
    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = -a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

struct OnePole
{
    float a = 0, z = 0;
    void setHz (double fs, double hz) { a = (float) std::exp (-kTwoPi * hz / fs); }
    float lp (float x) { z = x + a * (z - x); return z; }
    float hp (float x) { return x - lp (x); }
};

// Small deterministic RNG.
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    float bi() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) ((double) s * (2.0 / 4294967296.0) - 1.0); }
};
} // namespace ur
