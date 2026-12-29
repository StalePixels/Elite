#!/bin/sh
# The flight of script.h on the Next in the emulator and on this computer: the
# state after each pass must be the same. It also prints the time of a pass.
#
# HARNESS is the folder of the pinesy harness, IMAGES a folder for its card
# images. PART builds a part and puts it in build/parts. BUILD=release tests the
# release build. SKIP_BUILD=1 takes the NEX that is there. GATE is a command that
# the emulator is started with, to let one run at a time.
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
: "${HARNESS:?set HARNESS to the folder of the pinesy harness}"
: "${IMAGES:?set IMAGES to a folder for card images}"
: "${PART:=$root/build/part.sh}"
: "${TAPE:=$root/original/ELITE128.TAP}"
: "${BUILD:=debug}"
part=$root/build/parts/flight
if [ -z "$SKIP_BUILD" ]; then
    mkdir -p "$part/src"
    cp "$here/script.h" "$part/src/flight_script.h"
    if [ "$BUILD" = release ]; then "$PART" flight release; else "$PART" flight; fi || exit 1
fi
nex=$part/build/$BUILD/Elite.nex
map=$part/build/$BUILD/tmp/Elite.map
[ -f "$nex" ] || { echo "no $nex" >&2; exit 1; }
out=$(mktemp -d) || exit 1
trap 'rm -rf "$out"' EXIT
clang -O1 -w -D__z88dk_fastcall= -D__z88dk_callee= -fpack-struct=1 -I "$root/src" \
    "$here/script.c" "$root"/src/flight/*.c "$root/src/game/state.c" \
    "$root/src/game/rnd.c" -o "$out/script" 2>/dev/null || exit 1
"$out/script" "$TAPE" > "$out/ours.txt" || exit 1
at() { sed -n "s/^_$1  *= \$\([0-9A-F]*\).*/\1/p" "$map"; }
FLIGHT_MARK=$(at mark) FLIGHT_SUM=$(at script_sum) FLIGHT_SHIPS=$(at script_ships)
FLIGHT_OUT=$out/next.txt
export FLIGHT_MARK FLIGHT_SUM FLIGHT_SHIPS FLIGHT_OUT
cat > "$out/flight.scn" <<S
put $nex /e/Elite.nex
put $TAPE /e/ELITE128.TAP
autostart .cd "/e"
autostart .nexload Elite.nex
no-network
mame -nothrottle
layer2 14 end
seconds ${SECONDS_RUN:-45}
S
(cd "$HARNESS" && PINESY_HARNESS_PROBE=$root/test/next/flight.lua PINESY_HARNESS_IMAGES=$IMAGES \
    PINESY_HARNESS_RUNS=$part/runs $GATE timeout -k 5 110 ./run.py "$out/flight.scn") > "$out/run.txt" 2>&1
python3 -I - "$out/ours.txt" "$out/next.txt" <<'P' || { tail -5 "$out/run.txt"; exit 1; }
import collections, sys
ours = [l.split() for l in open(sys.argv[1])]
there = [l.split() for l in open(sys.argv[2])]
ended = bool(there) and there[-1] == ['end']
there = there[:-1] if ended else there
for i, (a, b) in enumerate(zip(ours, there)):
    if a != b[:2]:
        sys.exit('pass %d: this computer %s, the Next %s' % (i, a, b))
t = collections.defaultdict(list)
for n, _, us in there:
    t[int(n)].append(float(us) / 1000)
for n in sorted(t):
    print('%d ships: %4d passes, mean %5.2f ms, longest %5.2f ms' % (n, len(t[n]), sum(t[n]) / len(t[n]), max(t[n])))
if not ended or len(there) != len(ours):
    sys.exit('the Next did %d of %d passes' % (len(there), len(ours)))
print('the same state after %d passes' % len(ours))
P
