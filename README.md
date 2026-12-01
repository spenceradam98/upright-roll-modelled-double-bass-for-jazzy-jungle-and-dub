# Upright Roll

A modelled acoustic double bass for jazz-tinged jungle and roots dub. VST3, AU (macOS) and Standalone, built with JUCE.

- **Plucked string model**: a waveguide string excited by a finger pulse; the pluck position shapes the tone.
- **Rolls that sound played**: notes inside the Roll Window alternate index and middle finger, and a re-plucked string keeps moving instead of restarting from silence.
- **Slides**: overlapping (legato) notes slide on the string; detached notes are new plucks.
- **Ghost notes**: notes played softer than the Ghost threshold become short muted plucks.
- **Mic / Pickup blend**: woody, airy body mic with finger noise, through to a round, deep pickup tone for dub.
- Body Size, Finger Noise, Sustain, Release, Low Boost, Octave, Bend Range, Output. 16 factory presets, user presets, 4 themes.

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

CI (`.github/workflows/build.yml`) builds a universal macOS .pkg and a Windows Setup.exe and publishes them as a release on every push to main.

![Late Set theme](docs/screenshots/theme-late-set.png)
