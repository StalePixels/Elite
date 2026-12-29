#!/usr/bin/env python3
"""Plays scenes in the emulator, 18 pictures each and one of them 100, and checks
three things.

- Nothing is left behind: the last picture, in a buffer that was used and wiped
  all the time, is the same as the same picture in a buffer that was black.
- No pixel changes in rows 128 to 191.
- Time: prints how long a picture takes, and fails over the limit. The heavy
  scenes have three times the limit.

usage: test_scenes.py [--pictures FILE.png] [scene ...]
"""
import sys

from scenes import SCENES
from viewlib import Script, picture

LIMIT = .040        # 25 pictures a second
# More at once, and nearer, than a flight has. They only must end.
HEAVY = ('six near', 'six Cobras near', 'fight, all fire', 'station very near', 'station near, six Cobras',
         'sun and planet near, six')
LONG = 'three near'
SEED = bytes([0x5A, 0xC3])


def main():
    args, file = sys.argv[1:], None
    if args[:1] == ['--pictures']:
        file, args = args[1], args[2:]
    s = Script()
    s.poke('options', 0)
    s.poke('cmdr', [2, 2, 2, 2], 41)            # lasers in all four views
    s.rows_below()
    marks = []
    for name, (ships, worlds, roll, pitch, speed, more) in SCENES.items():
        if args and name not in args:
            continue
        s.poke('view', 0)
        s.poke('witch', 0)
        s.poke('firing', more.get('firing', 0))
        s.worlds(*worlds)
        s.ships(*ships)
        s.rates(roll, pitch, speed)
        s.poke('pass_count', 100)
        s.reset()
        n = 100 if name == LONG else 18
        for i in range(n):
            s.poke('pass_count', 100 - i // 8)
            s.poke('pass_step', i % 8)
            s.draw()
        # twice the same moment: the second time in a black buffer
        s.put('star_seed', SEED)
        s.draw()
        s.save()
        s.put('star_seed', SEED)
        s.black()
        s.draw()
        s.save()
        marks.append((name, s.draws - 2 - n, s.draws - 2))
    s.rows_below()
    got, times = s.run('scenes', 12 + s.draws // 20)
    bad = 0
    for i, (name, a, b) in enumerate(marks):
        used, fresh = got[4 + 2 * i], got[5 + 2 * i]
        wrong = sum(p != q for p, q in zip(used, fresh))
        t = times[a + 2:b]                      # both buffers are used by then
        slow = max(t) > (3 * LIMIT if name in HEAVY else LIMIT)
        print('%-26s %5.1f ms, at most %5.1f ms%s%s' % (name, sum(t) / len(t) * 1e3, max(t) * 1e3,
              ', TOO SLOW' if slow else '', ', %d PIXELS LEFT' % wrong if wrong else ''))
        bad += slow + (wrong > 0)
    if file:
        from PIL import Image
        n = (len(marks) + 2) // 3
        im = Image.new('RGB', (3 * 516, n * 260), (60, 60, 60))
        for i in range(len(marks)):
            im.paste(picture(got[4 + 2 * i], 2), (i % 3 * 516, i // 3 * 260))
        im.save(file)
    below = got[:4] != got[-4:]
    print('rows 128 to 191: ' + ('CHANGED' if below else 'unchanged'))
    return bad > 0 or below


if __name__ == '__main__':
    sys.exit(main())
