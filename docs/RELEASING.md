# Releasing

Releases are built and packaged by [`.github/workflows/release.yml`](../.github/workflows/release.yml),
triggered by pushing a `v*` tag.

## Cutting a release

```bash
# Bump the version in CMakeLists.txt (project(... VERSION x.y.z))
git commit -am "Release v0.1.0"
git tag v0.1.0
git push origin main --tags
```

The workflow then:

1. Builds Release on **Linux** + **Windows** (self-hosted runners) and **macOS**
   (`macos-14`, GitHub-hosted).
2. Packages installers:
   - **macOS** → `.pkg` (installs AU + VST3 system-wide) wrapped in a `.dmg`
   - **Windows** → Inno Setup `.exe` (or a portable `.zip` if Inno Setup is absent)
   - **Linux** → `.tar.gz` containing the VST3 + standalone + `install.sh`
3. Creates a **GitHub Release** with all installers attached and auto-generated notes.

## Runner setup (self-hosted)

CI/Release build Linux and Windows on **your self-hosted runners** and macOS on a
GitHub-hosted runner. Register runners under **Settings → Actions → Runners**; the
workflows match these label sets:

- Linux:   `[ self-hosted, Linux, X64 ]`
- Windows: `[ self-hosted, Windows, X64 ]`

If your runners use different labels, edit the `runner:` entries in
`.github/workflows/build.yml` and `release.yml`. Runner prerequisites:

- **Linux:** run the one-time provisioner on the runner host —
  `sudo bash scripts/provision-linux-runner.sh` — which installs the JUCE build
  deps (freetype, fontconfig, ALSA, X11, GL, xvfb) + CMake/compiler. (Alternatively,
  give the runner user passwordless `sudo` and the CI job installs them itself.)
- **Windows:** Visual Studio 2022 (Desktop C++), CMake, and — for the installer —
  [Inno Setup](https://jrsoftware.org/isinfo.php) (`iscc.exe` on `PATH`; otherwise
  a portable `.zip` is produced).
- The macOS job needs no setup (hosted).

## Code-signing & notarization (optional but recommended)

The packaging scripts sign **only if** the corresponding secrets are present, so
the pipeline works unsigned out of the box. Add these under
**Settings → Secrets and variables → Actions** to activate signing:

### macOS

| Secret | Value |
|--------|-------|
| `MACOS_DEVELOPER_ID_APPLICATION` | `Developer ID Application: Your Name (TEAMID)` |
| `MACOS_DEVELOPER_ID_INSTALLER`   | `Developer ID Installer: Your Name (TEAMID)` |
| `MACOS_NOTARY_APPLE_ID`          | Apple ID email for notarization |
| `MACOS_NOTARY_PASSWORD`          | app-specific password |
| `MACOS_NOTARY_TEAM_ID`           | Apple Developer Team ID |

> The signing identities must also be imported into the runner's keychain. For a
> self-hosted Mac that's a one-time setup; for hosted runners add a keychain-import
> step (e.g. `apple-actions/import-codesign-certs`) before the packaging step.

### Windows

| Secret | Value |
|--------|-------|
| `WINDOWS_CERT_PFX_BASE64` | base64-encoded code-signing `.pfx` |
| `WINDOWS_CERT_PASSWORD`   | password for the `.pfx` |

## Plugin identity

These live in `CMakeLists.txt` and must stay **stable across releases** (changing
them makes hosts treat the plugin as a different product and drops saved settings):

- `PLUGIN_MANUFACTURER_CODE` (`Mrss`)
- `PLUGIN_CODE` (`Mora`)
- `BUNDLE_ID` (`com.morassaudio.morass`)

## Validation

Before publishing, it's worth running Steinberg/JUCE's `pluginval` against the
built artifacts (planned for CI in v1.0):

```bash
pluginval --strictness-level 10 --validate path/to/Morass.vst3
```
