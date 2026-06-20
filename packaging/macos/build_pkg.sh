#!/usr/bin/env bash
#
# Builds a distributable macOS installer (.pkg) and a .dmg for Morass.
#
# Code-signing and notarization are OPT-IN: they run automatically when the
# relevant environment variables are set (populated from repo secrets in CI),
# and are skipped otherwise so local/unsigned builds still succeed.
#
#   DEVELOPER_ID_APP        e.g. "Developer ID Application: Your Name (TEAMID)"
#   DEVELOPER_ID_INSTALLER  e.g. "Developer ID Installer: Your Name (TEAMID)"
#   AC_USERNAME             Apple ID for notarization
#   AC_PASSWORD             app-specific password
#   AC_TEAM_ID              Apple Developer Team ID
#
set -euo pipefail

PRODUCT="Morass"
# Prefer the CI-exported tag version; fall back to git describe, then 0.0.0.
# (The `|| echo` idiom is wrong here: sed succeeds on empty input, so a failed
#  git describe would otherwise yield an EMPTY version, not 0.0.0.)
VERSION="${MORASS_VERSION:-}"
VERSION="${VERSION#v}"
if [[ -z "${VERSION}" ]]; then
  VERSION="$(git describe --tags --always 2>/dev/null | sed 's/^v//')"
  VERSION="${VERSION:-0.0.0}"
fi
IDENTIFIER="com.morassaudio.morass"

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
ARTEFACTS="${ROOT}/build/${PRODUCT}_artefacts/Release"
DIST="${ROOT}/dist"
STAGE="$(mktemp -d)"

mkdir -p "${DIST}"

AU="${ARTEFACTS}/AU/${PRODUCT}.component"
VST3="${ARTEFACTS}/VST3/${PRODUCT}.vst3"

echo "==> Packaging ${PRODUCT} ${VERSION}"

# --- Verify universal (Intel + Apple Silicon) before shipping ------------
# A release MUST run on both architectures; refuse to package otherwise.
for bundle in "${AU}" "${VST3}"; do
  [[ -d "${bundle}" ]] || continue
  bin="${bundle}/Contents/MacOS/${PRODUCT}"
  archs="$(lipo -archs "${bin}" 2>/dev/null || echo '?')"
  echo "    ${bundle##*/} -> ${archs}"
  for need in x86_64 arm64; do
    if ! echo "${archs}" | grep -qw "${need}"; then
      echo "!!  ${bin} is missing the ${need} slice (not universal) — aborting." >&2
      exit 1
    fi
  done
done
echo "==> Universal (x86_64 + arm64) confirmed."

# --- Code-signing of the bundles -----------------------------------------
# With a Developer ID we do a proper, notarizable signature. Without one we
# still apply an AD-HOC signature: it costs nothing, is required for the binary
# to load on Apple Silicon, and replaces any seal broken by cross-building so
# Gatekeeper won't silently refuse to load the plugin.
if [[ -n "${DEVELOPER_ID_APP:-}" ]]; then
  echo "==> Code-signing plugin bundles (Developer ID)"
  for bundle in "${AU}" "${VST3}"; do
    [[ -d "${bundle}" ]] && codesign --force --deep --options runtime --timestamp \
      --sign "${DEVELOPER_ID_APP}" "${bundle}"
  done
else
  echo "==> DEVELOPER_ID_APP not set — applying ad-hoc signatures (unsigned dist)"
  for bundle in "${AU}" "${VST3}"; do
    [[ -d "${bundle}" ]] && codesign --force --deep --sign - "${bundle}"
  done
fi

# --- Lay out the install payload -----------------------------------------
PAYLOAD="${STAGE}/payload"
mkdir -p "${PAYLOAD}/Library/Audio/Plug-Ins/Components"
mkdir -p "${PAYLOAD}/Library/Audio/Plug-Ins/VST3"

[[ -d "${AU}"   ]] && cp -R "${AU}"   "${PAYLOAD}/Library/Audio/Plug-Ins/Components/"
[[ -d "${VST3}" ]] && cp -R "${VST3}" "${PAYLOAD}/Library/Audio/Plug-Ins/VST3/"

COMPONENT_PKG="${STAGE}/${PRODUCT}-component.pkg"
pkgbuild --root "${PAYLOAD}" \
         --identifier "${IDENTIFIER}" \
         --version "${VERSION}" \
         --install-location "/" \
         "${COMPONENT_PKG}"

FINAL_PKG="${DIST}/${PRODUCT}-${VERSION}.pkg"
productbuild --package "${COMPONENT_PKG}" "${FINAL_PKG}"

# --- Optional installer signing + notarization ---------------------------
if [[ -n "${DEVELOPER_ID_INSTALLER:-}" ]]; then
  echo "==> Signing installer package"
  SIGNED="${STAGE}/signed.pkg"
  productsign --sign "${DEVELOPER_ID_INSTALLER}" "${FINAL_PKG}" "${SIGNED}"
  mv "${SIGNED}" "${FINAL_PKG}"

  if [[ -n "${AC_USERNAME:-}" && -n "${AC_PASSWORD:-}" && -n "${AC_TEAM_ID:-}" ]]; then
    echo "==> Notarizing"
    xcrun notarytool submit "${FINAL_PKG}" \
      --apple-id "${AC_USERNAME}" --password "${AC_PASSWORD}" \
      --team-id "${AC_TEAM_ID}" --wait
    xcrun stapler staple "${FINAL_PKG}"
  fi
else
  echo "==> DEVELOPER_ID_INSTALLER not set — skipping installer signing/notarization"
fi

# --- Wrap the .pkg in a .dmg ---------------------------------------------
DMG="${DIST}/${PRODUCT}-${VERSION}.dmg"
hdiutil create -volname "${PRODUCT} ${VERSION}" \
               -srcfolder "${FINAL_PKG}" \
               -ov -format UDZO "${DMG}"

rm -rf "${STAGE}"
echo "==> Done:"
ls -lh "${DIST}"
