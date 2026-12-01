#include "Presets.h"

#include <utility>

namespace ur
{
std::array<float, NumParams> defaultValues()
{
    std::array<float, NumParams> v {};
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) v[(size_t) i] = d[i].def;
    return v;
}

namespace
{
Preset make (const char* name, std::initializer_list<std::pair<P, float>> overrides)
{
    Preset p { name, defaultValues() };
    for (const auto& o : overrides) p.values[(size_t) o.first] = o.second;
    return p;
}
} // namespace

const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> list = {
        make ("Upright Roll",      {}),
        make ("Liquid Walk",       { { PluckPos, 0.24f }, { Strength, 0.4f }, { BodySize, 0.6f }, { Blend, 0.35f }, { Slide, 120 },
                                     { FingerNoise, 0.3f }, { Sustain, 3.5f }, { LowBoost, 2 } }),
        make ("Roots Pickup",      { { PluckPos, 0.3f }, { Strength, 0.35f }, { BodySize, 0.7f }, { Blend, 0.9f }, { FingerNoise, 0.12f },
                                     { Ghost, 0.2f }, { Sustain, 4.5f }, { Release, 220 }, { LowBoost, 7 } }),
        make ("Dub Plate Bass",    { { PluckPos, 0.36f }, { Strength, 0.3f }, { BodySize, 0.85f }, { Blend, 1.0f }, { FingerNoise, 0.08f },
                                     { Ghost, 0.1f }, { Sustain, 6.0f }, { Release, 300 }, { LowBoost, 10 }, { Slide, 160 }, { Output, -3 } }),
        make ("Jazz Step Roller",  { { PluckPos, 0.16f }, { Strength, 0.7f }, { BodySize, 0.5f }, { Blend, 0.3f }, { FingerNoise, 0.45f },
                                     { Ghost, 0.55f }, { RollWindow, 240 }, { Sustain, 2.2f }, { LowBoost, 4 } }),
        make ("Ghost Shuffle",     { { PluckPos, 0.2f }, { Strength, 0.6f }, { Blend, 0.4f }, { FingerNoise, 0.55f }, { Ghost, 0.9f },
                                     { RollWindow, 260 }, { Sustain, 1.8f }, { Release, 90 } }),
        make ("Late Set Club",     { { PluckPos, 0.22f }, { Strength, 0.45f }, { BodySize, 0.65f }, { Blend, 0.15f }, { FingerNoise, 0.5f },
                                     { Sustain, 2.6f }, { LowBoost, 1 } }),
        make ("Rosewood Mic",      { { PluckPos, 0.12f }, { Strength, 0.75f }, { BodySize, 0.45f }, { Blend, 0.0f }, { FingerNoise, 0.6f },
                                     { Sustain, 2.0f }, { LowBoost, 0 } }),
        make ("Rollers Only",      { { PluckPos, 0.18f }, { Strength, 0.8f }, { BodySize, 0.5f }, { Blend, 0.55f }, { FingerNoise, 0.4f },
                                     { Ghost, 0.5f }, { RollWindow, 320 }, { Sustain, 1.6f }, { Release, 80 }, { LowBoost, 5 } }),
        make ("Yard Bottom",       { { PluckPos, 0.42f }, { Strength, 0.25f }, { BodySize, 0.95f }, { Blend, 0.8f }, { FingerNoise, 0.1f },
                                     { Sustain, 5.0f }, { LowBoost, 9 }, { Octave, -1 }, { Output, -2 } }),
        make ("Thumb Mute",        { { PluckPos, 0.3f }, { Strength, 0.3f }, { BodySize, 0.55f }, { Blend, 0.6f }, { FingerNoise, 0.3f },
                                     { Ghost, 0.3f }, { Sustain, 0.6f }, { Release, 60 }, { LowBoost, 4 } }),
        make ("Slide Selector",    { { PluckPos, 0.24f }, { Strength, 0.5f }, { BodySize, 0.6f }, { Blend, 0.6f }, { FingerNoise, 0.5f },
                                     { Slide, 260 }, { Sustain, 4.0f }, { LowBoost, 5 } }),
        make ("Smoky Booth",       { { PluckPos, 0.26f }, { Strength, 0.42f }, { BodySize, 0.35f }, { Blend, 0.25f }, { FingerNoise, 0.4f },
                                     { Sustain, 2.4f }, { Release, 180 } }),
        make ("Steppers Deep",     { { PluckPos, 0.4f }, { Strength, 0.35f }, { BodySize, 0.8f }, { Blend, 0.95f }, { FingerNoise, 0.05f },
                                     { Ghost, 0.0f }, { Sustain, 8.0f }, { Release, 400 }, { LowBoost, 12 }, { Output, -4 } }),
        make ("Small Body Pizz",   { { PluckPos, 0.1f }, { Strength, 0.85f }, { BodySize, 0.15f }, { Blend, 0.1f }, { FingerNoise, 0.5f },
                                     { Sustain, 1.2f }, { Release, 70 }, { Octave, 1 } }),
        make ("Amen Upright",      { { PluckPos, 0.15f }, { Strength, 0.9f }, { BodySize, 0.5f }, { Blend, 0.45f }, { FingerNoise, 0.65f },
                                     { Ghost, 0.7f }, { RollWindow, 300 }, { Sustain, 1.4f }, { Release, 100 }, { LowBoost, 6 } }),
    };
    return list;
}
} // namespace ur
