// The parameter table: the single source of truth for the engine, the plugin's
// AudioProcessorValueTreeState, the presets and the editor.
#pragma once

namespace ur
{
enum class Kind { Float, Choice, Bool, Int };

struct ParamDef
{
    const char* id;
    const char* name;
    Kind kind;
    float min, max, def;
    float centre;          // value at 12 o'clock for skewed ranges (0 = linear)
    const char* unit;
    const char* choices;   // '|' separated, for Choice
};

// X(enumName, id, display name, kind, min, max, default, centre, unit, choices)
#define UR_PARAMS(X) \
    X (PluckPos,    "pluck_pos",    "Pluck Position",  Float, 0.04f, 0.5f, 0.2f, 0, "pos", "") \
    X (Strength,    "strength",     "Pluck Strength",  Float,  0, 1, 0.55f, 0, "", "") \
    X (BodySize,    "body",         "Body Size",       Float,  0, 1, 0.55f, 0, "", "") \
    X (Blend,       "blend",        "Mic / Pickup",    Float,  0, 1, 0.45f, 0, "blend", "") \
    X (Slide,       "slide",        "Slide",           Float,  5, 600, 90, 100, "ms", "") \
    X (FingerNoise, "finger_noise", "Finger Noise",    Float,  0, 1, 0.35f, 0, "", "") \
    X (Ghost,       "ghost",        "Ghost Notes",     Float,  0, 1, 0.4f, 0, "", "") \
    X (Sustain,     "sustain",      "Sustain",         Float, 0.3f, 12, 2.8f, 2.5f, "s", "") \
    X (Release,     "release",      "Release",         Float, 20, 1500, 140, 160, "ms", "") \
    X (RollWindow,  "roll_window",  "Roll Window",     Float, 0, 400, 200, 0, "ms", "") \
    X (LowBoost,    "low_boost",    "Low Boost",       Float,  0, 12, 3, 0, "dB", "") \
    X (Octave,      "octave",       "Octave",          Int,   -2, 1, 0, 0, "oct", "") \
    X (BendRange,   "bend_range",   "Bend Range",      Int,    0, 12, 2, 0, "st", "") \
    X (Output,      "output",       "Output",          Float, -24, 12, 0, 0, "dB", "")

enum P : int
{
#define UR_ENUM(e, ...) e,
    UR_PARAMS (UR_ENUM)
#undef UR_ENUM
    NumParams
};

inline const ParamDef* paramDefs()
{
#define UR_DEF(e, id, name, kind, mn, mx, df, ct, unit, ch) ParamDef { id, name, Kind::kind, (float) (mn), (float) (mx), (float) (df), (float) (ct), unit, ch },
    static const ParamDef defs[NumParams] = { UR_PARAMS (UR_DEF) };
#undef UR_DEF
    return defs;
}

int paramIndex (const char* id);   // index for an id string, or -1
} // namespace ur
