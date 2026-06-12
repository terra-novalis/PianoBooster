# PianoBooster — Claude Code Guide

Qt6/OpenGL app that plays MIDI files and teaches piano: listens to MIDI keyboard input, scores accuracy. FluidSynth for soft synth, RtMidi for hardware MIDI.

## Build

```bash
cmake -B build -S . -DQT_PACKAGE_NAME=Qt6
cmake --build build -j$(nproc)
./build/pianobooster    # runs in-place; no install
```

Debug: add `-DCMAKE_BUILD_TYPE=Debug` (use `build-debug` dir).

Tests (Catch2, in `tests/`; built by default):

```bash
ctest --test-dir build --output-on-failure
```

Arch deps: `cmake qt6-base qt6-5compat qt6-tools ftgl rtmidi fluidsynth soundfont-fluid catch2`. Debian deps: see BUILD.md (Catch2 is fetched via FetchContent if no system v3).

CMake options: `WITH_INTERNAL_FLUIDSYNTH` (ON), `USE_FTGL` (ON), `USE_BUNDLED_RTMIDI` (OFF on Linux), `BUILD_TESTS` (ON), `ENABLE_WARNINGS` (OFF), `TREAT_WARNINGS_AS_ERRORS` (OFF).

## Architecture

All source in `src/`. Unit tests in `tests/` (Catch2/CTest) cover `CQueue`, `CMidiEvent`, `CBar`; broader coverage tracked in issue #3.

Core engine (real-time, no Qt dependency):
- `MidiFile`/`MidiTrack`/`Merge` — MIDI parsing → flat `CMidiEvent` stream
- `MidiEvent.h` — event value type + MIDI protocol constants (typed enums)
- `Conductor` — real-time engine: outputs notes, watches pianist input, timing
- `Song` — extends `CConductor`; owns file reader + tracks; song-loading entry point
- `Queue.h` — circular FIFO (`std::atomic` count) passing events engine↔GUI
- `Bar`, `Chord`, `Rating`, `Tempo.h` — bar/time-sig tracking, chord grouping for scoring, accuracy stats, BPM/tick conversion
- `Cfg` — **global all-static config singleton** (geometry, log level, flags)

Display (Qt + OpenGL):
- `GlView` — `QOpenGLWidget`; owns `CSong`/`CScore`; drives timer loop
- `Draw` — GL/FTGL primitives; base of `CScore` (staff), `CScroll` (scrolling notes), `CPiano` (keyboard)
- `Notation`/`StavePosition` — note → stave/pixel position

GUI dialogs (`.h/.cpp/.ui` triplets): `GuiTopBar`, `GuiSidePanel`, `GuiMidiSetupDialog`, `GuiKeyboardSetupDialog`, `GuiPreferencesDialog`, `GuiSongDetailsDialog`, `GuiLoopingPopup`.

MIDI devices: `MidiDeviceBase` → `CMidiDeviceRt` (RtMidi hw) and `CMidiDeviceFluidSynth`; `CMidiDevice` owns both and delegates.

Data flow: `CMidiFile` → `CQueue<CMidiEvent>` → `CConductor` → `CMidiDevice` (sound) + `CScore`/`CPiano` (display) + `CRating` (score). Pianist input → `CConductor::pianistInput()` → chord matching.

## Conventions

- Class prefixes: `C` (engine), `Gui` (dialogs). Members: `m_` prefix. Headers use `#pragma once`.
- Owned pointers are `std::unique_ptr`.
- Logging: `ppLogInfo/Warn/Error/Debug()` from `Util.h`; `Cfg::logLevel` sets verbosity.

## Known Technical Debt

1. **Thin test coverage** — only `CQueue`/`CMidiEvent`/`CBar` are tested; `CConductor`, `CChord`, `CRating` are not (issue #3).
2. **`Cfg` global** — static mutable state blocks isolated testing.
3. **Deep inheritance for composition** — `CSong → CConductor → CMidiDevice`.
