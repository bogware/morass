#!/usr/bin/env bash
#
# Packages the built Linux artefacts into a distributable tarball:
#   Morass-<version>-linux.tar.gz  containing  Morass.vst3/, Morass, install.sh, README
#
# Run after `cmake --build build --config Release`.
set -euo pipefail

PRODUCT="Morass"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
# Prefer the CI-exported tag version; fall back to git describe, then 0.0.0.
# (A bare `|| echo 0.0.0` after sed never fires — sed succeeds on empty input.)
VERSION="${MORASS_VERSION:-}"
VERSION="${VERSION#v}"
if [[ -z "${VERSION}" ]]; then
  VERSION="$(git -C "$ROOT" describe --tags --always 2>/dev/null | sed 's/^v//')"
  VERSION="${VERSION:-0.0.0}"
fi
ART="${ROOT}/build/${PRODUCT}_artefacts/Release"
DIST="${ROOT}/dist"
STAGE="$(mktemp -d)/${PRODUCT}-${VERSION}-linux"

mkdir -p "${DIST}" "${STAGE}"

[[ -d "${ART}/VST3/${PRODUCT}.vst3" ]] && cp -R "${ART}/VST3/${PRODUCT}.vst3" "${STAGE}/"
[[ -f "${ART}/Standalone/${PRODUCT}"  ]] && cp "${ART}/Standalone/${PRODUCT}" "${STAGE}/"
cp "${ROOT}/packaging/linux/install.sh" "${STAGE}/"
chmod +x "${STAGE}/install.sh"

cat > "${STAGE}/README.txt" <<EOF
Morass ${VERSION} — Linux

Run ./install.sh to install for your user (~/.vst3 and ~/.local/bin),
or 'sudo ./install.sh --system' for a system-wide install.
Then rescan plugins in your DAW.
EOF

TARBALL="${DIST}/${PRODUCT}-${VERSION}-linux.tar.gz"
tar -czf "${TARBALL}" -C "$(dirname "${STAGE}")" "$(basename "${STAGE}")"

echo "==> Wrote ${TARBALL}"
ls -lh "${DIST}"
