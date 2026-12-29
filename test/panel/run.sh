#!/bin/sh
# Runs the panel in an emulated Next and compares it with the original's code.
#
#   test/panel/run.sh [dials|scanner|compass ...]     all of them with no name
#
# NEX      the program of test/next/panel_main.c, with its link map in MAP
# HARNESS  the folder of the pinesy harness
# IMAGES   a folder for the images of the SD card
# PYTHON   a Python with the module z80
# OUT      a folder for the files of the run
# GATE     may be a command that starts the emulator when it is its turn
here=$(cd "$(dirname "$0")" && pwd)
for v in NEX MAP HARNESS IMAGES PYTHON OUT; do
    eval "x=\$$v"
    [ -n "$x" ] || { echo "Set $v. The top of $0 says what it is." >&2; exit 2; }
done
root=$here/../..
status=0
for part in ${*:-dials scanner compass}; do
    d=$OUT/$part
    mkdir -p "$d"
    "$PYTHON" "$here/cases.py" make "$part" "$MAP" "$d" || exit 1
    cat > "$d/panel.scn" <<S
put $NEX /p/panel.nex
put $root/original/ELITE128.TAP /p/ELITE128.TAP
autostart .cd "/p"
autostart .nexload panel.nex
no-network
mame -nothrottle
seconds 90
S
    PANEL_MARK=$(cat "$d/mark") PANEL_CASES=$d/cases PANEL_OUT=$d/result \
        PINESY_HARNESS_PROBE=$here/probe.lua PINESY_HARNESS_IMAGES=$IMAGES/$part \
        PINESY_HARNESS_RUNS=$d/runs \
        SDL_AUDIODRIVER=dummy $GATE timeout -k 5 100 "$HARNESS/run.py" "$d/panel.scn" > "$d/log" 2>&1
    "$PYTHON" "$here/cases.py" check "$part" "$MAP" "$d" || status=1
done
exit $status
