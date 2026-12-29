#!/usr/bin/env python3
"""Paints the loading screen: art/loading/screen.png, in 256 colours.

It reads the pixels and colours of the original from original/, so it has no
shape of it. Needs Pillow. After it:

    tools/masks.py palette loading art/loading/screen.png
    tools/masks.py make loading

The badge is cast gold with the light from above and the left: each part of the
metal is a hill, highest in its middle. What is black outside the badge is
space. The bird is fire, and the letters are steel.
"""
import math
import os
import random
import sys

from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
W, H = 256, 192
PLACE = 172                     # game.cfg, [loading] place


def original():
    with open(os.path.join(ROOT, 'original', 'ELITE128.TAP'), 'rb') as f:
        s = f.read()[PLACE:PLACE + 6912]
    ink = [[(s[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7))) & 1
            for x in range(W)] for y in range(H)]
    attr = [[s[6144 + (y >> 3) * 32 + (x >> 3)] for x in range(W)] for y in range(H)]
    return ink, attr


def outside(ink):
    """The paper that joins the edge of the screen."""
    out = [[0] * W for _ in range(H)]
    todo = [(x, y) for x in range(W) for y in (0, H - 1)] + [(x, y) for y in range(H) for x in (0, W - 1)]
    while todo:
        x, y = todo.pop()
        if 0 <= x < W and 0 <= y < H and not out[y][x] and not ink[y][x]:
            out[y][x] = 1
            todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return out


def depth(solid, most):
    """For each pixel of a part, the steps to its edge, at most `most`."""
    d = [[most if solid[y][x] else 0 for x in range(W)] for y in range(H)]
    for y in range(H):
        for x in range(W):
            if d[y][x]:
                d[y][x] = min(d[y][x], 1 + min(d[y - 1][x] if y else 0, d[y][x - 1] if x else 0))
    for y in reversed(range(H)):
        for x in reversed(range(W)):
            if d[y][x]:
                d[y][x] = min(d[y][x], 1 + min(d[y + 1][x] if y < H - 1 else 0, d[y][x + 1] if x < W - 1 else 0))
    return d


def ramp(stops, n):
    """n colours of 3 bits a channel through the stops."""
    out = []
    for i in range(n):
        t = i * (len(stops) - 1) / (n - 1)
        k = min(int(t), len(stops) - 2)
        out.append(tuple(round(a + (b - a) * (t - k)) for a, b in zip(stops[k], stops[k + 1])))
    return out


GOLD = ramp([(1, 0, 0), (3, 1, 0), (5, 3, 0), (7, 5, 0), (7, 7, 2), (7, 7, 6)], 14)
FIRE = ramp([(2, 0, 0), (5, 0, 0), (7, 2, 0), (7, 5, 0), (7, 7, 3)], 8)
STEEL = ramp([(2, 2, 4), (4, 4, 6), (7, 7, 7)], 8)
SPACE = [(0, 0, 0), (1, 1, 3), (3, 3, 5), (4, 4, 4), (7, 7, 7)]
BADGE = 84, 180                 # columns that have no letters beside it
FIRST = {'space': 1, 'gold': 16, 'fire': 32, 'steel': 48}


def main():
    ink, attr = original()
    out = outside(ink)
    d = depth(ink, 5)
    rnd = random.Random(1984)
    im = Image.new('P', (W, H), 0)
    px = im.load()
    for y in range(H):
        for x in range(W):
            colour = attr[y][x] & 7
            if colour == 7 and BADGE[0] <= x < BADGE[1]:
                colour = 6              # cells at its edge that are white
            if not ink[y][x]:
                if out[y][x] or colour != 6:
                    star = rnd.random() < .004
                    px[x, y] = FIRST['space'] + (rnd.randint(1, 4) if star else 0)
                else:
                    px[x, y] = FIRST['gold']        # a groove in the metal
                continue
            if colour == 6:
                # The slope of the hill: towards the light is lighter.
                left = d[y][x] - (d[y][x - 1] if x else 0)
                above = d[y][x] - (d[y - 1][x] if y else 0)
                right = d[y][x] - (d[y][x + 1] if x < W - 1 else 0)
                below = d[y][x] - (d[y + 1][x] if y < H - 1 else 0)
                v = 7 + 1.6 * (above + left) / 1.0 - 1.6 * (below + right)
                v += 2.2 * math.sin((x * .5 + y) / 17)          # the sky in the metal
                v += (96 - y) / 48
                px[x, y] = FIRST['gold'] + max(2, min(13, round(v)))
            elif colour == 2:
                top, bottom = 134, 156
                v = (y - top) / (bottom - top) * 7
                px[x, y] = FIRST['fire'] + max(1, min(7, round(v)))
            else:
                px[x, y] = FIRST['steel'] + 7 - (y % 8 if y % 8 < 7 else 6)
    pal = [(0, 0, 0)] * 256
    for name, colours in (('space', SPACE), ('gold', GOLD), ('fire', FIRE), ('steel', STEEL)):
        pal[FIRST[name]:FIRST[name] + len(colours)] = colours
    pal[227] = (7, 0, 6)
    im.putpalette([round(c * 255 / 7) for p in pal for c in p])
    to = os.path.join(ROOT, 'art', 'loading', 'screen.png')
    os.makedirs(os.path.dirname(to), exist_ok=True)
    im.save(to)


if __name__ == '__main__':
    sys.exit(main())
