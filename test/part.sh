#!/bin/bash
# part.sh NAME [make arguments]: builds one part alone, in build/parts/NAME, with
# test/next/NAME_main.c as its main.c. The other parts are left out.
# screens takes title with it.
# The NEX is build/parts/NAME/build/debug/Elite.nex, its map is in tmp/ beside it.
set -e
root=$(cd "$(dirname "$0")/.." && pwd); n=$1; shift
to=$root/build/parts/$n; mkdir -p "$to/src"
for f in Makefile banks.mk spooge.mk zpragma.inc game.cfg gfx tools lib original; do rsync -a --delete --exclude .git "$root/$f" "$to/"; done
rsync -a --exclude '*.lst' --exclude main.c --exclude config.h --exclude pics.h --exclude regions.h "$root/src/" "$to/src/"
with=$n; [ "$n" = screens ] && with="screens title"
for d in boot disk $with; do rsync -a --exclude config.h --exclude pics.h --exclude regions.h "$root/src/$d/" "$to/src/$d/"; done
for p in view flight panel screens title sound; do
    case " $with " in *" $p "*) false;; esac && { :> "$to/src/$p/main.lst"; [ "$p" = sound ] || :> "$to/src/$p/$p.lst"; } || :
done
# the pages of the view: one makes the ships, one moves things between two passes
for d in shapes motion; do
    mkdir -p "$to/src/$d"
    if [ "$n" = view ]; then rsync -a "$root/src/$d/" "$to/src/$d/"; else :> "$to/src/$d/$d.lst"; fi
done
grep -vE "^game/(loop|clock|video)\.c$|dma/sp_dma_fill\.c$" "$root/src/main.lst" > "$to/src/main.lst"
rsync -a "$root/test/next/${n}_main.c" "$to/src/main.c"
make -C "$to" "$@"
