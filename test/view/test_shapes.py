#!/usr/bin/env python3
"""Compares ships in the emulator with exact maths, for all 19 types.

For each type, many places and turns, near ones and ones across the edges of
the view too. A pixel that is well inside a face that surely shows must have a
colour of a hull or a mark, and one that is well outside of all of the ship must
be space or a star (not tested for ships with spikes). "Well" is 2 pixels, and
more for a corner that is so near that the 7 bits of an axis are worth more. The faces that show must be the same,
except those seen almost along their plane.

usage: test_shapes.py [turns for each type]
"""
import math
import random
import sys

from exact import Seen, Shape, cross, rows, unit
from viewlib import Script, ship

EMPTY = bytes([1] * 4 + [0] * 252)         # 1 for space and stars


def turn(r):
    nose = unit([r.gauss(0, 1) for _ in range(3)])
    a = unit([r.gauss(0, 1) for _ in range(3)])
    side = unit(cross(a, nose))
    return nose, unit(cross(nose, side))


def as_kept(v):
    """The axis with the 7 bits that a slot keeps, for 128."""
    return tuple(math.copysign(min(127, abs(round(c * 127))), c) / 127 for c in v)


def scenes(per_type):
    r = random.Random(7)
    for kind in range(1, 20):
        shape = Shape(kind)
        size = max(math.dist(v, (0, 0, 0)) for v in shape.v)
        for i in range(per_type):
            view = i % 4
            far = size * r.choice((1.2, 2, 3, 5, 8))
            x = r.uniform(-1, 1) * (far * .5 + size * (.6 if i % 3 == 0 else -.3))
            y = r.uniform(-1, 1) * (far * .25 + size * (.6 if i % 3 == 0 else -.3))
            p = {0: (x, y, far), 1: (-x, y, -far), 2: (-far, y, x), 3: (far, y, -x)}[view]
            nose, roof = turn(r)
            yield kind, shape, tuple(round(c) for c in p), nose, roof, view


def main():
    per_type = int(sys.argv[1]) if len(sys.argv) > 1 else 12
    list_ = list(scenes(per_type))
    s = Script()
    s.rates()
    s.poke('witch', 1)          # no sun and no planet
    for kind, shape, p, nose, roof, view in list_:
        s.ships(ship(kind, p, nose, roof))
        s.poke('view', view)
        s.reset()
        s.draw()
        s.save()
        s.dump('shows', 16)
    got, _ = s.run('shapes', 90)
    bad = faces = 0
    for i, (kind, shape, p, nose, roof, view) in enumerate(list_):
        image, shows = got[2 * i:2 * i + 2]
        nose, roof = as_kept(nose), as_kept(roof)
        seen = Seen(shape, p, cross(roof, nose), roof, nose, view)
        faults = []
        inner, outer = [], []
        size = max(math.dist(v, (0, 0, 0)) for v in shape.v)
        for f, ring in shape.faces:
            d = seen.facing(ring)
            if d > 0:
                outer.append(seen.polygon(ring))
            if abs(d) < max(1.5, math.dist(p, (0, 0, 0)) * .02):
                outer.append(seen.polygon(ring) if d > 0 else seen.polygon(ring)[::-1])
                continue
            faces += 1
            if d > 0:
                inner.append(seen.polygon(ring))
            if sum(g == f for g, _ in shape.faces) == 1 and bool(shows[f]) != (d > 0):
                faults.append('face %d %s' % (f, 'is hidden' if d > 0 else 'shows'))
        near = max(4, min(c[2] for c in seen.c))
        well = 2 + 256 * size / 127 / near
        bare = image.translate(EMPTY)
        holes = 0
        for q in inner:
            for y, (a, b) in enumerate(rows(q, -well)):
                if a <= b:
                    holes += sum(bare[y * 256 + a:y * 256 + b + 1])
        spill = 0
        if not shape.loose:
            mask = bytearray(bare)
            for q in outer:
                for y, (a, b) in enumerate(rows(q, well)):
                    if a <= b:
                        mask[y * 256 + a:y * 256 + b + 1] = b'\1' * (b + 1 - a)
            spill = len(mask) - sum(mask)
        if holes:
            faults.append('%d holes' % holes)
        if spill:
            faults.append('%d pixels outside' % spill)
        if faults:
            bad += 1
            print('type %d view %d at %s nose %s roof %s: %s'
                  % (kind, view, p, tuple(round(c, 2) for c in nose), tuple(round(c, 2) for c in roof), ', '.join(faults)))
    print('%d ships, %d faces, %d with faults' % (len(list_), faces, bad))
    return bad > 0


if __name__ == '__main__':
    sys.exit(main())
