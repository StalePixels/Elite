#!/usr/bin/env python3
"""Follows ships over many passes and checks that nothing jumps.

The state of each pass comes from the original's own routine for the movement of
a ship (0xDCE0), run in a Z80 in Python from the player's file. The view draws
8 pictures a pass. Its guess for the end of a pass must be near the state that
the rules then give, and each pass must start where the picture before ended.

It needs the Python module z80, as well as what viewlib.py asks for.
"""
import random
import sys

import z80

from viewlib import MEMORY, Script, ship, coord
from exact import unit, cross

STOP = 0x5E00
TRACK = 45          # bytes of a track_t


class Rules(z80.Z80Machine):
    """The original's code block in a Z80."""

    def __init__(self):
        super().__init__()
        self.set_memory_block(0x6048, MEMORY.data)

    def call(self, address, **registers):
        for r, v in registers.items():
            setattr(self, r, v)
        self.sp = 0x5FC0
        self.set_memory_block(0x5FC0, bytes([STOP & 255, STOP >> 8]))
        self.pc = address
        self.set_breakpoint(STOP)
        while self.pc != STOP:
            self.ticks_to_stop = 20000
            self.run()

    def after_pass(self, slot, roll, pitch, speed):
        at = 0x6048
        self.set_memory_block(at, slot)
        sign = lambda v: abs(v) | (128 if v < 0 else 0)
        self.set_memory_block(0x7042, bytes([sign(roll), sign(pitch), speed]))
        self.call(0xDCE0, ix=at, iy=slot[0x23] | slot[0x24] << 8)
        self.call(0xE791, ix=at)
        for axis in (9, 15, 21):
            self.call(0xDCA3, ix=at + axis)
        return bytes(self.memory[at:at + 0x27])


def place(slot):
    return [(-1 if slot[3 * i + 2] & 128 else 1) * (slot[3 * i] | slot[3 * i + 1] << 8 | (slot[3 * i + 2] & 127) << 16)
            for i in range(3)]


def axes(slot):
    return [-(slot[10 + 2 * i] & 127) if slot[10 + 2 * i] & 128 else slot[10 + 2 * i] for i in range(6)]


def longs(b):
    return [int.from_bytes(b[4 * i:4 * i + 4], 'little', signed=True) for i in range(3)]


def main():
    r = random.Random(3)
    rules = Rules()
    s = Script()
    s.poke('witch', 1)
    s.poke('view', 0)
    slots = []
    for i in range(6):
        nose = unit([r.gauss(0, 1) for _ in range(3)])
        side = unit(cross(unit([r.gauss(0, 1) for _ in range(3)]), nose))
        slots.append(ship(r.choice((13, 9, 14, 17, 2, 12)), (r.randint(-900, 900), r.randint(-500, 500), 2500 + 500 * i),
                          nose, unit(cross(nose, side)), speed=r.randint(0, 30), accel=r.choice((0, 0, 1, -1)),
                          roll=r.choice((0, 0x80, 0xC0, 5)), pitch=r.choice((0, 0x80, 0xC0, 7))))
    slots.append(bytes(0x27))
    slots.append(bytes(0x27))
    s.reset()
    history = []
    roll, pitch, speed = 0, 0, 10
    for n in range(24):
        roll = max(-15, min(15, roll + r.randint(-4, 5)))
        pitch = max(-15, min(15, pitch + r.randint(-4, 4)))
        s.rates(roll, pitch, speed)
        s.ships(*slots)
        s.poke('pass_count', 200 - n)
        length = (8, 5, 27, 6, 40)[n % 5]
        s.poke('pass_length', length)
        for step in (0, length - 1):
            s.poke('pass_step', step)
            s.draw()
        s.dump('tracks', 6 * TRACK, 24)
        history.append(list(slots))
        slots = [rules.after_pass(b, roll, pitch, speed) if b[0x22] else b for b in slots]
    got, _ = s.run('motion', 60)
    worst_place = worst_axis = jumps = lost = 0
    for n in range(1, len(got)):
        for i in range(6):
            old, new = got[n - 1][TRACK * i:TRACK * i + TRACK], got[n][TRACK * i:TRACK * i + TRACK]
            if not history[n][i][0x22]:
                continue
            guess, start, true = longs(old[12:]), longs(new), place(history[n][i])
            far = max(map(abs, true))
            worst_place = max(worst_place, max(abs(a - b) for a, b in zip(guess, true)) / max(far, 1) * 256)
            byte = lambda b: b - 256 if b > 127 else b
            guess_axes = [byte(b) for b in old[33:39]]
            worst_axis = max(worst_axis, max(abs(a - b) for a, b in zip(guess_axes, axes(history[n][i]))))
            if start != guess:
                jumps += 1
    print('a guess is at most %.1f pixels and %d of 128 of an axis from the rules' % (worst_place, worst_axis))
    print('%d passes of 6 ships, %d jumps' % (len(got) - 1, jumps))
    return jumps > 0 or worst_place > 3 or worst_axis > 12


if __name__ == '__main__':
    sys.exit(main())
