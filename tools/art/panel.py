#!/usr/bin/env python3
"""Paints the instrument panel: art/panel/board.png, in the set `game`.

It reads the pixels of the original from original/, so it has none of its
shapes. Needs Pillow. After it:

    tools/art/palette.py
    tools/masks.py make panel

The board is steel, with the light from above. The frames of the original are
raised edges, and between them are sunk plates for the labels and the dials.
The middle is dark glass. The program draws the bars, the pointers, the lamps
and the missiles, so here they are empty or off.
"""
import math
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import palette  # noqa: E402

ROOT = palette.ROOT
W, H = 256, 64
PLACE = 7109 + 0xC800 - 0x6048          # game.cfg and docs/map.md

METAL, GLASS, GRID, OFF, DIAL, LABEL, FACE = 128, 136, 140, 164, 168, 172, 176

LEFT, RIGHT = 8, 247                    # the outer frame
TOP, BOTTOM = 7, 63
MIDDLE = 64, 190                        # columns of the glass
DIALS = (24, 62), (192, 230)            # columns of the dials
MISSILES = 24, 55                       # and of the missiles, in the last row
LAMP = 72, 16.5                         # the light for the condition
COMPASS = 180, 19, 10.5
SCANNER = 123.5, 37.5, 54, 21


def original():
    with open(os.path.join(ROOT, 'original', 'ELITE128.TAP'), 'rb') as f:
        s = f.read()[PLACE:PLACE + 2048]
    return [[s[(y & 7) << 8 | (y >> 3) << 5 | x >> 3] >> (7 - (x & 7)) & 1
             for x in range(W)] for y in range(H)]


def in_scanner(x, y):
    cx, cy, rx, ry = SCANNER
    return math.hypot((x - cx) / rx, (y - cy) / ry)


def steel(px):
    """The housing: a round edge above, and a post on each side."""
    edge = [0, 3, 5, 4, 3, 2, 1]
    for y in range(H):
        for x in range(W):
            if y < TOP:
                v = edge[y]
            else:
                side = x if x < LEFT else W - 1 - x
                v = [1, 2, 3, 4, 3, 2, 2, 1][min(side, 7)]
            px[x, y] = METAL + v
    for x in (3, W - 5):
        for y in (12, 35, 57):
            for dx, dy, v in ((0, 0, 7), (1, 0, 5), (0, 1, 4), (1, 1, 1), (2, 1, 1), (1, 2, 1), (0, 2, 2), (2, 0, 2)):
                px[x + dx, y + dy] = METAL + v


def frames(px, ink):
    """The raised edges, and the sunk plates for labels and dials."""
    for y in range(TOP, H):
        for x in range(LEFT, RIGHT + 1):
            if MIDDLE[0] <= x <= MIDDLE[1] and TOP < y < BOTTOM:
                continue
            row = (y - TOP) % 8
            on_line = row == 0 or x in (LEFT, RIGHT) or all(ink[k][x] for k in range(TOP, H))
            if on_line:
                px[x, y] = METAL + (4 if row == 0 else 3)
                continue
            dial = next((d for d in DIALS if d[0] <= x <= d[1]), None)
            if dial:
                last = y > 55
                if row in (1, 7):
                    px[x, y] = DIAL + 1
                    step = x - dial[0]
                    if row == 7 and not (last and dial is DIALS[0]) and step % 10 == 9 and step < 39:
                        px[x, y] = METAL + 4
                else:
                    px[x, y] = DIAL
                if last and dial is DIALS[0] and x > MISSILES[1] and ink[y][x]:
                    px[x, y] = METAL + 4
            elif ink[y][x]:
                px[x, y] = LABEL + (2 if row < 4 else 1 if row < 6 else 0)
            else:
                px[x, y] = METAL + (0 if row == 1 else 1)


def glass(px, ink):
    cx, cy = SCANNER[:2]
    dots = set()
    for y in range(TOP + 1, BOTTOM):
        for x in range(MIDDLE[0], MIDDLE[1] + 1):
            if in_scanner(x, y) < 1:
                front = cy - y >= abs(x - cx)           # what the front view shows
                px[x, y] = GLASS + (1 if front else 0)
            else:
                v = 1
                if y == TOP + 1 or x == MIDDLE[0]:
                    v = 0
                elif y == BOTTOM - 1 or x == MIDDLE[1]:
                    v = 2
                px[x, y] = FACE + v
            if ink[y][x] and math.hypot(x - LAMP[0], y - LAMP[1]) > 10 and \
                    math.hypot(x - COMPASS[0], y - COMPASS[1]) > 12:
                dots.add((x, y))
    # Three dots in a line, evenly apart, are a line: a dim one joins them.
    for x, y in dots:
        for dx in range(-4, 5):
            for dy in range(5):
                step = max(abs(dx), dy)
                if step < 2 or dx and dy and abs(dx) != dy:
                    continue
                line = [(x + dx * k, y + dy * k) for k in range(3)]
                if not all(p in dots for p in line):
                    continue
                for k in range(1, 2 * step):
                    p = x + dx * k // step, y + dy * k // step
                    if p not in dots and in_scanner(*p) < .95:
                        px[p] = GRID
    for x, y in dots:
        if sum(v == y for u, v in dots) < 12:
            continue
        far = next((k for k in range(1, 11) if (x + k, y) in dots), 0)
        for k in range(1, far):
            if in_scanner(x + k, y) < .93:
                px[x + k, y] = GRID
    for x, y in dots:
        if in_scanner(x, y) > .93:
            px[x, y] = GRID + (2 if y > 44 else 1)     # the near edge is lighter
        else:
            px[x, y] = GRID + (2 if y < cy and abs(cy - y - abs(x - cx)) < 1.6 else 1)


def round_things(px, ink):
    """The compass, and the light for the condition, which is off."""
    cx, cy, r = COMPASS
    for y in range(TOP + 1, 32):
        for x in range(MIDDLE[0], MIDDLE[1] + 1):
            d = math.hypot(x - cx, y - cy)
            if d < r + .6:
                if ink[y][x]:
                    light = -(x - cx) - 2 * (y - cy)
                    px[x, y] = METAL + (7 if light > 10 else 6 if light > 0 else 5 if light > -10 else 4)
                elif d < r:
                    px[x, y] = GLASS
                    if (x == cx or y == cy) and int(d) % 2 == 0 and d < r - 1:
                        px[x, y] = GRID
            d = math.hypot(x - LAMP[0], y - LAMP[1])
            if d < 9 and ink[y][x]:
                light = math.hypot(x - LAMP[0] + 2.5, y - LAMP[1] + 3)
                px[x, y] = OFF + (3 if light < 2 else 2 if light < 5 else 1 if light < 8.5 else 0)


def main():
    ink = original()
    im = Image.new('P', (W, H), 0)
    im.putpalette(palette.for_png())
    px = im.load()
    steel(px)
    frames(px, ink)
    glass(px, ink)
    round_things(px, ink)
    to = os.path.join(ROOT, 'art', 'panel', 'board.png')
    os.makedirs(os.path.dirname(to), exist_ok=True)
    im.save(to)


if __name__ == '__main__':
    sys.exit(main())
