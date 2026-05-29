# Testing VocalForge in Logic Pro

Logic Pro and Audio Units are **macOS only**, and an AU can only be *built* on a
Mac. So even though the repo is developed on Windows, you need a Mac (with Xcode)
to try VocalForge in Logic. You have two paths:

- **A. Build it yourself on a Mac** (recommended — fastest iteration)
- **B. Download a CI build** from GitHub Actions

---

## A. Build & install on your Mac

### Prerequisites
- macOS with **Xcode** + command-line tools: `xcode-select --install`
- **CMake ≥ 3.22**: `brew install cmake`
- Git (JUCE is fetched automatically — no submodules)

### One command

```bash
git clone <your-repo-url> vocalforge && cd vocalforge
bash scripts/build_and_install_macos.sh
```

This configures, builds (universal arm64 + x86_64), installs the AU and VST3 into
your personal plugin folders, refreshes the AU cache, and runs `auval`. On success
you'll see VocalForge under **Audio FX → Morass Audio → VocalForge** in Logic.

Installed to:
- AU  → `~/Library/Audio/Plug-Ins/Components/VocalForge.component`
- VST3 → `~/Library/Audio/Plug-Ins/VST3/VocalForge.vst3`

---

## B. Use a CI build

Every push builds the AU/AUv3/VST3 on a macOS runner. Grab them from the **Actions**
tab → latest `build` run → artifact **`VocalForge-macOS`**, unzip, and copy
`VocalForge.component` into `~/Library/Audio/Plug-Ins/Components/`.

> CI builds are **unsigned**. macOS may quarantine a downloaded component. Clear it
> with:
> ```bash
> xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/VocalForge.component
> ```
> Building locally (path A) avoids this entirely.

---

## Validating the Audio Unit

Logic only loads AUs that pass Apple's validator. Run it manually any time:

```bash
auval -v aufx Vcfg Mrss
```

(`aufx` = effect, `Vcfg` = plugin code, `Mrss` = manufacturer code — both set in
`CMakeLists.txt`.) A clean run ends with **“AU VALIDATION SUCCEEDED.”**

---

## Loading in Logic Pro

1. Restart Logic (it scans AUs at launch).
2. Select a **vocal track** (mono or stereo).
3. In the channel strip, click an **Audio FX** slot →
   **Morass Audio → VocalForge**.
4. Start with a factory preset from the preset menu (e.g. *Pop Lead Bright*,
   *Podcast Host*), then tweak.

### Things to check while testing
- **Presets** — open the preset menu; presets are grouped by category. Prev/Next
  cycles the whole library. Save/Import/Export work against `.vfpreset` files.
- **A/B** — set up two versions and flip; **Copy** duplicates the active slot.
- **Automation** — every knob/menu is automatable from Logic.
- **Latency / PDC** — turn on **Saturation OS** (2×/4×) or compressor
  **Lookahead** and confirm Logic compensates (no timing drift against the beat).
- **Project recall** — save the Logic project, reopen it, and confirm the exact
  settings, A/B slots, and preset name come back.
- **Bypass** — the native Logic bypass and the plugin's Bypass toggle should both
  null against the dry signal.

---

## Troubleshooting

**VocalForge doesn't appear in Logic**
```bash
# Clear the AU cache and re-validate, then restart Logic.
rm -rf ~/Library/Caches/AudioUnitCache
killall -9 AudioComponentRegistrar
auval -v aufx Vcfg Mrss
```

**`auval` fails** — note the failing section and check `docs/ARCHITECTURE.md`. Run a
Debug build for asserts: `bash scripts/build_and_install_macos.sh Debug`.

**“failed to open” / crashes on load** — almost always a stale cache or an old copy
in `/Library/Audio/Plug-Ins/Components` (system-wide). Remove any duplicate there
and keep only the `~/Library` copy.

**Want VST3 instead** — Logic doesn't host VST3, but Reaper/Cubase/Ableton/Studio
One do; the `.vst3` installs to `~/Library/Audio/Plug-Ins/VST3`.
