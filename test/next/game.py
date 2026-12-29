#!/usr/bin/env python3
"""Plays the game in the emulator by a script.

    game.py SCRIPT [SECONDS]

SCRIPT has a line for each thing to do, with its time in seconds from the first
moment that the title is there:

    1.0 tap SPACE          0.2 seconds
    2.0 hold A 3.5
    4.0 poke cmdr+0x2d 05  bytes in hex, at a public variable of main memory
    4.0 poke head_of &heads+23   the address of a variable
    5.0 when view 0 20     waits until the byte has the value, at most 20 seconds
    6.0 snap
    9.0 end
    watch view 1           logs the variable when it changes, with its bytes

At the end it also gives the number of pictures that the game showed in each
second.

It needs these variables:
  GAME_NEX         the NEX, with its map in tmp/ beside it
  PINESY_HARNESS   the folder of the harness
  GAME_WORK        a folder for the run
  GAME_ORIGINAL    the original's file
GAME_60=1 runs the machine at 60 Hz.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def env(name):
    if not os.environ.get(name):
        sys.exit('set ' + name)
    return os.path.abspath(os.environ[name])


def main():
    nex, harness, work, tape = map(env, ('GAME_NEX', 'PINESY_HARNESS', 'GAME_WORK', 'GAME_ORIGINAL'))
    names = {}
    with open(os.path.join(os.path.dirname(nex), 'tmp', 'Elite.map')) as f:
        for line in f:
            m = re.match(r'_(\w+)\s*= \$([0-9A-F]+)', line)
            if m:
                names[m[1]] = int(m[2], 16) & 0xFFFF

    def place(text):
        name, _, more = text.partition('+')
        if name not in names:
            sys.exit('no variable ' + name)
        return '%04X' % (names[name] + int(more or '0', 0))

    def pointer(text):
        if text[0] != '&':
            return text
        a = place(text[1:])
        return a[2:] + a[:2]

    lines, watch = [], []
    with open(sys.argv[1]) as f:
        for line in f:
            w = line.split('#')[0].split()
            if not w:
                continue
            if w[0] == 'watch':
                watch.append('watch %s %s %s' % (w[1], place(w[1]), w[2] if len(w) > 2 else 1))
                continue
            t = float(w[0])
            if w[1] in ('tap', 'hold'):
                lines.append((t, 'down ' + w[2]))
                lines.append((t + (float(w[3]) if w[1] == 'hold' else .2), 'up ' + w[2]))
            elif w[1] in ('poke', 'when'):
                lines.append((t, ' '.join([w[1], place(w[2])] + [pointer(x) for x in w[3:]])))
            else:
                lines.append((t, w[1]))
    lines.sort(key=lambda x: x[0])
    os.makedirs(work, exist_ok=True)
    with open(os.path.join(work, 'script.txt'), 'w') as f:
        f.write(''.join(x + '\n' for x in watch))
        f.write('0 when %s 1 60\n' % place('game_waits'))
        f.write(''.join('%.3f %s\n' % x for x in lines))
    seconds = sys.argv[2] if len(sys.argv) > 2 else '60'
    with open(os.path.join(work, 'game.scn'), 'w') as f:
        f.write('put %s /elite/Elite.nex\nput %s /elite/ELITE128.TAP\nautostart .cd "/elite"\n'
                'autostart .nexload Elite.nex\nno-network\nmame -nothrottle\nseconds %s\n' % (nex, tape, seconds))
    e = dict(os.environ, GAME_OUT=work, GAME_FLIP=place('hidden_bank'), PINESY_HARNESS_PROBE=os.path.join(HERE, 'game.lua'),
             PINESY_HARNESS_RUNS=os.path.join(work, 'runs'), SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy')
    with open(os.path.join(work, 'run.txt'), 'w') as f:
        subprocess.run([os.path.join(harness, 'run.py'), os.path.join(work, 'game.scn')],
                       env=e, cwd=harness, stdout=f, stderr=subprocess.STDOUT)
    with open(os.path.join(work, 'log.txt')) as f:
        sys.stdout.write(f.read())


if __name__ == '__main__':
    main()
