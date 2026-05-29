# Architecture

VocalForge is a JUCE audio-effect plugin. The design goal is a **clean separation
between DSP and everything else** so the audio engine can be reasoned about,
unit-tested, and reused independently of the plugin host or UI.

## Layers

```
┌───────────────────────────────────────────────────────────┐
│  Host (Logic / Cubase / Ableton / Standalone)              │
└───────────────────────────────────────────────────────────┘
            │  AU / AUv3 / VST3 / Standalone wrapper (JUCE)
            ▼
┌───────────────────────────────────────────────────────────┐
│  VocalForgeAudioProcessor  (src/PluginProcessor.*)         │
│   • owns the parameter tree (APVTS)                        │
│   • owns the PresetManager                                 │
│   • each block: APVTS → ChainSettings → chain.process()    │
└───────────────────────────────────────────────────────────┘
            │                              │
            ▼                              ▼
┌──────────────────────────┐   ┌──────────────────────────────┐
│ vf::VocalChain (src/dsp)  │   │ Editor (src/PluginEditor.*)   │
│  pure DSP, no host/UI dep │   │  data-driven knob UI          │
│  → unit-tested in /tests  │   │  + PresetManager controls     │
└──────────────────────────┘   └──────────────────────────────┘
```

## Key principle: DSP knows nothing about JUCE parameters

`vf::VocalChain` is driven by a plain `vf::ChainSettings` struct, never by the
`AudioProcessorValueTreeState`. The processor is the only place that reads
parameters and translates them into a settings snapshot. This means:

- The chain links into a **separate static library** (`VocalForgeDSP`) that only
  depends on `juce_dsp` + `juce_audio_basics`.
- `tests/dsp_smoke_test.cpp` exercises the chain with no plugin host at all.
- The DSP can be ported or embedded elsewhere without dragging in UI code.

## The signal chain

`VocalChain` runs these stages in order (see `src/dsp/VocalChain.cpp`):

| Stage | Implementation |
|-------|----------------|
| Input gain | `juce::dsp::Gain` |
| High-pass | `juce::dsp::IIR` (12 dB/oct) |
| EQ: low shelf, mud bell, presence bell, air shelf | `juce::dsp::IIR` peak/shelf |
| Compressor | `juce::dsp::Compressor` + makeup gain |
| De-esser | `vf::dsp::DeEsser` — Linkwitz-Riley split-band sibilance control |
| Saturation | `vf::dsp::Saturator` — `tanh` soft-clip with parallel mix |
| Reverb | `juce::dsp::Reverb` |
| Output gain | `juce::dsp::Gain` |

Filter coefficients are only recomputed when an EQ/HP parameter actually changes
(`filtersDirty` flag), so calling `setSettings()` every block stays cheap.

## Parameters

`src/Parameters.h` is the **single source of truth**. It defines:

- stable string IDs (`vf::id::*`) referenced by the processor, editor, and presets,
- `vf::createParameterLayout()` — the full APVTS layout with ranges/units/defaults.

Add a parameter once here and it flows automatically into the processor's
`ChainSettings` mapping (one line), the auto-generated UI, and the preset system.

## Presets

`vf::PresetManager` (`src/presets/`) manages two tiers:

- **Factory presets** — compiled in via `FactoryPresets.h` as sparse
  (id → value) maps. Easy to extend toward a large library.
- **User presets** — saved as APVTS-state XML under the OS user-data dir, so they
  persist across DAWs and sessions.

Presets are also exposed to the host as **programs** (`getNumPrograms` etc.).

## UI

The editor is **data-driven**: a table of sections × parameter IDs
(`PluginEditor.cpp`) generates a labelled, parameter-attached rotary knob for each
entry. Custom drawing lives in `src/gui/VocalForgeLookAndFeel.h`.
