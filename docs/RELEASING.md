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

1. Builds Release on **Linux** (`ubuntu-latest`), **Windows** (`windows-latest`)
   and **macOS** (`macos-14`) — all GitHub-hosted runners.
2. Packages installers:
   - **macOS** → `.pkg` (installs AU + VST3 system-wide) wrapped in a `.dmg`
   - **Windows** → Inno Setup `.exe` (or a portable `.zip` if Inno Setup is absent)
   - **Linux** → `.tar.gz` containing the VST3 + standalone + `install.sh`
3. Creates a **GitHub Release** with all installers attached and auto-generated notes.

## Runners

All jobs run on **GitHub-hosted runners** (free for public repositories) and need
no setup — `windows-latest` ships Visual Studio 2022 and Inno Setup, the Linux
jobs run inside an `ubuntu:24.04` container and apt-install their own deps, and
macOS uses `macos-14`.

> **Security note — self-hosted runners:** `build.yml` runs on every pull
> request, i.e. it executes untrusted code from forks. On a public repository
> you must **never** point it at a self-hosted runner — a malicious PR could run
> arbitrary code on that machine. If you want self-hosted speed for trusted
> builds, add a separate workflow that triggers only on `push` to `main` or on
> tags (never `pull_request`), keep **Settings → Actions → "Require approval for
> all outside collaborators"** enabled, and isolate the runner (ephemeral VM /
> container, no ambient credentials). `scripts/provision-linux-runner.sh` is kept
> for that setup.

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
