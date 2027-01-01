#!/bin/bash
# Starts the gallery, saves an image of the monitor and asks the gallery to end. .github/run-wayland.sh runs this script.
# Usage: check-wayland-gallery.sh <program> <image.ppm>
set -euo pipefail

program=$1
image=$2

# An empty desktop has few colors. The first page shows the colors of the theme, and its text has many shades.
count_colors() {
  python3 -I - "$1" << 'END'
import sys
with open(sys.argv[1], "rb") as file:
    assert file.readline() == b"P6\n"
    width, height = map(int, file.readline().split())
    assert file.readline() == b"255\n"
    pixels = file.read()
assert len(pixels) == width * height * 3
print(len({pixels[i:i + 3] for i in range(0, len(pixels), 3)}))
END
}

grim -t ppm "$image"
before=$(count_colors "$image")

# Empennage leaves the signals to the app. With this value, SDL3 changes SIGTERM into its quit event, which ends emp_run.
export SDL_NO_SIGNAL_HANDLERS=0
"$program" &
app=$!
sleep 5
grim -t ppm "$image"
kill -TERM "$app" # It fails if the app ended already.
wait "$app"

after=$(count_colors "$image")
echo "The monitor showed $before colors before the start of the gallery and $after with its first page."
test "$after" -gt $((before + 100))
