#!/bin/bash
# Installs the shader compiler of the pinned Vulkan SDK in the folder $1. tools/shaders/compile.cmake needs this version.
set -euo pipefail

version=1.4.370.0
sha256=bb620dd5874ca198e07aebaff9a5824af6dc15074927dc93c43dc525bf42fdc4

mkdir -p "$1"
archive=$(mktemp)
curl --fail --silent --show-error --location --retry 3 --output "$archive" \
  "https://sdk.lunarg.com/sdk/download/$version/linux/vulkansdk-linux-x86_64-$version.tar.xz"
echo "$sha256  $archive" | sha256sum --check
tar --extract --file "$archive" --directory "$1" --strip-components=3 "$version/x86_64/bin/glslc"
rm "$archive"
