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

## Runners

The runner policy is split by trust level:

- **Pull requests** (`build.yml`) → **GitHub-hosted** runners only
  (`windows-latest` / `ubuntu-latest` / `macos-14`, free for public repos).
- **Trusted events** — push to `main`, manual dispatch, release tags → Linux and
  Windows build on **your self-hosted runners**; macOS is always GitHub-hosted.

> **Security note:** on a public repository, `pull_request` jobs execute
> untrusted code from forks. They must **never** run on a self-hosted runner — a
> malicious PR could execute arbitrary code on that machine. The conditional
> `runs-on` expressions in `build.yml` enforce this split; keep them intact, and
> keep **Settings → Actions → "Require approval for all outside collaborators"**
> enabled as a second layer.

Register runners under **Settings → Actions → Runners**; the workflows match
these label sets:

- Linux:   `[ self-hosted, Linux, X64 ]`
- Windows: `[ self-hosted, Windows, X64 ]`

If your runners use different labels, edit the `runner:` entries in
`.github/workflows/build.yml` and `release.yml`. Runner prerequisites:

- **Linux:** Docker (the jobs build inside an `ubuntu:24.04` container, so no
  other host deps are needed). Alternatively, for container-less builds, run the
  one-time provisioner `sudo bash scripts/provision-linux-runner.sh`.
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

> The signing identities must also be imported into the runner's keychain. On the
> hosted macOS runner add a keychain-import step (e.g.
> `apple-actions/import-codesign-certs`) before the packaging step.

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
