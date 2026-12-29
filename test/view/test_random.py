#!/usr/bin/env python3
"""Draws random states that a flight hardly has, to find garbage.

Ships of all types anywhere: on us, behind us, half out of the view, at the
limits of a coordinate, firing and exploding, in all views, with the sun and the
planet at any distance, and all turn rates. Each is drawn for a few pictures in
buffers that are used and wiped. Then the last picture must be the same in a
black buffer, rows 128 to 191 must not change, and the program must go on.

usage: test_random.py [states [seed]]
"""
import random
import sys

from exact import cross, unit
from viewlib import Script, ship

SEED = bytes([0x5A, 0xC3])


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 60
    r = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
    s = Script()
    s.poke('cmdr', [1, 2, 3, 4], 41)
    s.rows_below()
    states = []
    for k in range(n):
        slots = []
        for i in range(8):
            if r.random() < .35:
                slots.append(ship(0))
                continue
            reach = r.choice((40, 120, 300, 1000, 5000, 65535))
            nose = unit([r.gauss(0, 1) for _ in range(3)])
            side = unit(cross(unit([r.gauss(0, 1) for _ in range(3)]), nose))
            slots.append(ship(r.randint(1, 19), [r.randint(-reach, reach) for _ in range(3)], nose,
                              unit(cross(nose, side)), speed=r.randint(0, 39), accel=r.choice((0, 3, -4)),
                              roll=r.randint(0, 255), pitch=r.randint(0, 255),
                              flags=r.choice((0, 0x40, 0x48, 0x48, 0x20)), role=r.choice((0, 1, 4))))
        world = lambda: [r.randint(-1, 1) * r.choice((0, 3000, 40000, 300000, 8388607)) for _ in range(3)]
        worlds = world(), world()
        states.append((slots, worlds))
        s.poke('witch', r.random() < .1)
        s.poke('view', r.randint(0, 3))
        s.poke('firing', r.randint(0, 1))
        s.worlds(*worlds)
        s.ships(*slots)
        s.rates(r.randint(-15, 15), r.randint(-15, 15), r.randint(0, 31))
        if r.random() < .3:
            s.reset()
        for i in range(5):
            s.poke('pass_count', 200 - k)
            s.poke('pass_step', 2 * i)
            s.draw()
        s.put('star_seed', SEED)
        s.draw()
        s.save()
        s.put('star_seed', SEED)
        s.black()
        s.draw()
        s.save()
    s.rows_below()
    got, times = s.run('random', 12 + s.draws // 12)
    bad = 0
    for k in range(n):
        used, fresh = got[4 + 2 * k], got[5 + 2 * k]
        wrong = [i for i in range(0x8000) if used[i] != fresh[i]]
        if wrong:
            bad += 1
            print('state %d: %d pixels, first at x %d y %d, %d and %d'
                  % (k, len(wrong), wrong[0] & 255, wrong[0] >> 8, used[wrong[0]], fresh[wrong[0]]))
    below = got[:4] != got[-4:]
    print('%d states, %d with pixels left. Rows 128 to 191 %s. The slowest picture took %.0f ms'
          % (n, bad, 'CHANGED' if below else 'unchanged', max(times) * 1e3))
    return bad > 0 or below


if __name__ == '__main__':
    sys.exit(main())
