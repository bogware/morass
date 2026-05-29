#!/usr/bin/env bash
#
# Build VocalForge on macOS and install it into your personal plugin folders,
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

ART="build/VocalForge_artefacts/$CONFIG"
AU="$ART/AU/VocalForge.component"
AUV3="$ART/AUv3/VocalForge.appex"
VST3="$ART/VST3/VocalForge.vst3"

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
if auval -v aufx Vcfg Mrss; then
  echo "==> PASS — VocalForge is ready. Restart Logic Pro and look under"
  echo "    Audio FX > Morass Audio > VocalForge."
else
  echo "!!  auval reported problems — see docs/TESTING_IN_LOGIC.md for help."
  exit 1
fi
