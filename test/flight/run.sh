#!/bin/sh
# The rules in flight against the original's code. PYTHON is a Python 3 with the
# module z80. TAPE is the player's tape file, or original/ELITE128.TAP.
# JOBS is how many flights go at the same time, 2 when it is not set.
# run.sh [first seed] [flights] [passes in a flight]
here=$(cd "$(dirname "$0")" && pwd)
root=$here/../..
: "${PYTHON:?set PYTHON to a Python 3 with the module z80}"
: "${TAPE:=$root/original/ELITE128.TAP}"
[ -f "$TAPE" ] || { echo "no $TAPE: set TAPE" >&2; exit 1; }
out=$(mktemp -d) || exit 1
trap 'rm -rf "$out"' EXIT
clang -O1 -g -Wall -Wextra -Wno-unused-function -fpack-struct=1 -shared \
    -I "$root/src" -o "$out/flight.so" "$here/host.c" || exit 1
"$PYTHON" "$here/lockstep.py" "$out/flight.so" "$TAPE" "$@"
