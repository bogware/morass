#!/usr/bin/env bash
#
# Cleanly remove Morass from macOS: deletes the AU/VST3 bundles from BOTH the
# system (/Library) and user (~/Library) plugin folders, forgets the installer
# receipt, and clears the AudioUnit caches so Logic re-scans from scratch (Logic
# blacklists a plugin that failed validation until these caches are gone).
#
# Usage:  bash scripts/macos_uninstall.sh
set -uo pipefail
PLUGIN="Morass"

del() {  # sudo-only-if-needed delete
  local p="$1"
  [[ -e "$p" ]] || return 0
  if [[ "$p" == /Library/* ]]; then sudo rm -rf "$p"; else rm -rf "$p"; fi
  echo "  removed $p"
}

echo "==> Removing ${PLUGIN} plugin bundles"
del "/Library/Audio/Plug-Ins/Components/${PLUGIN}.component"
del "$HOME/Library/Audio/Plug-Ins/Components/${PLUGIN}.component"
del "/Library/Audio/Plug-Ins/VST3/${PLUGIN}.vst3"
del "$HOME/Library/Audio/Plug-Ins/VST3/${PLUGIN}.vst3"

echo "==> Forgetting installer receipt (if present)"
sudo pkgutil --forget com.morassaudio.morass >/dev/null 2>&1 \
  && echo "  receipt forgotten" || echo "  no receipt (fine)"

echo "==> Clearing AudioUnit caches"
rm -rf "$HOME/Library/Caches/AudioUnitCache" 2>/dev/null || true
rm -f  "$HOME/Library/Caches/com.apple.audiounits.cache" 2>/dev/null || true
sudo rm -rf "/System/Library/Caches/com.apple.audiounits.cache" 2>/dev/null || true
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true

echo "==> Done. Quit and reopen Logic Pro for the change to take effect."
