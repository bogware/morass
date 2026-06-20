# Roadmap

The genesis commit ships a complete, working **v0.1**: a full vocal chain, a
data-driven UI, a starter preset library, tests, CI, and release packaging.
This is what comes next.

## v0.1 — Foundation ✅ (shipped in genesis commit)
- [x] JUCE + CMake project that fetches its own dependencies
- [x] AU / AUv3 / VST3 / Standalone targets
- [x] Working chain: gain → HP → 4-band EQ → compressor → de-esser → saturation → reverb
- [x] Parameter system (APVTS) as a single source of truth
- [x] Factory + user preset manager (12 starter presets)
- [x] Auto-generated knob UI with custom look & feel
- [x] DSP smoke tests (CTest)
- [x] CI (macOS + Windows) and release packaging with signing stubs

## v0.2 — Make it feel pro ✅
- [x] Input / output / gain-reduction **metering** (peak ballistics, lock-free)
- [x] **A/B compare** and parameter copy
- [x] Visual **EQ curve** display with draggable bands
- [x] Resizable / scalable UI (locked aspect ratio, transform scaling)
- [x] Tooltips and value readouts on every control

## v0.3 — Sound quality ✅
- [x] **Oversampling** on the saturation stage (Off / 2× / 4×, anti-aliased, latency-reported)
- [x] **Mid/Side** processing option for EQ, compression and de-essing
- [x] Lookahead + program-dependent release on the compressor (custom `VocalCompressor`)
- [x] Optional **dynamic EQ** bands (low-mid + presence, side-chain triggered)
- [x] Selectable reverb algorithms (Room / Plate / FDN Hall) + pre-delay

## v0.4 — The "huge preset library" ✅
- [x] Categorized preset browser (popup menu grouped by category, prev/next)
- [x] 143 categorized factory presets across 14 categories
- [x] Preset import/export and a shareable `.morass` format (metadata + state)
- [x] Per-preset category / tags / author / notes metadata
- [x] Preset round-trip unit test (validates every preset's IDs, ranges, recall)

## v0.5 — Logic Pro readiness ✅
- [x] Full session-state persistence (live params + A/B slots + current preset)
- [x] macOS build-and-install script (`scripts/build_and_install_macos.sh`) that
      installs the AU/VST3 and runs `auval`
- [x] `pluginval` validation of the VST3 in CI (macOS + Windows)
- [x] Logic Pro testing guide ([`docs/TESTING_IN_LOGIC.md`](TESTING_IN_LOGIC.md))
- [x] Version bumped to 0.5.0

## v1.0 — Release readiness ✅
- [x] Full verbatim GPLv3 text vendored in `LICENSE` (+ `NOTICE` for attribution)
- [x] `pluginval` strictness level 10 in CI (macOS + Windows + Linux)
- [x] AU validation (`auval`) wired into macOS CI
- [x] Studio feature suite: hiss-killer + gate, mic modeling, exciter, doubler
- [x] Golden-file audio regression tests (`tests/golden_test.cpp` + `tests/golden/`)
- [x] User manual ([`docs/MANUAL.md`](MANUAL.md)) + install guide ([`docs/INSTALL.md`](INSTALL.md))
- [x] CI: self-hosted Linux + Windows for trusted builds, GitHub-hosted for PRs + macOS
- [x] Tag-triggered release pipeline → native installers attached to a GitHub Release
- [x] End-user installers for all 3 OSes (standard plugin folders → DAW auto-discovery)
- [ ] Apple Developer ID signing + notarization wired to live secrets (stubs ready)
- [ ] Windows code-signing certificate wired up (stub ready)
- [ ] Marketing site

## Nice-to-have / ideas
- [ ] AAX (Pro Tools) format + Avid registration
- [ ] Sidechain input for ducking
- [ ] Auto-gain / loudness matching
- [ ] Light/dark theme switch
