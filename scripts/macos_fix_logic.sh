#!/usr/bin/env bash
#
# Diagnose & repair "Logic doesn't see Morass / rescan hangs" on macOS.
#
# That hang during Logic's Plugin Manager "Reset & Rescan" is Apple's `auval`
# failing to load the component. This script inspects the installed Audio Unit
# the same way auval/Logic does, repairs the common breakages (wrong CPU arch
# can't be repaired — only reported; quarantine + broken/missing signature can),
# clears the AU caches Logic reads, and then runs auval so you SEE the real
# error instead of a blank window.
#
# Usage:
#   bash scripts/macos_fix_logic.sh
#
# Safe to run repeatedly. Only touches Morass + AU caches. Uses sudo only if the
# component lives in the system /Library folder.
set -uo pipefail

PLUGIN="Morass"
AU_TYPE="aufx"; AU_SUBTYPE="Mora"; AU_MANU="Mrss"   # must match CMakeLists.txt
LOG="${TMPDIR:-/tmp}/morass_auval.log"

bold() { printf '\033[1m%s\033[0m\n' "$*"; }
ok()   { printf '  \033[32m✓\033[0m %s\n' "$*"; }
warn() { printf '  \033[33m!\033[0m %s\n' "$*"; }
bad()  { printf '  \033[31m✗\033[0m %s\n' "$*"; }

# --- 1. Locate the installed component -----------------------------------
USER_AU="$HOME/Library/Audio/Plug-Ins/Components/${PLUGIN}.component"
SYS_AU="/Library/Audio/Plug-Ins/Components/${PLUGIN}.component"

COMP=""
[[ -d "$USER_AU" ]] && COMP="$USER_AU"
[[ -z "$COMP" && -d "$SYS_AU" ]] && COMP="$SYS_AU"

bold "==> 1. Locating ${PLUGIN}.component"
if [[ -z "$COMP" ]]; then
  bad "No ${PLUGIN}.component found in either:"
  echo "      $USER_AU"
  echo "      $SYS_AU"
  echo "    Install it first (run the .pkg, or scripts/build_and_install_macos.sh)."
  exit 1
fi
ok "Found: $COMP"

# sudo only needed for the system location
SUDO=""
if [[ "$COMP" == /Library/* ]]; then SUDO="sudo"; warn "System location — will use sudo for repairs."; fi

BIN="$COMP/Contents/MacOS/${PLUGIN}"
if [[ ! -f "$BIN" ]]; then
  bad "Bundle is missing its executable: $BIN"
  echo "    The bundle is corrupt — reinstall/rebuild it."
  exit 1
fi

# --- 2. CPU architecture (THE common Intel failure) ----------------------
bold "==> 2. CPU architecture"
HOST_ARCH="$(uname -m)"
ARCHS="$(lipo -archs "$BIN" 2>/dev/null || echo '?')"
echo "    This Mac: $HOST_ARCH      Binary slices: $ARCHS"
NEED="$HOST_ARCH"
[[ "$HOST_ARCH" == "x86_64" ]] && NEED="x86_64"
[[ "$HOST_ARCH" == "arm64"  ]] && NEED="arm64"
if echo " $ARCHS " | grep -q " $NEED "; then
  ok "Contains a '$NEED' slice your CPU can run."
else
  bad "Binary has NO '$NEED' slice — it cannot run on this Mac."
  echo "    >>> This is almost certainly why Logic can't load it. <<<"
  echo "    You need a build that includes '$NEED' (a universal arm64;x86_64"
  echo "    binary, or an x86_64 build). Re-download/rebuild — see notes at end."
  ARCH_FATAL=1
fi

# --- 3. Quarantine flag (Gatekeeper) -------------------------------------
bold "==> 3. Gatekeeper quarantine"
if xattr -p com.apple.quarantine "$BIN" >/dev/null 2>&1 \
   || xattr -lr "$COMP" 2>/dev/null | grep -q com.apple.quarantine; then
  warn "Quarantine flag present (downloaded file) — removing it."
  $SUDO xattr -dr com.apple.quarantine "$COMP" 2>/dev/null \
    && ok "Quarantine cleared." || bad "Could not clear quarantine."
else
  ok "Not quarantined."
fi

# --- 4. Code signature ----------------------------------------------------
bold "==> 4. Code signature"
echo "    --- codesign -dv ---"
codesign -dv --verbose=2 "$COMP" 2>&1 | sed 's/^/    /' || true
if codesign --verify --deep --strict "$COMP" >/dev/null 2>&1; then
  ok "Signature is valid."
else
  warn "Signature missing or broken (zips/cross-builds invalidate the seal)."
  warn "Applying an ad-hoc signature so macOS will load it."
  if $SUDO codesign --force --deep --sign - "$COMP" >/dev/null 2>&1; then
    ok "Ad-hoc signed."
  else
    bad "Ad-hoc sign failed."
  fi
fi

# --- 5. Clear the AU caches Logic / auval read ---------------------------
bold "==> 5. Clearing AudioUnit caches (forces a clean rescan)"
rm -rf "$HOME/Library/Caches/AudioUnitCache" 2>/dev/null || true
rm -f  "$HOME/Library/Caches/com.apple.audiounits.cache" 2>/dev/null || true
$SUDO rm -rf "/System/Library/Caches/com.apple.audiounits.cache" 2>/dev/null || true
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true
ok "Caches cleared, registrar reset."

# --- 6. Validate exactly like Logic does ---------------------------------
bold "==> 6. Running auval (this is what Logic's rescan runs)"
if [[ "${ARCH_FATAL:-0}" == "1" ]]; then
  warn "Skipping auval — no runnable slice for this CPU (fix arch first)."
else
  echo "    Command: auval -v $AU_TYPE $AU_SUBTYPE $AU_MANU"
  echo "    Full log: $LOG"
  echo "    -------------------------------------------------------------"
  if auval -v "$AU_TYPE" "$AU_SUBTYPE" "$AU_MANU" 2>&1 | tee "$LOG" | tail -n 25 | sed 's/^/    /'; then
    echo "    -------------------------------------------------------------"
    if grep -q "AU VALIDATION SUCCEEDED" "$LOG"; then
      ok "auval PASSED — restart Logic; Morass appears under Audio FX > Morass Audio."
    else
      warn "auval finished but did not report success — see $LOG"
    fi
  else
    echo "    -------------------------------------------------------------"
    bad "auval did NOT pass. The lines above show where it stopped — send me $LOG."
  fi
fi

bold "==> Done."
echo "If it still fails: quit Logic completely first, re-run this, then reopen Logic."
echo "Architecture problems can't be repaired here — they need a rebuild that"
echo "includes a slice for your CPU ($HOST_ARCH)."
