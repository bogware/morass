## What & why

<!-- What does this change do, and why? Link any related issue (e.g. "Closes #12"). -->

## Checklist

- [ ] `ctest --preset default` passes (DSP smoke, preset, and golden suites)
- [ ] For DSP changes: the audio thread (`processBlock` / `VocalChain::process`)
      stays allocation-free and lock-free
- [ ] For an **intended** DSP output change: golden references were regenerated
      (`MorassGoldenTests --generate`) and committed
- [ ] New parameter? Added to `src/Parameters.h`, mapped in
      `PluginProcessor::getChainSettings`, and added to the `PluginEditor.cpp`
      section table
- [ ] Did **not** change the plugin identity codes in `CMakeLists.txt`
      (`PLUGIN_CODE` / `PLUGIN_MANUFACTURER_CODE` / `BUNDLE_ID`)
- [ ] Ran `clang-format` on touched files
