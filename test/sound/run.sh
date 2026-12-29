#!/bin/sh
# Plays every sound in an emulated Next and compares it with the original's. The
# sound card stays closed: the WAV files are made from the logged writes.
#
#   test/sound/run.sh [50] [60]       the video modes; both with no argument
#
# NEX      the program of test/next/sound_main.c, with its link map in MAP
# HARNESS  the folder of the pinesy harness
# IMAGES   a folder for the images of the SD card
# PYTHON   a Python with the module z80
# ROM      a file that ends with the 48K ROM that the machine has
# GATE     a command that waits for its turn and then starts the emulator, or
#          nothing
# LIMIT    seconds for a run, 100 with none
# OUT      a folder for the files of the run. OUT/wav gets each sound as the
#          original has it and as ours
here=$(cd "$(dirname "$0")" && pwd)
for v in NEX MAP HARNESS IMAGES PYTHON ROM OUT; do
    eval "x=\$$v"
    [ -n "$x" ] || { echo "Set $v. The top of $0 says what it is." >&2; exit 2; }
done
root=$here/../..
address() { sed -n "s/^_$1  *= \\\$\\([0-9A-F]*\\).*/\\1/p" "$MAP"; }
one() {
    d=$OUT/$1
    mkdir -p "$d"
    rm -f "$d/result"
    cat > "$d/sound$1.scn" <<S
put $NEX /s/sound.nex
put $root/original/ELITE128.TAP /s/ELITE128.TAP
autostart .cd "/s"
autostart .nexload sound.nex
no-network
mame -nothrottle
seconds 60
S
    SOUND_STAGE=$(address stage) SOUND_MARK=$(address mark) SOUND_OUT=$d/result \
        SOUND_60=$([ "$1" = 60 ] && echo 1) \
        PINESY_HARNESS_PROBE=$here/probe.lua PINESY_HARNESS_IMAGES=$IMAGES/$1 \
        PINESY_HARNESS_RUNS=$d/runs \
        SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER=dummy \
        $GATE timeout -k 5 "${LIMIT:-100}" "$HARNESS/run.py" "$d/sound$1.scn" > "$d/log" 2>&1
}
modes=${*:-50 60}
for m in $modes; do one "$m"; done         # one emulator at a time
status=0
for m in $modes; do
    echo "== $m Hz"
    "$PYTHON" "$here/compare.py" "$OUT/$m/result" "$OUT/wav/$m" || status=1
done
exit $status
