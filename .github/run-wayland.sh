#!/bin/bash
# Runs a command in the Wayland compositor labwc, without a monitor. Usage: run-wayland.sh <display scale> <command>...
set -euo pipefail

scale=$1
shift
XDG_RUNTIME_DIR=$(mktemp --directory) # Its owner is the only user with access, as Wayland requires.
export XDG_RUNTIME_DIR
log=$XDG_RUNTIME_DIR/labwc.log
WLR_BACKENDS=headless WLR_RENDERER=pixman labwc > "$log" 2>&1 &
compositor=$!

stop() {
  kill -CONT "$compositor" 2> /dev/null || true # A failed test can leave it stopped.
  kill -TERM "$compositor" 2> /dev/null || true # It ended already after an error.
  wait "$compositor" || true
  rm -r "$XDG_RUNTIME_DIR"
}
trap stop EXIT

for _ in {1..100}; do
  socket=$(find "$XDG_RUNTIME_DIR" -name 'wayland-*' -type s -printf '%f')
  if [ -n "$socket" ]; then break; fi
  sleep 0.1
done
if [ -z "$socket" ]; then
  echo "labwc did not start:"
  cat "$log"
  exit 1
fi

export WAYLAND_DISPLAY=$socket
# The file of the socket exists a short time before labwc accepts a connection.
for _ in {1..100}; do
  if wlr-randr > /dev/null 2>&1; then break; fi
  sleep 0.1
done
export SDL_VIDEO_DRIVER=wayland # Without a Wayland window, the app then stops and does not use X11.
export EMP_TEST_SCALE=$scale # platform_real_window compares it with the scale of its window.
export EMP_TEST_COMPOSITOR=$compositor # platform_wayland_image stops the compositor for a short time.
unset DISPLAY
wlr-randr --output HEADLESS-1 --scale "$scale"
wlr-randr
status=0
"$@" || status=$?
if ! kill -0 "$compositor" 2> /dev/null; then
  echo "labwc ended before the command:"
  cat "$log"
  exit 1
fi
exit "$status"
