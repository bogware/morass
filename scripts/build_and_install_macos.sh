#!/usr/bin/env bash
#
# Build Morass on macOS and install it into your personal plugin folders,
# then validate the Audio Unit so Logic Pro will load it.
#
# Usage:
#   bash scripts/build_and_install_macos.sh [Release|Debug]
#
# Requires: Xcode + command-line tools, CMake >= 3.22. JUCE is fetched
# automatically on first run.
set -euo pipefail

CONFIG="${1:-Release}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

echo "==> Configuring ($CONFIG)"
cmake -B build -DCMAKE_BUILD_TYPE="$CONFIG"

echo "==> Building"
cmake --build build --config "$CONFIG" --parallel

ART="build/Morass_artefacts/$CONFIG"
AU="$ART/AU/Morass.component"
AUV3="$ART/AUv3/Morass.appex"
VST3="$ART/VST3/Morass.vst3"

AU_DEST="$HOME/Library/Audio/Plug-Ins/Components"
VST3_DEST="$HOME/Library/Audio/Plug-Ins/VST3"
mkdir -p "$AU_DEST" "$VST3_DEST"

install_bundle () {  # <src> <dest-dir>
  local src="$1" destdir="$2"
  if [[ -d "$src" ]]; then
    local name; name="$(basename "$src")"
    rm -rf "${destdir:?}/$name"
    cp -R "$src" "$destdir/"
    echo "    installed $name -> $destdir"
  fi
}

# Confirm the build is universal (arm64 + x86_64) so it runs on Intel & Apple
# Silicon Macs alike. On a single-arch result, warn loudly — that's the usual
# cause of "Logic on Intel can't load the plugin".
if [[ -f "$AU/Contents/MacOS/Morass" ]]; then
  ARCHS="$(lipo -archs "$AU/Contents/MacOS/Morass" 2>/dev/null || echo '?')"
  echo "==> Built architectures: $ARCHS"
  for need in x86_64 arm64; do
    echo "$ARCHS" | grep -qw "$need" \
      || echo "!!  WARNING: missing $need slice — not universal (won't run on $need Macs)."
  done
fi

echo "==> Installing"
install_bundle "$AU"   "$AU_DEST"
install_bundle "$VST3" "$VST3_DEST"
[[ -d "$AUV3" ]] && echo "    (AUv3 built at $AUV3 — embedded via the Standalone app)"

# Refresh the AU cache so Logic re-scans the component.
echo "==> Refreshing Audio Unit cache"
rm -rf "$HOME/Library/Caches/AudioUnitCache" 2>/dev/null || true
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true

# Validate the AU (type/subtype/manufacturer must match CMakeLists).
echo "==> Validating Audio Unit (auval)"
if auval -v aufx Mora Mrss; then
  echo "==> PASS — Morass is ready. Restart Logic Pro and look under"
  echo "    Audio FX > Morass Audio > Morass."
else
  echo "!!  auval reported problems — see docs/TESTING_IN_LOGIC.md for help."
  exit 1
fi
