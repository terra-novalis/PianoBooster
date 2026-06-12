# PianoBooster — Claude Code Guide

## Project Summary

PianoBooster is a Qt/OpenGL application that plays MIDI files and teaches piano by listening to MIDI keyboard input and scoring the player's accuracy. It uses FluidSynth for software synthesis and RtMidi for hardware MIDI I/O.

## Build

Prerequisites (Arch/CachyOS):
```
sudo pacman -S cmake qt6-base qt6-tools ftgl rtmidi fluidsynth fluid-soundfont-gm
```

Prerequisites (Debian/Ubuntu — Qt6):
```
sudo apt install build-essential cmake pkg-config libftgl-dev qt6-base-dev \
  libqt6core5compat6-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools \
  librtmidi-dev libfluidsynth-dev fluid-soundfont-gm
```

Standard build:
```bash
cmake -B build -S . -DQT_PACKAGE_NAME=Qt6
cmake --build build -j$(nproc)
./build/pianobooster          # runs in-place; no install required
```

Debug build:
```bash
cmake -B build-debug -S . -DQT_PACKAGE_NAME=Qt6 -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug -j$(nproc)
```

Key CMake options (all default ON unless stated):
- `WITH_INTERNAL_FLUIDSYNTH` — embed FluidSynth (ON)
- `USE_FTGL` — FTGL font rendering (ON)
- `USE_BUNDLED_RTMIDI` — use vendored rtmidi instead of system package (OFF on Linux)
- `ENABLE_WARNINGS` — enable extended compiler warnings (OFF)
- `TREAT_WARNINGS_AS_ERRORS` — `-Werror` (OFF)

## Architecture

All source is under `src/`. There are no tests.

### Core engine (real-time, no Qt dependency)

| File | Role |
|------|------|
| `MidiFile.h/cpp` + `MidiTrack.h/cpp` + `Merge.h/cpp` | MIDI file parsing; produces a flat stream of `CMidiEvent` |
| `MidiEvent.h` | Value type for a single MIDI event; contains all MIDI protocol constants |
| `Conductor.h/cpp` | Real-time MIDI engine — sends notes to device, watches pianist input, manages timing |
| `Song.h/cpp` | Extends `CConductor`; owns the file reader and track list; entry point for loading a song |
| `Queue.h` | Lock-light circular FIFO used to pass `CMidiEvent` and `CChord` between engine and GUI |
| `Bar.h/cpp` | Tracks bar position and time signature |
| `Chord.h/cpp` | Groups simultaneous note-on events into a chord for scoring |
| `Rating.h/cpp` | Accumulates accuracy statistics |
| `Tempo.h` | BPM/tick conversion |
| `Cfg.h/cpp` | **Global config singleton** (all-static class) — display geometry, log level, experimental flags |

### Display (Qt + OpenGL)

| File | Role |
|------|------|
| `GlView.h/cpp` | `QOpenGLWidget` subclass; owns `CSong` and `CScore`; drives the timer loop |
| `Score.h/cpp` | Extends `CDraw`; renders the music staff |
| `Draw.h/cpp` | OpenGL + FTGL drawing primitives; base class for `CScore`, `CScroll`, `CPiano` |
| `Scroll.h/cpp` | Scrolling note display |
| `Piano.h/cpp` | Piano keyboard display |
| `Notation.h/cpp` | Music notation analysis (note → stave position) |
| `StavePosition.h/cpp` | Maps MIDI notes to pixel positions on the staff |

### GUI dialogs (Qt Widgets)

`GuiTopBar`, `GuiSidePanel`, `GuiMidiSetupDialog`, `GuiKeyboardSetupDialog`, `GuiPreferencesDialog`, `GuiSongDetailsDialog`, `GuiLoopingPopup` — each is a `.h/.cpp/.ui` triplet.

### MIDI device layer

`MidiDeviceBase` → `CMidiDeviceRt` (hardware via RtMidi) and `CMidiDeviceFluidSynth` (software synth).
`CMidiDevice` (in `MidiDevice.h/cpp`) owns both and delegates calls.

### Data flow

```
CMidiFile (parse) → CQueue<CMidiEvent> → CConductor (realtime engine)
                                              ↓
                               CMidiDevice (hardware/soft output)
                               CScore / CPiano (display)
                               CRating (scoring)
Pianist MIDI input → CConductor::pianistInput() → chord matching
```

## Key Conventions

- Class names: `C` prefix (engine), `Gui` prefix (dialogs), no prefix for Qt-style classes.
- Member variables: `m_` prefix. Public config members in `CConductor` use `cfg_` prefix (these are a known antipattern — tracked in issue #8).
- Header guards: `#ifndef __FOO_H__` style (being migrated to `#pragma once` — issue #5).
- Logging: `ppLogInfo()`, `ppLogWarn()`, `ppLogError()`, `ppLogDebug()` from `Util.h`. `Cfg::logLevel` controls verbosity.
- No tests exist. The CI currently only builds; there is no test runner. Adding a test framework (Catch2 or Qt Test) is a priority item.

## Known Technical Debt (prioritised)

1. **No tests** — any structural refactor is unverified.
2. **`Cfg` global** — all-static class acts as global mutable state; prevents isolated testing.
3. **Deep inheritance for composition** — `CSong → CConductor → CMidiDevice` bundles unrelated concerns.
4. **`CQueue::m_count` is `volatile int`** — should be `std::atomic<int>` (data race / UB with threads).
5. **Raw `new`/`delete`** — CConductor, CSong, CDraw own pointers manually; should be `unique_ptr`.
6. **`using namespace std` in headers** — Util.h, MidiFile.h, MidiTrack.h (being removed in issue #5).
7. **`#define` MIDI constants** — should be `enum class` values for type safety.
8. **Public data members on CConductor** — `cfg_timingMarkersFlag`, `cfg_stopPointMode`, `cfg_rhythmTapping` (tracked in issue #8).

Issues #4–#8 in the Gitea tracker address items 6–8. Items 1–3 require a test harness first.
