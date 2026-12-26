#!/bin/bash
# Puts the pinned dependencies in the folder $1, for EMP_DEPS_DIR. docs/build.md describes this folder.
# The folders without a use in a build are left out, because they make the cache of CI large and slow.
set -euo pipefail

folder=$1
pins=$(dirname "$0")/../cmake/EmpPins.cmake

get() {
  local name=$1 repo=$2 commit
  shift 2
  commit=$(sed -n "s/^set(EMP_PIN_${name^^} \([0-9a-f]\{40\}\)).*/\1/p" "$pins")
  test -n "$commit"
  mkdir -p "$folder/$name"
  curl --fail --silent --show-error --location "https://github.com/$repo/archive/$commit.tar.gz" |
    tar --extract --gzip --directory "$folder/$name" --strip-components=1 "${@/#/--exclude=*-$commit/}"
}

get lvgl lvgl/lvgl demos docs examples scripts tests
get sdl3 libsdl-org/SDL docs examples test
get freetype freetype/freetype docs tests
get mimalloc microsoft/mimalloc docs test
get vulkan_headers KhronosGroup/Vulkan-Headers registry
