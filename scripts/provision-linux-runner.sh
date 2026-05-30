#!/usr/bin/env bash
#
# One-time provisioning for a self-hosted Linux GitHub Actions runner that builds
# Morass. JUCE needs system dev libraries (freetype, fontconfig, ALSA, X11, GL) to
# compile its graphics/audio/GUI modules.
#
# Run ONCE on the runner host (it needs root for apt):
#     sudo bash scripts/provision-linux-runner.sh
#
# After this, the CI workflow builds without needing passwordless sudo in the job.
set -euo pipefail

if [[ "${EUID}" -ne 0 ]]; then
  echo "Please run as root:  sudo bash scripts/provision-linux-runner.sh" >&2
  exit 1
fi

apt-get update
apt-get install -y --no-install-recommends \
  build-essential cmake ninja-build pkg-config \
  libasound2-dev libjack-jackd2-dev \
  libx11-dev libxext-dev libxinerama-dev libxrandr-dev libxcursor-dev libxcomposite-dev \
  libfreetype6-dev libfontconfig1-dev libgl1-mesa-dev \
  libcurl4-openssl-dev xvfb unzip curl

echo "Morass Linux runner provisioned. Re-run the failed CI job."
