#!/usr/bin/env python3
"""The colours of the set `game`, and its file gfx/palettes/game.nxp.

Each part of the picture has a table of its own: {first index: colours}. A
colour is (red, green, blue), each from 0 to 7. docs/engine.md has the ranges.
The programs in this folder that paint pictures take their colours from here.

    tools/art/palette.py        writes the file
"""
import os
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
CLEAR = 227

# 0 to 127: space and the hulls. src/view/view.h names the first 16.
SPACE = [
    (0, 0, 0),
    (7, 7, 7), (4, 4, 5), (2, 2, 3),                    # stars, near to far
    (0, 0, 3), (0, 2, 5), (1, 4, 6), (4, 6, 7),         # a blue planet
    (4, 0, 0), (7, 2, 0), (7, 4, 0), (7, 6, 1), (7, 7, 5),      # fire and the sun
    (3, 7, 3), (7, 1, 4), (3, 7, 7),                    # our beam, their shots, glass
]
# Each material: 4 shades of a hull, dark to light. src/view/shapes.c has the
# same order.
HULLS = [
    [(2, 2, 3), (3, 3, 4), (4, 5, 5), (6, 6, 7)],       # stone, light
    [(1, 1, 2), (2, 2, 3), (3, 3, 4), (4, 4, 5)],       # stone, dark
    [(2, 2, 2), (4, 4, 4), (5, 5, 5), (7, 7, 7)],       # white
    [(2, 0, 0), (4, 0, 0), (6, 1, 1), (7, 3, 2)],       # red
    [(3, 2, 0), (4, 3, 0), (6, 5, 0), (7, 7, 1)],       # yellow
    [(1, 2, 2), (2, 3, 3), (3, 4, 5), (5, 6, 7)],       # steel
    [(0, 1, 1), (0, 2, 1), (1, 3, 2), (2, 5, 3)],       # dark green
    [(3, 1, 0), (5, 2, 0), (6, 3, 0), (7, 5, 1)],       # orange
    [(2, 0, 0), (3, 1, 0), (4, 2, 1), (5, 3, 2)],       # rust
    [(1, 1, 0), (2, 2, 1), (4, 3, 2), (5, 4, 3)],       # brown
    [(1, 1, 1), (2, 2, 2), (3, 3, 2), (5, 5, 4)],       # dust
    [(0, 0, 3), (0, 1, 5), (1, 2, 7), (2, 4, 7)],       # blue
    [(2, 2, 3), (3, 4, 5), (5, 5, 6), (7, 7, 7)],       # silver
    [(0, 1, 2), (0, 3, 3), (1, 4, 4), (2, 6, 6)],       # teal
    [(2, 2, 1), (4, 3, 2), (5, 4, 3), (7, 6, 4)],       # sand
    [(2, 0, 0), (4, 0, 1), (5, 0, 1), (7, 2, 2)],       # crimson
    [(1, 1, 1), (1, 1, 2), (2, 2, 2), (3, 3, 3)],       # iron
    [(3, 2, 0), (4, 3, 0), (6, 4, 1), (7, 6, 2)],       # gold
    [(1, 0, 2), (2, 1, 4), (3, 2, 5), (5, 3, 7)],       # violet
    [(1, 1, 2), (1, 2, 3), (2, 3, 4), (3, 4, 5)],       # slate
    [(0, 0, 2), (1, 1, 3), (1, 2, 4), (2, 3, 5)],       # navy
    [(0, 2, 4), (1, 3, 5), (2, 4, 6), (4, 6, 7)],       # sky
    [(3, 0, 2), (5, 1, 3), (6, 2, 4), (7, 4, 5)],       # rose
    [(1, 0, 1), (2, 0, 2), (3, 1, 3), (5, 2, 4)],       # plum
    [(1, 2, 0), (2, 4, 0), (3, 6, 1), (5, 7, 2)],       # lime
    [(0, 1, 0), (0, 2, 0), (1, 4, 1), (2, 5, 2)],       # moss
    [(3, 1, 0), (5, 3, 0), (7, 4, 0), (7, 6, 2)],       # amber
    [(1, 1, 0), (2, 2, 0), (3, 4, 1), (5, 5, 2)],       # olive
]
VIEW = {0: SPACE, 16: [shade for hull in HULLS for shade in hull]}

# 128 to 191: the panel. Each ramp goes from dark to light, and src/panel/
# panel.h has the same first indexes.
PANEL = {
    128: [(0, 0, 0), (1, 1, 1), (2, 2, 2), (3, 3, 3), (4, 4, 4), (5, 5, 5), (6, 6, 6), (7, 7, 7)],    # metal
    136: [(0, 1, 1), (0, 2, 1), (0, 2, 2), (0, 3, 3)],                  # glass of the scanner
    140: [(0, 3, 2), (0, 4, 3), (1, 5, 4), (3, 7, 5)],                  # its grid
    144: [(0, 2, 0), (0, 4, 0), (1, 6, 1), (5, 7, 4)],                  # green
    148: [(3, 2, 0), (5, 4, 0), (7, 6, 0), (7, 7, 4)],                  # yellow
    152: [(3, 0, 0), (5, 0, 0), (7, 1, 0), (7, 4, 3)],                  # red
    156: [(0, 2, 4), (0, 3, 6), (1, 5, 7), (5, 7, 7)],                  # blue
    160: [(3, 1, 0), (5, 2, 0), (7, 4, 0), (7, 6, 3)],                  # amber
    164: [(1, 1, 1), (2, 2, 2), (3, 3, 3), (5, 5, 5)],                  # a lamp that is off
    168: [(1, 0, 0), (0, 0, 0), (2, 0, 3)],     # a dial: ground, shadow, ground with a pod
    172: [(4, 5, 6), (5, 6, 7), (7, 7, 7)],                             # labels
    176: [(0, 0, 0), (0, 0, 1), (1, 1, 2), (2, 2, 3)],                  # the face round the scanner
}

# 192 to 223: charts and screens.
SCREENS = {
    192: [(0, 0, 1), (0, 1, 2), (0, 1, 3), (1, 3, 5)],      # ground, band, box, edge of a box
    196: [(0, 1, 2), (0, 1, 3), (0, 2, 4), (1, 3, 5)],      # the bar of the title
    200: [(2, 5, 7), (6, 4, 0), (0, 1, 1), (1, 6, 2), (0, 1, 0)],   # rules, grid, circle and reach of the fuel
    # The stars, from rich industry to poor farms.
    205: [(4, 6, 7), (2, 5, 7), (5, 4, 7), (7, 3, 6), (7, 4, 1), (7, 7, 2), (4, 7, 2), (2, 6, 4)],
    213: [(0, 0, 2), (0, 1, 2), (0, 1, 3), (0, 2, 4)],      # the planet behind the data
    217: [(2, 0, 0), (3, 0, 0), (7, 3, 1)],                 # red
    220: [(1, 0, 2), (2, 0, 3), (5, 3, 7)],                 # violet
    223: [(7, 7, 7)],
}

TABLES = (VIEW, PANEL, SCREENS)


def colours():
    """All 256 colours."""
    out = [(0, 0, 0)] * 256
    out[CLEAR] = (7, 0, 6)
    for table in TABLES:
        for first, ramp in table.items():
            out[first:first + len(ramp)] = ramp
    return out


def for_png():
    """The colours as Pillow's putpalette takes them."""
    return [round(c * 255 / 7) for rgb in colours() for c in rgb]


def main():
    data = bytearray()
    for r, g, b in colours():
        data += bytes([r << 5 | g << 2 | b >> 1, b & 1])
    to = os.path.join(ROOT, 'gfx', 'palettes', 'game.nxp')
    os.makedirs(os.path.dirname(to), exist_ok=True)
    with open(to, 'wb') as f:
        f.write(data)


if __name__ == '__main__':
    sys.exit(main())
