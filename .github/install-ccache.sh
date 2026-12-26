#!/bin/bash
# Installs the compiler cache on Windows in the folder $1. On Linux, it is a package of Ubuntu.
set -euo pipefail

version=4.14.4
sha256=e3084bd3660319dd27d561edb95e33a926b11ca1617985ea50ed8a2ec24fe80e

mkdir -p "$1"
archive=$(mktemp)
curl --fail --silent --show-error --location --output "$archive" \
  "https://github.com/ccache/ccache/releases/download/v$version/ccache-$version-windows-x86_64.zip"
echo "$sha256  $archive" | sha256sum --check
"$SYSTEMROOT/System32/tar.exe" -xf "$(cygpath -w "$archive")" -C "$(cygpath -w "$1")" --strip-components=1 "ccache-$version-windows-x86_64/ccache.exe"
rm "$archive"
