# Morass

> A studio vocal-shaping plugin for Logic Pro and other DAWs — turn a raw vocal take into a polished, "professional studio stack" sound with one plugin and a deep library of presets.

Morass is an audio effect plugin built on [JUCE](https://juce.com). It wraps a
tuned chain of vocal-processing stages — high-pass, surgical/musical EQ, compression,
de-essing, harmonic saturation, and reverb — into a single, musically-labelled
channel strip, with a deep factory preset library that takes a raw take to a
finished, mix-ready vocal in one click.

| | |
|---|---|
| **Formats** | AU, AUv3, VST3, Standalone |
| **Platforms** | macOS (AU/AUv3/VST3), Windows (VST3/Standalone), Linux (VST3/Standalone) |
| **Language** | C++20 |
| **Framework** | JUCE 8 (fetched automatically via CMake) |
| **Build** | CMake ≥ 3.22 |
| **License** | GPLv3 (see [Licensing](#licensing)) |

---

## Install (end users)

Grab the installer for your OS from the [**Releases**](../../releases) page and run
it — it drops Morass into the standard plugin folders every DAW scans (no separate
registration). macOS: `.pkg`/`.dmg` (AU + VST3). Windows: `.exe` (VST3). Linux:
`.tar.gz` with `install.sh`. Full walkthrough: [`docs/INSTALL.md`](docs/INSTALL.md).
User manual: [`docs/MANUAL.md`](docs/MANUAL.md).

> **Heads-up:** these builds are **unsigned**, so macOS Gatekeeper and Windows
> SmartScreen warn on first launch — [`docs/INSTALL.md`](docs/INSTALL.md) has the
> one-time "allow it" steps. No binaries on the Releases page yet? Build from
> source (below) in the meantime.

---

## The signal chain

Audio flows through the stages below, in order. Every stage is parameterized and
automatable; presets are just stored snapshots of these parameters.

```
 in ─▶ Input Gain ─▶ High-Pass ─▶ EQ ─▶ Compressor ─▶ De-Esser ─▶ Saturation ─▶ Reverb ─▶ Output Gain ─▶ out
                                  │
                                  ├─ Low Shelf   (body / warmth)
                                  ├─ Low-Mid Bell (mud control)
                                  ├─ Presence Bell (clarity / intelligibility)
                                  └─ Air Shelf    (high-end sheen)
```

See [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) for the full design.

---

## Building locally

### Prerequisites

- **CMake** ≥ 3.22 and a C++20 compiler
  - macOS: Xcode + command-line tools (required for AU/AUv3)
  - Windows: Visual Studio 2022 (Desktop C++ workload)
- Git (JUCE is fetched automatically on first configure — no submodules)

### Configure & build

```bash
# Configure (downloads JUCE on first run)
cmake --preset default

# Build everything (plugin in all formats + standalone)
cmake --build --preset default

# Build a single format, e.g. just VST3
cmake --build --preset default --target Morass_VST3
```

Build artifacts land under `build/Morass_artefacts/<Config>/`.

> **About developing on Windows:** Logic Pro and Audio Units are macOS-only, and AU
> plugins can only be *compiled* on a Mac. On Windows you can develop and test the
> identical DSP via the **VST3** and **Standalone** targets; the macOS CI runner
> produces the real **AU/AUv3** builds. See the GitHub Actions workflows.

### Trying it in Logic Pro

On a Mac, one command builds, installs, and validates the Audio Unit:

```bash
bash scripts/build_and_install_macos.sh
```

Then restart Logic and find it under **Audio FX → Morass Audio → Morass**. Full
walkthrough (incl. CI-build path and troubleshooting):
[`docs/TESTING_IN_LOGIC.md`](docs/TESTING_IN_LOGIC.md).

### Run the tests

```bash
# Tests are ON by default — configure, build, then run all three suites.
cmake --preset default
cmake --build --preset default
ctest --preset default --output-on-failure
```

The suites: `MorassTests` (DSP smoke + parameter-automation safety),
`MorassPresetTests` (validates every factory preset against the parameter layout),
and `MorassGoldenTests` (golden-file audio regression).

---

## CI/CD

| Workflow | Trigger | What it does |
|---|---|---|
| [`.github/workflows/build.yml`](.github/workflows/build.yml) | push / PR | Build + test on **macOS, Windows and Linux**; validate with pluginval (strictness 10) on all three and `auval` (incl. x86_64 via Rosetta) on macOS; enforce universal macOS binaries; upload plugin artifacts |
| [`.github/workflows/release.yml`](.github/workflows/release.yml) | tag `v*` | Build, package installers (`.pkg`/`.dmg`, `.exe`/`.zip`, `.tar.gz`), attach to a GitHub Release |

Code-signing and notarization are wired in as **opt-in stubs** — drop your Apple
Developer ID / Windows cert into the documented repo secrets to activate them. See
[`docs/RELEASING.md`](docs/RELEASING.md).

---

## Repository layout

```
.
├── CMakeLists.txt          # Build definition (fetches JUCE)
├── CMakePresets.json       # Named configure/build/test presets
├── src/
│   ├── Parameters.h        # Single source of truth for plugin parameters
│   ├── PluginProcessor.*   # AudioProcessor — hosts the chain
│   ├── PluginEditor.*      # Data-driven knob UI
│   ├── dsp/                # Pure DSP (no UI / no host deps) — unit-testable
│   │   ├── VocalChain.*
│   │   ├── DeEsser.h
│   │   └── Saturator.h
│   ├── presets/            # Preset manager + factory preset library
│   └── gui/                # Custom LookAndFeel
├── tests/                  # CTest DSP smoke tests
├── packaging/              # macOS .pkg/.dmg + Windows installer scripts
├── .github/workflows/      # CI/CD
└── docs/                   # Architecture, roadmap, releasing, presets
```

---

## Roadmap

Morass is at **v1.0.x** — a complete, shipping vocal chain with metering, A/B
compare, oversampling, Mid/Side, dynamic EQ, mic modeling, and a 140-plus preset
library. See [`docs/ROADMAP.md`](docs/ROADMAP.md) for the development history and
what's next (code-signing/notarization, sidechain ducking, theme switch).

---

## Licensing

This project is licensed **GPLv3** because it builds against the free/open-source
edition of JUCE, whose terms require derived works to be GPL/AGPL. If you intend to
ship Morass as a closed-source commercial product, you must obtain a
[commercial JUCE license](https://juce.com/get-juce) and may then relicense your own
source accordingly. See [`LICENSE`](LICENSE).
