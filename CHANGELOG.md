# Changelog

All notable changes to Morass are documented here. The format is based on
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the project follows
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

First public release — a hardening and accuracy pass ahead of open-sourcing.

### Fixed
- **Real-time safety:** `setLatencySamples()` is no longer called from the audio
  thread (it takes a lock and notifies host listeners); the update is deferred to
  the message thread. Oversized host buffers are processed in prepared-size
  sub-blocks, and the audio-thread buffer allocations ("safety nets") in the
  dynamic-EQ detector and the reverb are removed.
- **Denormals:** the whole chain runs flush-to-zero and the FDN reverb tail
  flushes explicitly, so silent tails can't cause CPU spikes and the DSP is
  deterministic regardless of the host/test FPU mode.
- **Automation artifacts:** the compressor lookahead change is crossfaded (no
  click) and the de-esser / exciter / doubler parallel-mix amounts are smoothed
  (no zipper).
- **Versioning:** the release version is derived from the git tag, so the binary,
  installer filename, and package metadata can no longer disagree (CMake had
  drifted to 1.0.0 while tags were at 1.0.2). Fixed an empty-version bug that
  could otherwise ship a `Morass-.pkg`.
- **Windows installer:** the Inno Setup `AppId` (the uninstall identity) is now a
  valid, frozen GUID instead of a placeholder containing leftover branding.

### Changed
- Documentation corrected to the real library size (143 presets across 14
  categories) and reframed from "macro controls" to an honest channel-strip
  description.
- `COMPANY_WEBSITE` now points at the repository instead of `example.com`.

### Added
- `SECURITY.md`, `CODE_OF_CONDUCT.md`, this changelog, issue/PR templates, and
  unsigned-install instructions (macOS Gatekeeper / Windows SmartScreen).
- Parameter-automation smoke-test coverage.

## [1.0.2] - 2026-06-02
### Fixed
- Cross-platform build/CI: Linux plugin link (position-independent code, LTO
  dropped), faster Linux CI (ccache + Ninja), and universal macOS binaries
  (Intel x86_64 + Apple Silicon arm64).

## [1.0.0] - 2026-05-30
### Added
- Initial feature-complete release: full vocal chain (input gain, noise gate,
  hiss-killer, high-pass, mic modeling, 4-band EQ with optional dynamic bells,
  lookahead compressor, de-esser, exciter, saturation with oversampling, doubler,
  reverb), data-driven UI with metering / EQ display / A/B compare, a 140-plus
  factory preset library with import/export, full session-state persistence, and
  AU / AUv3 / VST3 / Standalone builds with CI and release packaging.

[Unreleased]: https://github.com/bogware/morass/compare/v1.0.2...HEAD
[1.0.2]: https://github.com/bogware/morass/compare/v1.0.0...v1.0.2
[1.0.0]: https://github.com/bogware/morass/releases/tag/v1.0.0
