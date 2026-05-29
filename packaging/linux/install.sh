#!/usr/bin/env bash
#
# Installs Morass into the standard Linux plugin locations so any DAW that scans
# them (Reaper, Bitwig, Ardour, Tracktion, Qtractor, ...) discovers it.
#
#   ./install.sh            # per-user install (no sudo): ~/.vst3 + ~/.local/bin
#   sudo ./install.sh --system   # system-wide: /usr/local/lib/vst3 + /usr/local/bin
#   ./install.sh --uninstall     # remove a per-user install
#
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
SYSTEM=0
UNINSTALL=0
for arg in "$@"; do
  case "$arg" in
    --system)    SYSTEM=1 ;;
    --uninstall) UNINSTALL=1 ;;
    *) echo "Unknown option: $arg"; exit 1 ;;
  esac
done

if [[ "$SYSTEM" -eq 1 ]]; then
  VST3_DIR="/usr/local/lib/vst3"
  BIN_DIR="/usr/local/bin"
else
  VST3_DIR="$HOME/.vst3"
  BIN_DIR="$HOME/.local/bin"
fi

if [[ "$UNINSTALL" -eq 1 ]]; then
  rm -rf "${VST3_DIR}/Morass.vst3" "${BIN_DIR}/Morass"
  echo "Removed Morass from ${VST3_DIR} and ${BIN_DIR}."
  exit 0
fi

mkdir -p "$VST3_DIR" "$BIN_DIR"

if [[ -d "${HERE}/Morass.vst3" ]]; then
  rm -rf "${VST3_DIR}/Morass.vst3"
  cp -R "${HERE}/Morass.vst3" "${VST3_DIR}/"
  echo "Installed VST3 -> ${VST3_DIR}/Morass.vst3"
fi

if [[ -f "${HERE}/Morass" ]]; then
  cp "${HERE}/Morass" "${BIN_DIR}/Morass"
  chmod +x "${BIN_DIR}/Morass"
  echo "Installed standalone -> ${BIN_DIR}/Morass"
fi

echo "Done. Rescan plugins in your DAW (or restart it) to find Morass."
