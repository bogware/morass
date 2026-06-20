# Contributing to Morass

Thanks for helping shape Morass! This is a JUCE/C++ audio plugin — here's how
to get productive quickly.

## Getting set up

See the [README](README.md#building-locally) for prerequisites and build commands.
TL;DR:

```bash
cmake --preset default
cmake --build --preset default
ctest --preset default
```

JUCE is fetched automatically — no submodules to init.

## Where things live

- **DSP** → `src/dsp/` (pure, host-independent, unit-tested). Add real-time audio
  code here. Never reference JUCE parameters from DSP; drive it via `ChainSettings`.
- **Parameters** → add to `src/Parameters.h` (the single source of truth) and map
  one line in `PluginProcessor::getChainSettings`.
- **UI** → it's data-driven; add your parameter to the section table in
  `PluginEditor.cpp` and a knob appears automatically.
- **Presets** → `src/presets/FactoryPresets.h` (see [docs/PRESETS.md](docs/PRESETS.md)).

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the full picture.

## Conventions

- C++20. Match the surrounding [JUCE-style](.clang-format) formatting
  (`function (args)` spacing). Run `clang-format` before committing.
- Keep the audio thread allocation-free and lock-free. No `new`/`malloc`,
  logging, or locking inside `processBlock` / `VocalChain::process`.
- Every DSP change should keep `ctest` green; add a case to
  `tests/dsp_smoke_test.cpp` when you add a stage.

## Pull requests

- Branch off `main`, keep PRs focused.
- CI (macOS + Windows + Linux build, tests, and pluginval) must pass.
- Don't bump the plugin identity codes in `CMakeLists.txt`
  (`PLUGIN_CODE`, `PLUGIN_MANUFACTURER_CODE`, `BUNDLE_ID`) — see
  [docs/RELEASING.md](docs/RELEASING.md).
