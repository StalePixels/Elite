#!/usr/bin/env python3
"""The cases of test/panel/run.sh, and what the original's code makes of them.

    cases.py make PART MAP FOLDER       writes the files for the probe
    cases.py check PART MAP FOLDER      compares the result of the run

The original runs from the player's tape file: $ELITE_TAPE, or
original/ELITE128.TAP in the project.
"""
import os
import random
import re
import sys

try:
    import z80
except ImportError:
    sys.exit('This Python has no module z80. Set PYTHON to one that has it.')

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
STOP, STACK = 0x5C10, 0x5D6E
SPRITES = 29
WHOLE = 4 * 8192 + SPRITES * 5
BARS = [(24, 9 + 8 * n) for n in range(6)] + [(192, 9)] + [(192, 9 + 8 * n) for n in range(3, 7)]
BAR_NAMES = ['shield_front', 'shield_rear', 'fuel', 'cabin_heat', 'laser_heat', 'altitude', 'speed',
             'bank 1', 'bank 2', 'bank 3', 'bank 4']
GREEN, YELLOW, RED, BLUE, AMBER, OFF, GROUND, GROUND_POD = 144, 148, 152, 156, 160, 164, 168, 170
SHADES = [2, 3, 2, 1, 0]


class Original:
    def __init__(self):
        name = os.environ.get('ELITE_TAPE', os.path.join(ROOT, 'original', 'ELITE128.TAP'))
        try:
            with open(name, 'rb') as f:
                code = f.read()[7109:7109 + 40801]
        except OSError:
            sys.exit("No tape file. Set ELITE_TAPE to the player's ELITE128.TAP.")
        self.m = z80.Z80Machine()
        self.poke(0x6048, code)
        self.poke(0x5D70, code[0xC000 - 0x6048:0xC000 - 0x6048 + 0x2D8])
        self.m.set_breakpoint(STOP)

    def poke(self, a, data):
        self.m.set_memory_block(a, bytes(data))

    def call(self, address, ix=0):
        m = self.m
        m.sp, m.pc, m.ix = STACK, address, ix
        self.poke(STACK, [STOP & 255, STOP >> 8])
        for _ in range(50):
            m.ticks_to_stop = 1000000
            m.run()
            if m.pc == STOP:
                return
        sys.exit('the original does not return from %04x' % address)

    def clear(self):
        self.poke(0x4000, bytes(6144))

    def pixels(self):
        """The set pixels, rows from the top of the panel."""
        out = set()
        d = bytes(self.m.memory[0x4000:0x5800])
        for n, v in enumerate(d):
            if v:
                y = (n >> 5 & 0xC0) | (n >> 8 & 7) | (n >> 2 & 0x38)
                out |= {((n & 31) * 8 + b, y - 128) for b in range(8) if v & 0x80 >> b}
        return out


def coord(v, negative=None):
    a = abs(v)
    return bytes([a & 255, a >> 8 & 255, a >> 16 | (0x80 if (v < 0 if negative is None else negative) else 0)])


def value(b):
    a = b[0] | b[1] << 8 | (b[2] & 127) << 16
    return -a if b[2] & 128 else a


# --- the cases ---------------------------------------------------------------

def rate(v):
    return (abs(v) << 8 | (0x8000 if v < 0 else 0)).to_bytes(2, 'little')


def dial_cases():
    """All values up, down and at random, so that bars grow and shrink."""
    rnd = random.Random(1)
    order = list(range(161)) + list(range(160, -1, -5)) + [rnd.randrange(161) for _ in range(60)]
    out = []
    for i, v in enumerate(order):
        w = [(v + 23 * k) % 161 if i > 193 else v for k in range(11)]
        out.append({
            'bars': w, 'fuel': w[2] * 70 // 160, 'speed': v * 31 // 160,
            'roll': i % 31 - 15, 'pitch': 15 - i * 7 % 31, 'danger': (0, 2, 4, 6, 0x63)[i // 3 % 5],
            'pass': i % 4, 'missiles': i // 5 % 5, 'missile_state': i // 25 % 3, 'ecm': i // 4 % 2,
            'station': i // 6 % 2, 'pod': i // 50 % 2, 'enters': i == 0})
    return out


def scanner_ships():
    """Every high byte on each axis, then places at random, and 0 with both signs."""
    rnd = random.Random(2)
    out = []
    for axis in range(3):
        for high in range(66):
            for sign in (False, True):
                v = [0, 0, 0]
                v[axis] = high << 8 | rnd.randrange(256)
                s = [rnd.random() < .5 for _ in v]
                s[axis] = sign
                out.append((v, s))
    for _ in range(600):
        out.append(([rnd.randrange(0x4800) for _ in range(3)], [rnd.random() < .5 for _ in range(3)]))
    while len(out) % 8:
        out.append(([0, 0, 0], [True, False, True]))
    return out


def turns():
    """Rates for the places between two passes."""
    rnd = random.Random(3)
    return [(rnd.randint(-15, 15), rnd.randint(-15, 15)) for _ in range(40)]


def turn_ships(n):
    rnd = random.Random(100 + n)
    return [([rnd.randrange(0x3000) for _ in range(3)], [rnd.random() < .5 for _ in range(3)]) for _ in range(8)]


def ship(place, signs, role=0, kind=0):
    b = b''.join(coord(v, s) for v, s in zip(place, signs))
    b += bytes(0x21 - 9) + bytes([role, 50, 0, 0, 0, kind])
    assert len(b) == 0x27
    return b


KINDS = [(0, 0), (4, 0), (0, 4), (4, 4), (0, 1), (4, 1), (0, 2), (4, 2)]    # role, kind


def compass_cases():
    out = [(x, y, b) for x in range(-8, 9) for y in range(-8, 9) for b in ((x + y) & 1,)]
    return out + [(x, 3, b) for x in range(-8, 9) for b in (0, 1)]


# --- files for the probe -------------------------------------------------------

def symbols(name):
    with open(name) as f:
        return {m[1]: int(m[2], 16) for m in re.finditer(r'^_(\w+)\s*= \$([0-9A-Fa-f]+)', f.read(), re.M)}


def fields(part):
    """[(whole panel or sprites alone, {variable: bytes})]"""
    base = {'case_enters': b'\1', 'case_draws': b'\1', 'pass_step': b'\0', 'view': b'\0', 'ships': bytes(0x27 * 8)}
    out = []
    if part == 'dials':
        for c in dial_cases():
            b = c['bars']
            cm = bytearray(0x66)
            cm[0x2E], cm[0x2F], cm[0x35] = c['fuel'], c['missiles'], c['pod']
            out.append((True, dict(
                base, case_enters=bytes([c['enters']]), case_draws=b'\2', shield_front=[b[0]], shield_rear=[b[1]],
                cabin_heat=[b[3]], laser_heat=[b[4]], altitude=[b[5]], bank=b[7:11],
                rate_speed=rate(c['speed']), rate_roll=rate(c['roll']), rate_pitch=rate(c['pitch']),
                danger=[c['danger']], pass_count=[c['pass']], missile_state=[c['missile_state']],
                ecm_time=[c['ecm'] * 7], near_station=[c['station']], cmdr=cm)))
    elif part == 'scanner':
        s = scanner_ships()
        for i in range(0, len(s), 8):
            out.append((False, dict(base, ships=b''.join(ship(*p, *k) for p, k in zip(s[i:i + 8], KINDS)))))
        for n, (roll, pitch) in enumerate(turns()):
            for step in (0, 4, 8):
                out.append((False, dict(
                    base, ships=b''.join(ship(*p) for p in turn_ships(n)), pass_step=[step],
                    rate_roll=rate(roll), rate_pitch=rate(pitch))))
        # The time of a full scanner: 16 pictures, each second one after a pass.
        for n in range(16):
            out.append((False, dict(
                base, case_enters=b'\0', ships=b''.join(ship(*p) for p in turn_ships(0)), pass_step=[n & 7],
                pass_count=[n >> 3], rate_roll=rate(9), rate_pitch=rate(-9))))
    else:
        for x, y, b in compass_cases():
            out.append((False, dict(base, compass=[abs(x) | (128 if x < 0 else 0), abs(y) | (128 if y < 0 else 0), b])))
        for view in range(4):
            for laser in range(5):
                cm = bytearray(0x66)
                cm[0x29 + view] = laser
                out.append((False, dict(base, view=[view], cmdr=cm)))
    return out


def make(part, map_name, folder):
    s = symbols(map_name)
    with open(os.path.join(folder, 'mark'), 'w') as f:
        f.write('%x' % s['mark'])
    with open(os.path.join(folder, 'cases'), 'w') as f:
        for whole, what in fields(part):
            f.write(('W ' if whole else 'S ') + ' '.join('%x:%s' % (s[k], bytes(v).hex()) for k, v in what.items()) + '\n')


# --- the checks ------------------------------------------------------------------

bad = []


def want(ok, *what):
    if not ok:
        bad.append(' '.join(map(str, what)))


def ramp_of(n, v):
    """The colour of a bar by its level."""
    if n == 6:
        return BLUE
    if n == 2:
        return RED if v < 10 else AMBER
    if n in (3, 4):
        return RED if v >= 30 else YELLOW if v >= 20 else GREEN
    return RED if v < 10 else YELLOW if v < 20 else GREEN


def check_dials(data):
    o = Original()
    cases = dial_cases()
    want(len(data) == len(cases) * WHOLE, 'cases that ran:', len(data) // WHOLE, 'of', len(cases))
    for i, c in enumerate(cases[:len(data) // WHOLE]):
        d = data[i * WHOLE:]
        a, b = d[:16384], d[16384:32768]
        want(a == b, 'case', i, 'the buffers differ')
        ground = GROUND_POD if c['pod'] else GROUND
        # The original's dials, from the values that its own code works out.
        fuel = 2 * c['fuel'] + (2 * c['fuel'] >> 3)
        w = c['bars'][:2] + [fuel] + c['bars'][3:6] + [5 * c['speed'] + 5] + c['bars'][7:11] + \
            [21 + c['roll'], 21 + c['pitch']]
        o.clear()
        o.poke(0x7045, b''.join(bytes([v ^ 0xFF, v]) for v in w))
        o.call(0x7859)
        lit = o.pixels()
        for n, (x, y) in enumerate(BARS):
            for row in range(5):
                got = a[(y + row) * 256 + x:][:39]
                line = [(x + k, y + row) in lit for k in range(39)]
                # Its last column is the frame, at every value.
                exp = bytes(ramp_of(n, sum(line)) + SHADES[row] if k else ground for k in line)
                want(got == exp, 'case', i, BAR_NAMES[n], w[n], 'row', row, got.hex(), exp.hex())
        for n, y in ((11, 17), (12, 25)):
            for row in range(5):
                got = a[(y + row) * 256 + 192:][:39]
                exp = {k for k in range(39) if (192 + k, y + row) in lit}
                want({k for k in range(39) if got[k] != ground} == exp, 'case', i, 'pointer', n, w[n], got.hex(), exp)
        # Lamps: the ramp of the light, and which letters are on.
        dg = c['danger']
        if dg == 0x63:
            lamp = RED if c['pass'] & 2 else OFF
        elif dg == 0:
            lamp = OFF
        else:
            lamp = RED if dg == 2 or 0 in w[:2] else YELLOW if dg == 6 else GREEN
        got = a[16 * 256 + 72]
        want(lamp <= got < lamp + 4, 'case', i, 'condition', dg, got)
        for x, on, ramp, name in ((64, c['ecm'], AMBER, 'E.C.M.'), (176, c['station'], BLUE, 'station')):
            cell = {v for y in range(48, 63) for v in a[y * 256 + x:][:15] if OFF <= v < OFF + 4 or ramp <= v < ramp + 4}
            want(bool(cell) and all((v >= OFF) != on for v in cell), 'case', i, name, on, cell)
        boxes = [a[59 * 256 + 24 + 8 * k + 3] for k in range(4)]
        state = [OFF + 2, GREEN + 2, RED + 2][c['missile_state']]
        m = c['missiles']
        exp = [169 if k >= m else state if k == m - 1 else OFF + 2 for k in range(4)]
        want(boxes == exp, 'case', i, 'missiles', m, c['missile_state'], boxes, exp)
    return len(cases)


def sprites(d):
    out = []
    for n in range(SPRITES):
        x, y, a, v, e = d[n * 5:n * 5 + 5]
        if v & 0x80:
            want(e & 0x80 and v & 0x40 and not e & 0x3F, 'sprite', n, 'has a wrong form')
            out.append((x + (a & 1) * 256 - 32, y - 160, (v & 63) * 2 + (e >> 6 & 1), a >> 4, a >> 2 & 3))
        else:
            out.append(None)
    return out


def blip(s, n):
    """The stick and the dot of a ship: pixels of the stick, row and columns."""
    stick = set()
    for p in s[3 * n:3 * n + 2]:
        if p:
            stick |= {(p[0], p[1] + k) for k in range(p[2] + 1)}
    dot = s[3 * n + 2]
    want(dot is None or dot[2] == 16, 'the picture of a dot')
    return stick, dot


def scanned(o, bytes_of_ship):
    """The pixels that the original draws for one ship alone."""
    o.clear()
    o.poke(0x6048, bytes_of_ship + bytes(0x27 * 7))
    o.poke(0x8C14, b'\0')
    o.poke(0xDA11, b'\1')
    o.call(0x8C29)
    return o.pixels()


def check_scanner(data):
    o = Original()
    o.poke(0x8D8F, b'\xC9')             # it clears the top rows after the ships
    size = SPRITES * 5
    ships = scanner_ships()
    count = len(ships) // 8
    want(len(data) == (count + 3 * len(turns()) + 16) * size, 'cases that ran:', len(data) // size)
    slices = [0, 1, 2, 1, 3, 3, 4, 1]
    shown = 0
    for i, (place, signs) in enumerate(ships):
        d = data[i // 8 * size:]
        stick, dot = blip(sprites(d), i % 8)
        px = scanned(o, ship(place, signs))
        name = 'ship', [hex(v) for v in place], signs
        if not px:
            want(dot is None and not stick, *name, 'shows')
            continue
        shown += 1
        if dot is None:
            want(False, *name, 'does not show')
            continue
        want(dot[3] == slices[i % 8], *name, 'colour', dot[3])
        mine = stick | {(dot[0] + k, dot[1] + 1) for k in range(3)}
        mine = {p for p in mine if p[1] < 64}
        shift = 0
        if (3 * place[0] // 4) >> 8 == 4:       # its count of 0 for |x| of 4 is one row off
            shift = -1 if signs[0] else 1
        px = {(x, y - shift) for x, y in px}
        if mine != px and shift:
            mine = {p for p in mine if p[1] < 63}
            px = {p for p in px if p[1] < 63}
        if mine != px and 120 <= dot[0] + 2 < 128:
            # In this byte column it stops at the top of the panel.
            mine = {p for p in mine if p[1] >= 0}
            px = {p for p in px if p[1] >= 0}
        want(mine == px, *name, sorted(mine ^ px))
    want(shown > 300, 'only', shown, 'ships show')
    # Between two passes: at step 8 a ship is where the original's next pass has it.
    most = 0
    for n, (roll, pitch) in enumerate(turns()):
        views = [sprites(data[(count + 3 * n + k) * size:]) for k in range(3)]
        for i, (place, signs) in enumerate(turn_ships(n)):
            o.poke(0x7042, bytes([abs(roll) | (128 if roll < 0 else 0), abs(pitch) | (128 if pitch < 0 else 0), 0]))
            o.poke(0x6048, ship(place, signs))
            o.call(0xDED1, ix=0x6048)
            after = [value(bytes(o.m.memory[0x6048 + 3 * k:0x604B + 3 * k])) for k in range(3)]
            dots = [blip(v, i)[1] for v in views]
            if None in dots:
                want(dots == [None] * 3, 'turn', roll, pitch, 'a ship goes')
                continue
            x, y, z = after[0] * 3 / 4 / 256, after[1] * 5 / 16 / 256, after[2] * 5 / 16 / 256
            off = max(abs(dots[2][0] + 2 - 123.5 - x), abs(dots[2][1] + 1 - (37 - z - y)))
            most = max(most, off)
            want(off <= 2.01, 'turn', roll, pitch, place, signs, 'is off by', off)
            for k in (0, 1):
                lo, hi = sorted((dots[0][k], dots[2][k]))
                want(lo - 1 <= dots[1][k] <= hi + 1, 'turn', roll, pitch, 'is not between', dots)
    print('scanner: farthest from the next pass %.2f pixels' % most)
    return len(ships)


def check_compass(data):
    o = Original()
    o.poke(0x8B90, b'\xC9')             # not the ring
    o.poke(0x7041, b'\0')
    size = SPRITES * 5
    cases = compass_cases()
    want(len(data) == (len(cases) + 20) * size, 'cases that ran:', len(data) // size)
    for i, (x, y, b) in enumerate(cases):
        o.clear()
        o.poke(0x88DE, [abs(x) | (128 if x < 0 else 0), abs(y) | (128 if y < 0 else 0), b])
        o.call(0x8AC7)
        px = o.pixels()
        s = sprites(data[i * size:])[24]
        at = min(p[0] for p in px), min(p[1] for p in px)
        want(s and s[:2] == at and s[2] == 17 + b, 'compass', x, y, b, s, at)
    for i in range(20):
        view, laser = divmod(i, 5)
        s = sprites(data[(len(cases) + i) * size:])[25:]
        if not laser:
            want(s == [None] * 4, 'sights with no laser', view)
            continue
        p = 17 + 2 * laser
        # The rows count from the top of the panel, 128 below that of the view.
        want(s == [(136, 61 - 128, p, 6, 0), (105, 61 - 128, p, 6, 2),
                   (125, 72 - 128, p + 1, 6, 0), (125, 41 - 128, p + 1, 6, 1)],
             'sights', view, laser, s)
    return len(cases) + 20


def main():
    what, part, map_name, folder = sys.argv[1:]
    if what == 'make':
        return make(part, map_name, folder)
    try:
        with open(os.path.join(folder, 'result'), 'rb') as f:
            data = f.read()
        with open(os.path.join(folder, 'result.times')) as f:
            times = [line.split() for line in f]
    except OSError:
        print(part + ': the run gave no result. Its log is', os.path.join(folder, 'log'))
        return 1
    n = {'dials': check_dials, 'scanner': check_scanner, 'compass': check_compass}[part](data)
    for k, name in ('3', 'panel_draw'), ('5', 'panel_sprites'):
        t = [float(v[2]) for v in times if v[1] == k]
        if part == 'scanner':
            t = t[-16:]
        if t:
            print('%s: %s %.0f us, at most %.0f' % (part, name, sum(t) / len(t), max(t)))
    for line in bad[:12]:
        print(part + ':', line)
    print('%s: %d cases, %d faults' % (part, n, len(bad)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
