# PurityY2KSynth

Polyphonic **VST3** rompler-style synthesizer for Windows (x64), inspired by the classic 2000s
romplers such as Luxonix Purity. Built for Pluggnb, 2000s R&B and Swag sounds with C++ and
[JUCE 8](https://juce.com) (downloaded automatically by CMake `FetchContent`).

## Features

- **16-voice polyphony**, Mono/Legato switch (last-note priority, no envelope retrigger) and **Glide** (portamento).
- **Dual oscillators**: Osc 1 (Sine, Triangle, Saw, Square, Bell FM) + Osc 2 (same shapes, -2..+2 octaves for
  sub-bass or sparkle) with **Detune** and **Balance**.
- **ADSR** amp envelope, **Low-Pass filter** (Cutoff, Resonance, Env Amount).
- **FX rack**: stereo **Chorus** (Mix), ping-pong **Delay** (Time, Feedback, Mix), **Reverb** (Size, Mix).
- **20 factory presets** (Plugg Bell, 2000s Sine Lead, Lush Y2K Pad, EPiano Sparkle, Swag Brass, Dreamy Strings,
  Soft Whistle, Cyber Pluck, ...), prev/next buttons and a drop-down.
- **Save / Import presets** as `.y2k` files (plain XML with every parameter). Share libraries freely; you can also
  drag a `.y2k` file onto the plugin window. Default folder: `Documents/PurityY2KSynth/Presets`.
- Y2K silver / cyber-blue rack GUI with a virtual LCD showing the active preset.
- Also responds to pitch bend (+/-2 semitones) and the sustain pedal.

## Download

Every push builds the plugin with GitHub Actions: open the **Actions** tab, pick the latest run and download the
`PurityY2KSynth-VST3-Windows-x64` artifact. Copy the `PurityY2KSynth.vst3` folder to
`C:\Program Files\Common Files\VST3\`. Pushing a tag like `v1.0.0` also attaches a zip to a GitHub Release.

## Build locally (Windows)

Requirements: Visual Studio 2022 (Desktop C++ workload) and CMake 3.22+.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
# -> build/PurityY2KSynth_artefacts/Release/VST3/PurityY2KSynth.vst3
```

## Preset file format

```xml
<Y2KSynth presetName="My Sound" formatVersion="1" synth="PurityY2KSynth">
  <PARAM id="cutoff" value="6500.0"/>
  ...
</Y2KSynth>
```

Parameters missing from a file fall back to their defaults when it is imported.
