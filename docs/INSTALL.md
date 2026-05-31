# Installing Morass

Download the installer for your OS from the project's
[**Releases**](../../releases) page, then follow the steps below. The installers
place Morass in the **standard plugin folders your DAW already scans** — there's
no separate "registration" step; just rescan plugins (or restart your DAW).

---

## macOS

1. Download `Morass-<version>.dmg` (or `.pkg`).
2. Open it and run the installer package. It installs:
   - **Audio Unit** → `/Library/Audio/Plug-Ins/Components/Morass.component`
   - **VST3** → `/Library/Audio/Plug-Ins/VST3/Morass.vst3`
3. Launch your DAW. Morass appears under **Morass Audio** (in Logic: *Audio FX →
   Morass Audio → Morass*).

> If the build is unsigned, macOS Gatekeeper may complain. Either right-click →
> Open the installer, or run:
> `sudo xattr -dr com.apple.quarantine /Library/Audio/Plug-Ins/Components/Morass.component`

**Uninstall:** delete `Morass.component` and `Morass.vst3` from the folders above.

---

## Windows

1. Download `Morass-<version>-windows-setup.exe`.
2. Run it (admin elevation installs system-wide). It installs:
   - **VST3** → `C:\Program Files\Common Files\VST3\Morass.vst3`
   - **Standalone** (optional component) → `C:\Program Files\Morass Audio\Morass`
3. Launch your DAW and rescan plugins. Morass appears under **Morass Audio**.

If no installer is present, a portable `Morass-<version>-windows.zip` is provided;
copy `Morass.vst3` into `C:\Program Files\Common Files\VST3`.

**Uninstall:** via *Add/Remove Programs*, or delete the VST3 folder above.

---

## Linux

1. Download `Morass-<version>-linux.tar.gz` and extract it.
2. Install:
   ```bash
   ./install.sh             # per-user: ~/.vst3 and ~/.local/bin (no sudo)
   sudo ./install.sh --system   # system-wide: /usr/local/lib/vst3
   ```
3. Rescan plugins in your DAW (Reaper, Bitwig, Ardour, Tracktion, …).

**Uninstall:** `./install.sh --uninstall` (or remove `~/.vst3/Morass.vst3`).

---

## Which format does my DAW use?

| DAW | Format |
|-----|--------|
| Logic Pro, GarageBand | Audio Unit (macOS only) |
| Ableton Live, Cubase, Studio One, Reaper, Bitwig, FL Studio, Ardour | VST3 |

Morass installs both AU and VST3 on macOS, so any of the above will find it.

---

## Build from source instead

Developers can build and install locally — see the
[README](../README.md#building-locally). On macOS,
`bash scripts/build_and_install_macos.sh` builds, installs and validates the AU
with `auval` in one step.
