"""Runs the test program of the view with states of the game, and gives back the
pictures. The tests import it.

It needs these variables:
  PINESY_HARNESS   the folder of the harness that runs a NEX in the emulator
  VIEW_NEX         the NEX of the view's test program, with its map in tmp/ beside it
  VIEW_WORK        a folder for scripts and results
"""
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import ships as original          # noqa: E402


def env(name):
    if not os.environ.get(name):
        sys.exit('set ' + name)
    return os.environ[name]


NEX = env('VIEW_NEX')
WORK = env('VIEW_WORK')
MAP = {}
for line in open(os.path.join(os.path.dirname(NEX), 'tmp', 'Elite.map')):
    m = re.match(r'(\w+)\s*= \$([0-9A-F]+)', line)
    if m:
        MAP[m[1]] = int(m[2], 16) & 0xFFFF
MEMORY = original.Memory()
SHAPE = {n: MEMORY.word(original.TABLE + 4 * (n - 1) + 1) for n in range(1, 20)}


def coord(v):
    a = abs(int(v))
    return bytes([a & 255, a >> 8 & 255, (a >> 16 & 127) | (128 if v < 0 else 0)])


def axis(v):
    a = min(127, abs(round(v * 127)))
    return bytes([0xFF if a == 127 else 0, a | (128 if v < 0 else 0)])


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def ship(kind=0, pos=(0, 0, 1000), nose=(0, 0, -1), roof=(0, 1, 0), speed=0, accel=0,
         roll=0, pitch=0, flags=0, role=0, energy=100, mind=0, what=0):
    """The 0x27 bytes of a slot. Kind 0 is a free slot."""
    if not kind:
        return bytes(0x27)
    side = cross(roof, nose)
    b = b''.join(map(coord, pos)) + b''.join(axis(v) for w in (nose, roof, side) for v in w)
    b += bytes([speed, accel & 255, roll, pitch, 0, flags, role, energy])
    return b + SHAPE[kind].to_bytes(2, 'little') + bytes([mind, what])


class Script:
    """Writes to the state, drawings, and what to save, in order."""

    def __init__(self):
        self.lines, self.saves, self.draws = [], [], 0

    def poke(self, name, data, offset=0):
        if isinstance(data, int):
            data = bytes([data & 255])
        self.lines.append('P %04X %s' % (MAP['_' + name] + offset, bytes(data).hex()))

    def ships(self, *ships):
        """All eight slots. The ones that are not given are free."""
        self.poke('ships', b''.join(list(ships) + [bytes(0x27)] * (8 - len(ships))))

    def rates(self, roll=0, pitch=0, speed=0):
        for n, v in (('rate_roll', roll), ('rate_pitch', pitch), ('rate_speed', speed)):
            self.poke(n, bytes([0, abs(v) | (128 if v < 0 else 0)]))

    def worlds(self, sun, planet):
        self.poke('sun', b''.join(map(coord, sun)))
        self.poke('planet', b''.join(map(coord, planet)))

    def draw(self, what=1):
        self.lines.append('G %d' % what)
        self.draws += 1

    def reset(self):
        self.draw(2)

    def save(self):
        self.lines.append('S')
        self.saves.append(0x8000)

    def dump(self, name, length, page=32):
        """Bytes of a variable of the bank, or of the page of code `page`."""
        a = MAP.get('_' + name, MAP.get(name)) - 0xC000
        self.lines.append('D %d %d %d' % (page + (a >> 13), a & 0x1FFF, length))
        self.saves.append(length)

    def put(self, name, data):
        """Writes to a variable of the bank."""
        a = MAP.get('_' + name, MAP.get(name)) - 0xC000
        self.lines.append('W %d %d %s' % (32 + (a >> 13), a & 0x1FFF, bytes(data).hex()))

    def rows_below(self):
        """Rows 128 to 191 of both buffers, which are not the view's."""
        for bank in (9, 24):
            for page in (4, 5):
                self.lines.append('D %d 0 8192' % (2 * bank + page))
                self.saves.append(8192)

    def black(self):
        """Makes the view in the hidden buffer black behind the program's back. The
        view must then draw sun and planet again, moved or not."""
        self.lines.append('Z')
        self.put('world_hurt', [3, 3])

    def run(self, name, seconds=60, probes=()):
        """(what was saved, times in seconds). With names of functions in
        `probes`, self.entered gets (function, seconds since the drawing began)."""
        os.makedirs(WORK, exist_ok=True)
        base = os.path.join(WORK, name)
        with open(base + '.script', 'w') as f:
            f.write('\n'.join(self.lines) + '\n')
        with open(base + '.scn', 'w') as f:
            f.write('put %s /b/Elite.nex\nput %s /b/ELITE128.TAP\nautostart .cd "/b"\n'
                    'autostart .nexload Elite.nex\nno-network\nmame -nothrottle\ntimeout 800\nseconds %d\n'
                    % (NEX, os.path.abspath(original.TAPE), seconds))
        for old in (base + '.out', base + '.out.time'):
            if os.path.exists(old):
                os.remove(old)
        e = dict(os.environ, PINESY_HARNESS_PROBE=os.path.abspath(os.path.join(HERE, '..', 'next', 'view.lua')),
                 VIEW_SCRIPT=base + '.script', VIEW_OUT=base + '.out')
        for v in ('ask', 'done', 'mark'):
            e['VIEW_' + v.upper()] = '%X' % MAP['_' + v]
        e['VIEW_PROBES'] = ','.join('%X' % MAP[p] for p in probes)
        e['VIEW_HIDDEN'] = '%X' % MAP['_hidden_bank']
        r = subprocess.run(['timeout', '-k', '5', '900', './run.py', base + '.scn'], cwd=env('PINESY_HARNESS'),
                           env=e, capture_output=True, text=True)
        try:
            lines = open(base + '.out.time').read().split('\n')
            names = {'%X' % MAP[p]: p for p in probes}
            self.entered = [(names[l.split()[0][1:]], float(l.split()[1])) for l in lines if l[:1] == '@']
            times = [l for l in lines if l and l[0] != '@']
        except OSError:
            times = []
        if not times or times[-1] != 'end':
            sys.exit('%s: the run did not end (%d of %d drawings)\n%s' % (name, len(times), self.draws, (r.stdout + r.stderr)[-1500:]))
        data, out, at = open(base + '.out', 'rb').read(), [], 0
        for n in self.saves:
            out.append(data[at:at + n])
            at += n
        for old in ('.script', '.scn', '.out', '.out.time'):
            os.remove(base + old)
        return out, [float(t) for t in times[:-1]]


def picture(pixels, scale=1):
    """A Pillow image of 256 x 128 pixels in the colours of the game."""
    from PIL import Image
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'art'))
    import palette
    im = Image.frombytes('P', (256, 128), pixels)
    im.putpalette(palette.for_png())
    im = im.convert('RGB')
    return im.resize((256 * scale, 128 * scale), Image.NEAREST) if scale > 1 else im
