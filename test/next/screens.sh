#!/bin/bash
# screens.sh NEX MAP: runs the screens on the Next and compares its tilemap with
# the C on this computer. MAP is the link map of the NEX. Variables:
#   PINESY_HARNESS   the folder of the harness, with run.py
#   ELITE_IMAGES     a folder for the images of the SD card
#   PYTHON           a Python with the module z80
#   ELITE_TAPE       the tape file, if it is not in original/
set -e
for v in PINESY_HARNESS ELITE_IMAGES; do
    [ -n "${!v}" ] || { echo "Set $v." >&2; exit 2; }
done
[ $# = 2 ] || { sed -n '2,3p' "$0" >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd); root=$here/../..
nex=$(cd "$(dirname "$1")" && pwd)/$(basename "$1"); map=$2
tape=${ELITE_TAPE:-$root/original/ELITE128.TAP}
out=$root/build/test/screens; mkdir -p "$out"
python=${PYTHON:-python3}
sh "$root/test/screens/run.sh" none
"$python" "$here/screens.py" cases "$out/screens.so" "$map" "$out/cases"
# Two files that are no commanders: a wrong check value, and too short.
"$python" -c 'import sys; open(sys.argv[1], "wb").write(b"ELI\1" + bytes(104)); open(sys.argv[2], "wb").write(b"ELI\1")' \
    "$out/BROKEN.ELI" "$out/SHORT.ELI"
cat > "$out/screens.scn" <<S
put $nex /elite/Elite.nex
put $tape /elite/ELITE128.TAP
put $out/BROKEN.ELI /elite/BROKEN.ELI
put $out/SHORT.ELI /elite/SHORT.ELI
autostart .cd "/elite"
autostart .nexload Elite.nex
no-network
mame -nothrottle
seconds 400
S
rm -f "$out/result"
status=0
(cd "$PINESY_HARNESS" && CASES="$out/cases" OUT="$out/result" PINESY_HARNESS_PROBE="$here/screens.lua" \
    PINESY_HARNESS_IMAGES="$ELITE_IMAGES" PINESY_HARNESS_RUNS="$out/runs" \
    timeout -k 5 "${TIME_LIMIT:-110}" ./run.py "$out/screens.scn") > "$out/run.log" 2>&1 || status=$?
[ -s "$out/result" ] || { echo "The Next gave no result (exit $status):"; tail -20 "$out/run.log"; exit 1; }
"$python" "$here/screens.py" check "$out/screens.so" "$map" "$out/result"
