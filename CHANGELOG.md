# Changelog

All notable changes to Morass are documented here. The format is based on
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the project follows
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

First public release — a hardening and accuracy pass ahead of open-sourcing.

### Fixed
- **The SM7B's curve in Mic Source and Mic Target** was up to 6 dB away from Shure's own
  published one. It is now within 1.4 dB of it from 50 Hz to 18 kHz (0.5 dB typical).
- **Peak Catch no longer fades a first word in.** It measures peaks against the
  voice's own running level, and it took that level from the first instant of sound,
  so the first word after silence stood far over it, was pushed down by up to 18 dB
  and came back over a third of a second. It now listens to a quarter of a second of
  voice before it catches anything, and starts again if a breath came first.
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
- **Depth** (`depthAmount`): the close room round a voice, as early reflections only,
  over within a tenth of a second. Body and width without a tail over the words.
- **Reverb Low Cut** (`reverbLowCut`) keeps the voice's low end out of the reverb, and
  **Reverb Duck** (`reverbDuck`) holds it down while the voice speaks, so it blooms at
  the ends of lines.
- **Steady**: holds the low end of a voice at its usual balance against the rest of it,
  up or down, so a singer who leans in and out of a close microphone doesn't boom on one
  line and go thin on the next.
- Presets *SM7B Rap Lead*, *SM7B Sung Hook* and *SM7B Harmony Stack*, set on real takes from
  a Shure SM7B.
- Presets *Studio Rap Lead* and *Studio Rap Hook*: the golden-age voice with a studio
  round it, about 10 dB and 8 dB of space under the words.
- **Ride** (`rideAmount`, `rideLevel`): a slow hand on the fader before the EQ and
  the compressor. It evens out loud and quiet phrases over about half a second, holds
  still in the gaps, and leaves the compressor only syllables to deal with.
- **Opto** (`compType`): a second compressor character, with a wide knee, a detector
  that weighs level over 10 ms, and a two-stage release. *Fast* is the one from before.
- **Golden Age presets**, a new category for the rap records of the early and middle
  nineties: *Golden Age Rap*, *Golden Age Rap (Nasal Voice)*, *Golden Age Gritty*,
  *Golden Age Hook* and *Golden Age Double*. They take 3 to 6 dB off gently and about
  2 dB off the peaks, and are next to dry.
- **Smooth** (`smoothAmount`): turns nasal and harsh build-ups between 700 Hz and
  6 kHz down, only while they stand over the voice's own body.
- **Peak Catch** (`peakAmount`): catches loud syllables behind the compressor and
  rounds the few-sample spikes no compressor can reach, for a dense, even level.
- **Warm saturation** (`satType`): keeps quiet sound at its level, adds even
  harmonics and leaves S sounds clean. *Classic* is the curve from before.
- **Echo** (`echoMix`, `echoTime`, `echoFeedback`): dark, wide and ducked under
  the voice.
- Presets *Radio Rap Lead* and *Radio Sung Lead*, on the same light hold.
  Every new control starts at rest, so existing presets and sessions sound as they did.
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
