// Upright Roll engine: plain C++, no JUCE. A monophonic upright bass player: last-note
// priority, legato notes slide on the string, detached notes are new plucks that alternate
// between two fingers on fast repeats, low-velocity notes can become muted ghost notes.
// Two strings let the previous note's tail ring under the next one. The strings feed a
// wooden body (mic) and a pickup, blended, then a low shelf.
#pragma once

#include "Params.h"
#include "StringVoice.h"

#include <array>
#include <atomic>
#include <cstdint>

namespace ur
{
struct MidiEvent
{
    enum Type { NoteOn, NoteOff, Bend, ModWheel, AllOff };
    int offset = 0;        // sample position inside the block
    Type type = NoteOn;
    int note = 0;
    float value = 0;       // velocity 0..1, bend -1..1, mod 0..1
};

constexpr int kScopeSize = 2048;
constexpr int kBodyModes = 6;

class Engine
{
public:
    Engine();
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void setParam (int index, float value) { if (index >= 0 && index < NumParams) values[(size_t) index] = value; }
    float param (int index) const { return values[(size_t) index]; }

    // Renders n samples. Events must be sorted by offset.
    void process (float* outL, float* outR, int n, const MidiEvent* events, int numEvents);

    // ---- read by the UI
    bool noteSounding() const { return uiGate.load(); }
    int lastNote() const { return uiNote.load(); }
    int lastFinger() const { return uiFinger.load(); }         // 0 index, 1 middle
    bool lastNoteGhost() const { return uiGhost.load(); }
    void copyScope (float* dest, int count) const;             // newest `count` samples

    // ---- used by tests
    double voicePitch() const { return strings[(size_t) cur].currentPitch(); }
    bool isGhostVelocity (float velocity) const;

private:
    void handle (const MidiEvent&);
    void settingsFromParams();
    void updateBody (float size);
    double noteFor (int midiNote) const;

    double fs = 48000.0;
    std::array<float, NumParams> values {};
    StringSettings ss;
    std::array<StringVoice, 2> strings;
    int cur = 0;

    // note stack (last-note priority)
    std::array<int, 16> held {};
    int numHeld = 0;

    // finger alternation
    int finger = 0;
    double sampleClock = 0, lastPluckAt = -1.0e12, nowSample = 0;

    // body / pickup / tone
    std::array<BandPass, kBodyModes> modes;
    std::array<float, kBodyModes> modeGain {};
    float shownBody = -1;
    OnePole micHp, airHp, pickLp1, pickLp2, shelf;
    float blendSm = 0.45f, boostSm = 0, outSm = 1, bendSm = 0, bendTarget = 0, smCoef = 0;

    std::array<float, kScopeSize> scope {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<int> uiNote { -1 }, uiFinger { 0 };
    std::atomic<bool> uiGate { false }, uiGhost { false };
};
} // namespace ur
