# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

Morass is a vocal-shaping audio plugin (AU/AUv3/VST3/Standalone) built on JUCE 8, C++20, CMake. JUCE is fetched automatically by CMake on first configure — no submodules.

This machine is Windows: only VST3/Standalone build here. AU/AUv3 and Logic Pro testing require macOS (CI's macOS runner produces those builds; `scripts/build_and_install_macos.sh` builds + installs + auval-validates locally on a Mac).

## Commands

```bash
cmake --preset default                                   # configure (Release, tests ON; downloads JUCE on first run)
cmake --build --preset default                           # build everything
cmake --build --preset default --target Morass_VST3      # single format (Morass_Standalone, Morass_AU, ...)
ctest --preset default --output-on-failure               # run all tests
ctest --preset default -R MorassGoldenTests              # run one test suite
```

There is also a `debug` configure/build preset. Build artifacts land under `build/Morass_artefacts/<Config>/`.

Test suites (each is a standalone executable + CTest entry, defined in `CMakeLists.txt`):
- `MorassTests` — DSP smoke tests (`tests/dsp_smoke_test.cpp`)
- `MorassPresetTests` — validates every factory preset against the parameter layout (unknown id or out-of-range value fails the build)
- `MorassGoldenTests` — golden-file audio regression against `tests/golden/*.f32`. After an **intended** DSP change, regenerate with `MorassGoldenTests --generate` (run the built exe directly) and commit the updated reference files.

Format with clang-format (`.clang-format` approximates JUCE house style — Allman braces, 4-space indent, `function (args)` spacing) before committing.

## Architecture

The core design rule: **DSP knows nothing about JUCE parameters or the UI.** Three layers, built as separate targets:

- **`MorassDSP`** (static lib, `src/dsp/`) — pure DSP, depends only on `juce_dsp`/`juce_audio_basics`. `morass::VocalChain` runs the stage chain: input gain → noise gate → hiss killer → high-pass → mic profile → 4-band EQ (optionally dynamic bells) → compressor (lookahead) → de-esser → exciter → saturation (optional oversampling) → doubler → reverb → output gain. It is driven entirely by a plain `morass::ChainSettings` struct — never reference APVTS from DSP code. Filter coefficients recompute only when parameters change (`filtersDirty`). Lookahead + oversampling add latency; `VocalChain::getLatencySamples()` reports it and the processor forwards it to the host.
- **`MorassPresets`** (static lib, `src/presets/`) — `PresetManager` + compiled-in factory presets (`FactoryPresets.h`, sparse id→value maps; unlisted params reset to default). User presets are APVTS XML in the OS user-data dir. Presets are also exposed as host programs.
- **`Morass`** (the plugin, `src/`) — `PluginProcessor` owns the APVTS and is the *only* place parameters are read; each block it snapshots them into `ChainSettings` and calls `chain.process()`. `PluginEditor` is data-driven: a table of sections × parameter IDs generates the knob UI automatically.

### Adding a parameter

`src/Parameters.h` is the single source of truth (string IDs in `morass::id::*` + `createParameterLayout()`). Add it there, map one line in `PluginProcessor::getChainSettings`, and add the ID to the section table in `PluginEditor.cpp` — UI and preset support follow automatically.

## Hard rules

- Audio thread (`processBlock` / `VocalChain::process`) must stay allocation-free and lock-free: no `new`/`malloc`, logging, or locking.
- Never bump the plugin identity codes in `CMakeLists.txt` (`PLUGIN_CODE`, `PLUGIN_MANUFACTURER_CODE`, `BUNDLE_ID`) — see `docs/RELEASING.md`.
- In `CMakeLists.txt`, `CMAKE_OSX_ARCHITECTURES`/`CMAKE_OSX_DEPLOYMENT_TARGET` must stay **before** `project()` (universal macOS binary), and LTO is intentionally omitted (breaks the Linux/GCC plugin link).
- Preset values use the units of `Parameters.h` ranges: dB, Hz, and 0–100 for percentage controls.
- Every DSP change must keep `ctest` green; add a case to `tests/dsp_smoke_test.cpp` when adding a stage.

## CI

`.github/workflows/build.yml` builds + tests on macOS, Windows, and Linux, runs pluginval at strictness 10 and auval (incl. x86_64 under Rosetta), and checks macOS artifacts are universal binaries. `release.yml` packages installers on `v*` tags. Runner policy (security-critical, do not change): `pull_request` jobs run untrusted fork code and must stay on GitHub-hosted runners — the conditional `runs-on` expressions route only trusted events (push/dispatch/tags) to the self-hosted Linux/Windows runners; macOS is always hosted. Deeper docs: `docs/ARCHITECTURE.md`, `docs/PRESETS.md`, `docs/RELEASING.md`.
