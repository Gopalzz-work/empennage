#!/bin/bash
# Installs the packages that a build of SDL3 with X11 and Wayland needs on Ubuntu 24.04 and later. The arguments are more packages.
set -euo pipefail

# Without the translations of the package descriptions, the update has less to download.
sudo apt-get -o Acquire::Languages=none update
sudo apt-get install --yes --no-install-recommends \
  ninja-build pkg-config \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxtst-dev \
  libwayland-dev libxkbcommon-dev libegl-dev libdecor-0-dev \
  xvfb "$@"
