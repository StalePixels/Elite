#!/bin/sh
# run.sh: compares src/screens and src/title with the original's own code, on
# this computer. PYTHON is a Python with the module z80. ELITE_TAPE is the tape
# file, if it is not in original/. With names of groups of compare.py, such as
# deals, only those run.
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$here/../..
out=$root/build/test/screens
mkdir -p "$out"
quiet=
[ "$(uname)" != Darwin ] || quiet=-Wl,-w      # its linker warns of an alignment
clang -shared $quiet -fPIC -std=gnu11 -O1 -Wall -Wextra -Wno-unused-parameter -fpack-struct=1 \
    -D__z88dk_fastcall= -D__z88dk_callee= '-D__preserves_regs(...)=' -D__naked= \
    -I"$here/host" -I"$root/src" -I"$root/lib/gitinit2gameshit/src" \
    "$here/host/host.c" "$root/src/game/state.c" "$root/src/game/rnd.c" \
    "$root/src/screens/text.c" "$root/src/screens/galaxy.c" "$root/src/screens/trade.c" \
    "$root/src/screens/prompt.c" "$root/src/screens/pages.c" "$root/src/screens/deals.c" \
    "$root/src/screens/charts.c" "$root/src/screens/screens.c" "$root/src/screens/far.c" \
    "$root/src/title/title.c" "$root/src/title/record.c" \
    -o "$out/screens.so"
[ "$1" != none ] || exit 0      # only the library, for test/next/screens.sh
compare() { "${PYTHON:-python3}" "$here/compare.py" "$out/screens.so" "$@"; }
if [ $# != 0 ]; then
    compare "$@"
    exit
fi
# All groups, in two processes.
compare numbers texts names markets notices finds files galaxies pages &
other=$!
status=0
compare deals || status=1
wait $other || status=1
exit $status
