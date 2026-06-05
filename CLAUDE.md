# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

**PerfectAutotune** — a VST3 plugin for FL Studio that performs real-time pitch correction (autotune). Built with JUCE 8 and RubberBand Library on Windows.

## Prerequisites (must be installed before building)

- **Visual Studio 2022** with the "Desktop development with C++" workload
- **CMake 3.22+**

```
winget install Kitware.CMake
winget install Microsoft.VisualStudio.2022.Community
```

## Build commands

```bash
# Configure (from repo root)
cmake -B build -G "Visual Studio 17 2022" -A x64

# Build Release (copies .vst3 to C:\Program Files\Common Files\VST3 automatically)
cmake --build build --config Release

# Build Debug
cmake --build build --config Debug

# Rebuild from scratch
rm -rf build && cmake -B build -G "Visual Studio 17 2022" -A x64 && cmake --build build --config Release
```

After a successful Release build, FL Studio will find the plugin at:
`C:\Program Files\Common Files\VST3\PerfectAutotune.vst3`

Rescan in FL Studio: **Options → Manage Plugins → Find plugins**.

## Architecture

The DSP pipeline runs entirely in `processBlock()` and follows this sequence:

```
Audio in → PitchDetector → ScaleQuantizer → PitchCorrector → Audio out
```

**`PluginProcessor`** owns all three DSP objects and the `AudioProcessorValueTreeState` (APVTS). It wires parameters to the pipeline on every block.

**`PitchDetector`** implements the YIN algorithm (de Cheveigné & Kawahara 2002). Steps: difference function → cumulative mean normalization → threshold search → parabolic interpolation. Returns 0.0 when the signal is below the dBFS threshold or no pitch is found. Works on monophonic signals only.

**`ScaleQuantizer`** converts Hz → MIDI (log2 scale, A4=440=MIDI 69), finds the nearest semitone in the chosen key/scale, then converts back to Hz. The search window is ±6 semitones around the detected note to avoid octave jumps.

**`PitchCorrector`** wraps `RubberBand::RubberBandStretcher` behind a Pimpl to keep RubberBand headers out of `PitchCorrector.h`. The pitch shift ratio is first-order smoothed using `retuneSpeedMs` to control how fast correction is applied (0 ms = instant T-Pain effect). RubberBand is initialized with `OptionProcessRealTime | OptionPitchHighConsistency | OptionFormantPreserved` — formant mode cannot be toggled mid-stream without reinitializing the stretcher.

**`PluginEditor`** is a thin JUCE UI using `AudioProcessorValueTreeState` attachments. All parameter state lives in the processor, not the editor.

## Parameters (APVTS IDs)

| ID | Type | Range | Default |
|----|------|-------|---------|
| `key` | int | 0–11 (C to B) | 0 (C) |
| `scale` | int | 0=Major, 1=Minor, 2=Chromatic | 0 |
| `retuneSpeed` | float | 0–200 ms | 50 |
| `formantCorrection` | bool | — | true |
| `threshold` | float | -60–0 dBFS | -30 |

## Vendor libraries

`JUCE/`, `rubberband/`, and `opentune/` are local clones (not submodules, not committed). The `CMakeLists.txt` uses `add_subdirectory()` on both.

RubberBand's primary build system is Meson, but it also ships a CMakeLists.txt usable via `add_subdirectory`. If CMake cannot find RubberBand targets, see `rubberband/COMPILING.md` — the `otherbuilds/` directory contains a Visual Studio project as fallback.

`opentune/` is a reference implementation (JUCE 8, granular synthesis approach) — not compiled as part of this project.

## Known gotchas

- **`juce::Rectangle` name conflict**: RubberBand headers define `Rectangle` in global scope. Always use `juce::Rectangle` explicitly in files that include both JUCE and RubberBand headers.
- **Formant mode**: `OptionFormantPreserved` must be set at `RubberBandStretcher` construction time. Toggling it live requires destroying and recreating the stretcher (causes a click).
- **Startup latency**: RubberBand needs to buffer samples before it can output; `processBlock` outputs silence for the first few blocks. This is reported via `getLatencySamples()` for FL Studio's PDC compensation.
- **Mono only**: `PitchDetector` and `PitchCorrector` process channel 0 only. `processBlock` copies the result to all other channels at the end.
