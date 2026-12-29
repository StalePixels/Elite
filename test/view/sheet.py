#!/usr/bin/env python3
"""Two contact sheets, to look at: every type of ship, near and far, and scenes.

usage: sheet.py SHIPS.png SCENES.png
"""
import math
import sys

from PIL import Image, ImageDraw

from exact import Shape, cross, unit
from scenes import BOTH_NEAR, FAR, NONE, SCENES, SUN, SUN_NEAR, WORLD, WORLD_NEAR, six
from viewlib import Script, picture, ship

NAMES = ('station', 'missile', 'escape pod', 'plate', 'canister', 'splinter', 'asteroid', 'rock', 'Viper',
         'Cobra trader', 'Python trader', 'Python', 'Cobra', 'Asp', 'Fer-de-lance', 'Thargoid', 'Sidewinder',
         'Krait', 'Thargon')


def axes(turn, tip, lean=.25):
    """Nose turned from us by `turn`, up by `tip`, and a roll."""
    nose = (math.sin(turn) * math.cos(tip), math.sin(tip), -math.cos(turn) * math.cos(tip))
    side = unit(cross((math.sin(lean), math.cos(lean), 0), nose))
    return nose, unit(cross(nose, side))


POSES = [(2.0, axes(.6, -.35)), (2.0, axes(2.5, -.3, -.3)), (2.6, axes(-1.2, .5, .5)), (6, axes(.8, -.4))]


def sheet(cells, columns, file):
    w, h = 512, 256
    im = Image.new('RGB', (columns * (w + 6), -(-len(cells) // columns) * (h + 6)), (70, 70, 70))
    for i, (name, pixels) in enumerate(cells):
        p = picture(pixels, 2)
        ImageDraw.Draw(p).text((6, 240), name, fill=(200, 200, 200))
        im.paste(p, (i % columns * (w + 6), i // columns * (h + 6)))
    im.save(file)


def main():
    s = Script()
    s.rates()
    s.poke('view', 0)
    s.poke('witch', 1)
    s.poke('cmdr', [2, 2, 2, 2], 41)
    names = []
    for kind in range(1, 20):
        size = max(math.dist(v, (0, 0, 0)) for v in Shape(kind).v)
        for far, (nose, roof) in POSES:
            s.reset()
            s.ships(ship(kind, (0, 0, size * far), nose, roof))
            s.draw()
            s.save()
            names.append(NAMES[kind - 1])
    ships = len(names)

    def scene(name, slots, worlds, view=0, pictures=1, what=1, step=0, **pokes):
        s.poke('witch', 0)
        s.poke('view', view)
        s.worlds(*worlds)
        s.ships(*slots)
        for k in ('firing', 'pass_step'):
            s.poke(k, 0)
        s.poke('pass_count', 100)
        for k, v in pokes.items():
            s.poke(k, v)
        s.reset()
        for i in range(pictures):
            s.poke('pass_count', 100 - i // 8)
            s.poke('pass_step', i % 8)
            s.draw(what)
        s.save()
        names.append(name)

    for name in ('fight, all fire', 'station', 'station very near', 'station near, six Cobras', 'six Cobras near'):
        slots, worlds, *_, more = SCENES[name]
        scene(name, slots, worlds, pictures=3, **more)
    scene('sun', [], SUN)
    scene('sun near', [], SUN_NEAR)
    for here in range(3):
        s.poke('cmdr', [0, here, 0, 0], 66)
        scene('planet %d' % here, [], WORLD)
    scene('planet near', [], WORLD_NEAR)
    scene('sun and planet near', [], BOTH_NEAR)
    around = [NONE, ship(13, (0, 0, 500), *axes(.6, -.3)), ship(9, (0, 0, -500), *axes(.6, -.3)),
              ship(17, (-500, 0, 0), *axes(.6, -.3)), ship(18, (500, 0, 0), *axes(.6, -.3))]
    for v, name in enumerate(('front', 'rear', 'left', 'right')):
        scene('view ' + name, around, FAR, view=v)
    hit = [NONE, ship(13, (-60, 20, 700), *axes(.6, -.3), flags=0x20)]
    for n in (3, 9, 17, 26, 36):
        scene('explosion, %d steps' % n, hit, FAR, pictures=n)
    for kind in (0, 1):
        for t in (4, 20, 45):
            scene('tunnel %d at %d' % (kind, t), [], FAR, what=3, ring_kind=kind, ring_time=[t, 0])
    scene('title', [NONE] * 7 + [ship(13, (0, 0, 512), *axes(.6, -.3))], FAR, what=4)
    scene('dots', [NONE] + [ship(k, (x, 900, 15000), *axes(.6, -.3)) for k, x in
                            ((13, -4000), (9, -2000), (14, 0), (16, 2000), (19, 4000))], FAR)
    got, _ = s.run('sheet', 20 + s.draws // 20)
    cells = list(zip(names, got))
    sheet(cells[:ships], 4, sys.argv[1])
    sheet(cells[ships:], 4, sys.argv[2])


if __name__ == '__main__':
    main()
