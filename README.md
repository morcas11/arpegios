# MORCAS ARP

MORCAS ARP is a MIDI arpeggiator and MIDI pattern exporter built with C++ and JUCE.

## V1 prototype scope

- VST3 MIDI effect for Windows (plus Standalone target for development/testing).
- Real-time MIDI arpeggiation synced to the host transport.
- Up, Down, Up/Down and Random directions.
- Musical rates from quarter notes to 1/64, gate, octave range and swing.
- Capture incoming chord notes and export a four-bar (configurable 1–16 bars) MIDI pattern.
- Plugin state saved by the host.

## Build locally (Windows)

Requirements: Git, CMake 3.22+, Visual Studio 2022 with Desktop development with C++, and an internet connection for JUCE FetchContent.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target MORCASARP_VST3 MORCASARP_Standalone
```

The VST3 output is normally under:

`build/MORCASARP_artefacts/Release/VST3/MORCAS ARP.vst3`

## Build with GitHub Actions

Push this repository to GitHub. Open **Actions → Build MORCAS ARP → Run workflow**. Download the `MORCAS-ARP-Windows-x64` artifact when the workflow succeeds.

## Important MIDI routing note

This is a MIDI-effect plugin, not a sound generator. It must receive MIDI notes and send MIDI to a downstream instrument. Host support for routing MIDI-effect VST3 plugins varies. FL Studio and Ableton Live may require enabling MIDI input/output routing or using a MIDI-effect-capable plugin slot/routing path.

## Current prototype limitations

- Export uses the last captured chord and exports at a fixed 120 BPM MIDI tempo; the file contains note events but no embedded tempo map yet.
- The real-time arpeggiator uses the host transport PPQ position. It expects the host to be playing and supplying tempo/position information.
- This is an initial engineering prototype, not yet a fully tested release. Validate routing and timing in the target DAWs before relying on it in a session.
