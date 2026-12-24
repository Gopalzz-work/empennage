#!/bin/bash
# Starts an app, lets it run for 5 seconds and asks it to end. Usage: run-example.sh <program>
set -euo pipefail

# Empennage leaves the signals to the app. With this value, SDL3 changes SIGTERM into its quit event, which ends emp_run.
export SDL_NO_SIGNAL_HANDLERS=0
"$1" &
app=$!
sleep 5
kill -TERM "$app" # It fails if the app ended already.
wait "$app"
echo "The app ran and ended without an error."
