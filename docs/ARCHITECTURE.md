# Architecture

Morass is a JUCE audio-effect plugin. The design goal is a **clean separation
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
│  MorassAudioProcessor  (src/PluginProcessor.*)         │
│   • owns the parameter tree (APVTS)                        │
│   • owns the PresetManager                                 │
│   • each block: APVTS → ChainSettings → chain.process()    │
└───────────────────────────────────────────────────────────┘
            │                              │
            ▼                              ▼
┌──────────────────────────┐   ┌──────────────────────────────┐
│ morass::VocalChain (src/dsp)  │   │ Editor (src/PluginEditor.*)   │
│  pure DSP, no host/UI dep │   │  data-driven knob UI          │
│  → unit-tested in /tests  │   │  + PresetManager controls     │
└──────────────────────────┘   └──────────────────────────────┘
```

## Key principle: DSP knows nothing about JUCE parameters

`morass::VocalChain` is driven by a plain `morass::ChainSettings` struct, never by the
`AudioProcessorValueTreeState`. The processor is the only place that reads
parameters and translates them into a settings snapshot. This means:

- The chain links into a **separate static library** (`MorassDSP`) that only
  depends on `juce_dsp` + `juce_audio_basics`.
- `tests/dsp_smoke_test.cpp` exercises the chain with no plugin host at all.
- The DSP can be ported or embedded elsewhere without dragging in UI code.

## The signal chain

`VocalChain` runs these stages in order (see `src/dsp/VocalChain.cpp`):

| Stage | Implementation |
|-------|----------------|
| Input gain | `juce::dsp::Gain` |
| Noise gate | `morass::dsp::NoiseGate` — channel-linked broadband gate (threshold/range/hold) |
| Hiss-killer | `morass::dsp::HissKiller` — high-frequency downward expander (LR split) |
| High-pass | `juce::dsp::IIR` (12 dB/oct) |
| Mic profile | `morass::dsp::MicProfile` — applies (target mic − source mic) response, scaled by amount |
| Ride | `morass::dsp::Rider` — slow gain towards a set speaking level (350 ms average of 200 Hz–4 kHz, at most +9/−15 dB), frozen in the gaps |
| EQ: low shelf, mud bell, presence bell, air shelf | `juce::dsp::IIR` peak/shelf; the two bells are optionally **dynamic** (side-chain band-pass detector modulates their gain) |
| Steady | `morass::dsp::Steady` — weighs the chest (under 230 Hz) against the body (250 Hz–1 kHz) over a few words, learns what is usual for the voice, and moves the chest towards that (at most −7/+4 dB) |
| Smooth | `morass::dsp::Smoother` — seven bands from 720 Hz to 6.2 kHz, each held to a line measured on a finished lead vocal, relative to the voice's own 180 Hz–1 kHz body; cuts by parallel band-pass, so it is transparent at rest |
| Compressor | `morass::dsp::VocalCompressor` — feed-forward, **lookahead** + **program-dependent release** + soft knee, per-channel detection; or **Opto**: 10 ms weighed level, 12 dB knee, two-stage release; makeup gain after |
| Peak catch | `morass::dsp::PeakCatcher` — fast gain stage after the compressor, then rounding of spikes only a few samples wide, inside the saturation's oversampling; both relative to the voice's running level |
| De-esser | `morass::dsp::DeEsser` — Linkwitz-Riley split-band sibilance control |
| Exciter | `morass::dsp::Exciter` — high-passed `tanh` harmonics for air/sheen |
| Saturation | `morass::dsp::Saturator` — `tanh` soft-clip with parallel mix (**Classic**), or level-true, biased and kept out of the top octaves (**Warm**), optionally **oversampled** (2×/4×, `juce::dsp::Oversampling`) |
| Doubler | `morass::dsp::Doubler` — LFO-modulated dual short-delay stereo widener |
| Depth | `morass::dsp::Depth` — six early reflections a side, 11–71 ms, band-limited to 260 Hz–5.2 kHz and diffused by two short all-passes; no feedback path longer than 8 ms, so no tail |
| Echo | `morass::dsp::Echo` — dark, crossed stereo repeats, ducked by the voice |
| Reverb | `morass::dsp::ReverbEngine` — selectable Room/Plate (Freeverb voicings) or **Hall** (`FdnReverb`, 4-line feedback delay network), with pre-delay, a low cut on the wet feed and ducking by the dry voice |
| Output gain | `juce::dsp::Gain` |

The clean-up (gate, hiss) and mic profile run in L/R before the M/S section; the
exciter, saturation and doubler run in L/R after it.

Filter coefficients are only recomputed when an EQ/HP parameter actually changes
(`filtersDirty` flag), so calling `setSettings()` every block stays cheap. Dynamic
bells recompute their coefficients per block while engaged.

**Mid/Side:** when enabled, the signal is encoded to M/S after the high-pass and
decoded after the de-esser, so the EQ, compressor and de-esser operate in the M/S
domain (the compressor's per-channel detection is what makes this audibly differ
from L/R). Saturation and reverb always run in L/R.

**Latency:** the compressor lookahead and the saturation oversampling both add
latency; `VocalChain::getLatencySamples()` reports the total and the processor
forwards it to the host via `setLatencySamples()` whenever it changes.

## Parameters

`src/Parameters.h` is the **single source of truth**. It defines:

- stable string IDs (`morass::id::*`) referenced by the processor, editor, and presets,
- `morass::createParameterLayout()` — the full APVTS layout with ranges/units/defaults.

Add a parameter once here and it flows automatically into the processor's
`ChainSettings` mapping (one line), the auto-generated UI, and the preset system.

## Presets

`morass::PresetManager` (`src/presets/`) manages two tiers:

- **Factory presets** — compiled in via `FactoryPresets.h` as sparse
  (id → value) maps. Easy to extend toward a large library.
- **User presets** — saved as APVTS-state XML under the OS user-data dir, so they
  persist across DAWs and sessions.

Presets are also exposed to the host as **programs** (`getNumPrograms` etc.).

## UI

The editor is **data-driven**: a table of sections × parameter IDs
(`PluginEditor.cpp`) generates a labelled, parameter-attached rotary knob for each
entry. Custom drawing lives in `src/gui/MorassLookAndFeel.h`.
