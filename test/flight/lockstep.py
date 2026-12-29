#!/usr/bin/env python3
"""The rules in flight against the original's own code, pass by pass.

lockstep.py LIBRARY TAPE [first seed] [flights] [passes in a flight]

LIBRARY is host.c, compiled for this computer. Both programs start from the
same state and get the same keys, random numbers and stardust. After each pass
all of the state must be the same. The first difference ends the test.

run.sh compiles and starts this.
"""
import collections
import ctypes
import multiprocessing
import os
import random
import sys

from original import END, STACK, Original, ANSWER

# Our name, address in the original, bytes. Where the two forms differ, `Pair`
# below has the way to compare.
PLAIN = [
    ('sun', 0x7065, 9), ('planet', 0x706E, 9), ('cmdr', 0xA816, 0x66),
    ('view', 0x7041, 1), ('danger', 0x7062, 1),
    ('my_roll', 0x7042, 1), ('my_pitch', 0x7043, 1), ('my_speed', 0x7044, 1),
    ('rate_roll', 0xFF08, 2), ('rate_pitch', 0xFF0A, 2), ('rate_speed', 0xFF0C, 2),
    ('shield_front', 0x7046, 1), ('shield_rear', 0x7048, 1),
    ('laser_heat', 0x704E, 1), ('cabin_heat', 0x704C, 1), ('altitude', 0x7050, 1),
    ('missile_state', 0xA80F, 1), ('missile_target', 0xA89A, 1), ('ecm_time', 0xDA16, 1),
    ('near_sun', 0x88DC, 1), ('near_planet', 0x7077, 1), ('scooping', 0x7079, 1),
    ('docker_on', 0x707E, 1), ('compass', 0x88DE, 3), ('in_sights', 0xDA12, 1),
    ('cloaked', 0xDA0C, 1), ('pass_count', 0xDA0E, 1), ('keys', 0xFC0E, 5),
    ('options', 0xFC14, 1), ('sounds', 0x707D, 1), ('messages', 0xA87F, 18),
    ('message_time', 0xD445, 1), ('message_col', 0xD447, 1), ('message_text', 0xD448, 1),
    ('message_name', 0xD44B, 1), ('message_number', 0xD449, 2), ('countdown', 0xD573, 1),
    ('jump_kind', 0xA80A, 1), ('fuel_price', 0x9237, 1), ('cloak', 0xA80C, 1),
    ('nova_on', 0xA87C, 1), ('nova_radius', 0x74BD, 1), ('thinkers', 0xDA1B, 1),
    ('angry', 0xDA14, 1), ('blocked', 0xDA0F, 1), ('bombing', 0xDA10, 1),
    ('at_dock', 0xDA15, 1), ('strain', 0xA639, 1), ('fired', 0xEA50, 1),
    ('beat', 0xD446, 1), ('warned', 0xD444, 1), ('other_ways', 0xF2C9, 1),
    ('pod_time', 0xA77A, 1), ('tunnel_due', 0xA80B, 1), ('cloak_beat', 0x77D4, 1),
    ('tag', 0xDA1C, 1), ('warped', 0x9965, 1),
]
FLAG = {'cloaked', 'at_dock', 'angry', 'blocked', 'bombing', 'near_sun', 'near_planet', 'scooping'}
SLOT, SLOTS = 0x27, 8
SHIPS = 0x6048
BANKS = 0x7054
STICK_PORT = 0xFF1F

ASK_DOCK, ASK_JUMP, ASK_DEATH, ASK_WARP = 1, 2, 4, 8
ASK_FIND, ASK_OVER = 0x20, 0x80
TOP = 0x7287
FLIGHT, DOCKED, DYING, OVER = range(4)


class Entry(ctypes.Structure):
    _fields_ = [('name', ctypes.c_char_p), ('at', ctypes.c_void_p), ('size', ctypes.c_int)]


class Ours:
    def __init__(self, path):
        self.lib = lib = ctypes.CDLL(path)
        self.at = {}
        t = ctypes.addressof(ctypes.c_char.in_dll(lib, 'table'))
        while True:
            e = Entry.from_address(t)
            if not e.name:
                break
            self.at[e.name.decode()] = (ctypes.c_uint8 * e.size).from_address(e.at)
            t += ctypes.sizeof(Entry)
        for f in ('pass', 'jump', 'arrive', 'dock', 'launch', 'new_game',
                  'title_ship', 'title_turn'):
            setattr(self, f, getattr(lib, 'flight_' + f))
        self.frame = lib.controls_frame

    def get(self, name):
        return bytes(self.at[name])

    def put(self, name, data):
        a = self.at[name]
        a[:len(data)] = list(data)

    def num(self, name):
        return int.from_bytes(self.get(name), 'little')

    def set(self, name, v):
        self.put(name, v.to_bytes(len(self.at[name]), 'little'))


class Difference(Exception):
    pass


class Flight:
    def __init__(self, library, tape, seed):
        self.o = o = Original(tape)
        self.c = c = Ours(library)
        self.seed = seed
        self.busy = (0.1, 0.04, 0.02, 0.006)[seed & 3]   # how often things happen
        self.r = random.Random(seed)
        o.random = random.Random(seed ^ 0x5A5A)
        self.count = collections.Counter()
        self.log = collections.deque(maxlen=12)
        self.dust = []
        self.found = None
        o.hook(0xD44C, self.dust_first)
        o.hook(0xA559, self.dust_second)
        o.hook(0x77E4, self.key_wait)
        o.hook(0x7C09, self.keys_clear)
        o.hook(0xD5A9, self.find_done)
        o.hook(0xD6B3, self.find_done)
        c.put('original', o.clean)
        c.lib.controls_setup()
        c.set('randoms_used', 0)
        c.set('randoms_given', 0)
        c.new_game()
        o.m.sp = STACK
        o.run(0x7227, (TOP,))
        self.state = DOCKED
        self.find_done()
        self.found_give()
        self.market_give()
        c.set('dust_turn', o.mem[0x9A09])
        c.put('here_name', bytes(o.mem[0xAC37:0xAC40]))
        self.compare('new game', skip=(
            'view', 'compass', 'planet', 'my_speed', 'message_name', 'bank',
            'shield_front', 'shield_rear',
            # What the last game leaves, in the original too
            'near_planet', 'near_sun', 'pass_count', 'message_col', 'blocked', 'strain',
            'beat', 'tag', 'warned', 'thinkers', 'fired', 'other_ways', 'in_sights',
            'missile_target', 'fuel_price', 'message_number', 'altitude', 'cabin_heat'))
        self.sync()
        c.set('randoms_used', 0)
        c.set('randoms_given', 0)

    # --- what both get ----------------------------------------------------
    def dust_first(self):
        self.dust[:1] = [self.o.mem[0x7063]]

    def dust_second(self):
        self.dust[1:] = [self.o.mem[0x7063]]

    def key_wait(self):
        self.o.mem[0xFC0E] |= self.cloak_key
        self.o.m.pc = 0x77E5
        self.cloak_asked = True

    def keys_clear(self):
        self.cloak_key = 0

    def find_done(self):
        m = self.o.mem
        self.found = dict(
            seed=bytes(m[0xAC0F:0xAC15]), x=m[0xA87D], y=m[0xA87E],
            economy=m[0xAC4B], government=m[0xAC4C], tech=m[0xAC4D],
            distance=bytes(m[0xAC49:0xAC4B]), name=bytes(m[0xAC40:0xAC49]))

    def found_give(self):
        f = self.found
        b = bytearray(self.c.get('chosen'))
        b[0:6] = f['seed']
        b[6:11] = bytes([f['x'], f['y'], f['economy'], f['government'], f['tech']])
        b[14:16] = f['distance']
        b[16:25] = f['name']
        self.c.put('chosen', b)

    def market_give(self):
        b = bytearray(self.c.get('cmdr'))
        b[0x4A:0x5B] = self.o.mem[0xA860:0xA871]
        self.c.put('cmdr', b)

    def randoms_give(self):
        g = self.o.given
        assert len(g) <= 4096
        self.c.put('randoms', bytes(g))
        self.c.set('randoms_given', len(g))
        self.c.set('randoms_used', 0)
        d = self.dust + [self.o.mem[0x7063]] * 2
        self.c.put('dusts', bytes(d[:2]))
        self.c.set('dust_at', 0)

    # --- the whole state ----------------------------------------------------
    def sync(self):
        """Ours becomes what the original is."""
        o, c = self.o, self.c
        m = o.mem
        for name, a, n in PLAIN:
            if name in c.at:
                c.put(name, bytes(m[a:a + n]))
        b = bytearray(m[SHIPS:SHIPS + SLOT * SLOTS])
        c.put('ships', b)
        c.lib.heads_find()
        c.at['chosen'][6:8] = [m[0xA87D], m[0xA87E]]
        for i in range(4):
            c.at['bank'][i] = m[BANKS + 2 * i]
        c.set('witch', int(m[0x7061] != 0))
        c.set('near_station', int(m[0x7078] == 0))
        c.set('dock_blocked', int(m[0x7C39] != 0))
        c.set('dead', int(m[0x707A] != 0))
        c.set('last_top', m[(o.m.iy + 6) & 0xFFFF])

    def compare(self, what, skip=()):
        o, c = self.o, self.c
        m = o.mem
        bad = []

        def check(name, ours, theirs):
            if len(ours) > 18 and ours != theirs:
                bad.append(name + ''.join(' %02x: %02x/%02x' % (i, a, b) for i, (a, b)
                                          in enumerate(zip(ours, theirs)) if a != b))
            elif ours != theirs:
                bad.append('%s: ours %s, the original %s' % (name, ours.hex(' '), theirs.hex(' ')))

        for name, a, n in PLAIN:
            if name in skip or name not in c.at:
                continue
            ours, theirs = c.get(name), bytes(m[a:a + n])
            if name in ('sounds',):
                ours, theirs = bytes([ours[0] & 0x7F]), bytes([theirs[0] & 0x7F])
            if name == 'messages':      # 0xA88E belongs to the printer
                ours, theirs = (b[:15] + b[16:] for b in (ours, theirs))
            check(name, ours, theirs)
        if 'bank' not in skip:
            check('bank', c.get('bank'), bytes(m[BANKS + 2 * i] for i in range(4)))
        check('witch', bytes([bool(c.num('witch'))]), bytes([m[0x7061] != 0]))
        check('near_station', bytes([bool(c.num('near_station'))]), bytes([m[0x7078] == 0]))
        check('dock_blocked', bytes([bool(c.num('dock_blocked'))]), bytes([m[0x7C39] != 0]))
        s = c.get('ships')
        for i in range(SLOTS):
            ours = bytearray(s[i * SLOT:(i + 1) * SLOT])
            theirs = bytearray(m[SHIPS + i * SLOT:SHIPS + (i + 1) * SLOT])
            if i and not ours[0x22] and not theirs[0x22]:
                continue
            for b in (ours, theirs):
                b[0x1F] = 0
                b[0x20] &= ~8           # it fires: the original clears it at once
                if b[0x20] & 0x30:
                    b[0x1C:0x1F] = bytes(3)     # the place of the explosion
            if ours != theirs:
                for k in range(SLOT):
                    if ours[k] != theirs[k]:
                        bad.append('slot %d byte 0x%02x: ours %02x, the original %02x'
                                   % (i, k, ours[k], theirs[k]))
        used, given = c.num('randoms_used'), c.num('randoms_given')
        if used != given:
            bad.append('random numbers: ours took %d, the original %d' % (used, given))
            bad.append('wanted at ' + ' '.join('%04x' % a for a in o.callers[-given:] if given))
        if bad:
            raise Difference('%s\n  ' % what + '\n  '.join(bad[:24]))

    # --- controls -------------------------------------------------------------
    def frame(self):
        """One interrupt for both, with some keys down."""
        r, o, c = self.r, self.o, self.c
        if r.random() < 0.1:
            self.rows = [0xFF] * 8
            for _ in range(r.choice((0, 0, 1, 1, 2, 3))):
                self.rows[r.randrange(8)] &= ~(1 << r.randrange(5))
            self.stick = r.randrange(32) if r.random() < 0.5 else 0
        ports = c.at['ports']
        for i, v in enumerate(self.rows):
            a = ((0xFE << i | 0xFF >> 8 - i) & 0xFF) << 8 | 0xFE
            ports[a] = o.ports[a] = v
        ports[STICK_PORT] = o.ports[STICK_PORT] = self.stick
        o.call(0xFB79)
        o.call(0xFE01)
        c.frame()

    rows, stick = [0xFF] * 8, 0

    # --- things that happen ----------------------------------------------------
    def event(self):
        """Changes the original's state: a new situation. sync() follows."""
        r, m, o = self.r, self.o.mem, self.o
        k = r.randrange(28)
        if self.seed % 4 == 1:          # travel, and the missions
            k = r.choice((7, 7, 16, 11, 11, 11, 12, 10, 23, 6, 8, 14))
        slot = SHIPS + SLOT * r.randrange(1, 7)
        self.count['event %d' % k] += 1
        self.log.append('%d: event %d' % (self.count['pass'], k))
        if k < 4:                       # a ship, near
            o.call(0xF2FB, a=r.randrange(1, 19), ix=slot)
            for i in (1, 4, 7):
                m[slot + i] = r.choice((0, 0, 1, 2, 5, 0x20))
            for i in (2, 5, 8):
                m[slot + i] = r.choice((0, 0x80))
            if r.random() < 0.5:
                m[slot + 0x21] |= 4
            if r.random() < 0.3:
                m[slot + 0x25] |= 1
            if r.random() < 0.3:
                for i in range(9, 0x1B, 2):
                    m[slot + i + 1] = r.randrange(256)
        elif k == 4:                    # a ship in the sights
            o.call(0xF2FB, a=r.randrange(1, 19), ix=slot)
            for i in (0, 1, 3, 4):
                m[slot + i] = 0
            m[slot + 7] = r.randrange(1, 0x30)
            if m[0x7041] < 4:
                v = m[0x7041]
                if v & 2:
                    m[slot + 1], m[slot + 7] = m[slot + 7], 0
                    m[slot + 2] = 0 if v == 3 else 0x80
                else:
                    m[slot + 8] = 0 if v == 0 else 0x80
        elif k == 5:                    # something to scoop
            o.call(0xF2FB, a=r.choice((2, 3, 4, 5, 7)), ix=slot)
            m[slot + 0x26] = 0x0A
            m[slot + 0x20] &= ~0x40
            for i in range(9):
                m[slot + i] = 0
            m[slot], m[slot + 3], m[slot + 6] = (r.randrange(0xC0) for _ in range(3))
            m[slot + 5] = r.choice((0, 0x80, 0x80))
        elif k == 6:                    # equipment
            for i in range(0xA83F, 0xA843):
                m[i] = r.randrange(5)
            m[0xA845] = r.randrange(5)
            for i in range(0xA846, 0xA850):
                m[i] = r.randrange(2)
        elif k == 7:                    # the station, close, at any angle
            for i in range(9):
                m[SHIPS + i] = 0
            for i in (0, 3, 6):
                m[SHIPS + i] = r.randrange(256)
                m[SHIPS + i + 1] = r.choice((0, 0, 1))
                m[SHIPS + i + 2] = r.choice((0, 0, 0x80))
            a = r.choice((0, 0, 0x10, 0x20, 0x40, 0x70))
            m[SHIPS + 0x0A] = r.randrange(a + 1) | r.choice((0, 0x80))
            m[SHIPS + 0x0C] = r.randrange(a + 1) | r.choice((0, 0x80))
            m[SHIPS + 0x0E] = r.choice((0xFF, 0xFF, 0xF0, 0x7F))
            m[SHIPS + 0x22] = 0xF0
            m[0x7078] = 0
            if r.random() < 0.8:
                m[SHIPS + 0x21] &= ~4
        elif k == 8:                    # the hold, the law, our kills
            for i in range(0xA82D, 0xA83E):
                m[i] = r.choice((0, 0, 1, 9))
            m[0xA83E] = r.choice((0, 1, 20))
            m[0xA821] = r.choice((0, 10, 45, 0xFD))
            m[0xA824] = r.randrange(3)
            m[0xA823] = r.choice((0, 0xFF))
        elif k == 9:                    # weak
            m[r.choice((0x7046, 0x7048, 0x7054, 0x7056, 0x7058, 0x705A))] = r.randrange(0xA1)
        elif k == 10:                   # fuel, and a system to go to
            m[0xA844] = r.randrange(71)
            m[0xA87D] = (m[0xA85B] + r.randrange(-20, 21)) & 255
            m[0xA87E] = (m[0xA859] + r.randrange(-20, 21)) & 255
        elif k == 11:                   # a jump
            m[0xFC10] |= r.choice((0x10, 0x10, 0x10, 0x20, 0x30))
            m[0xA844] = max(m[0xA844], r.randrange(71))
        elif k == 12:                   # in-system jump
            m[0xFC10] |= 0x40
        elif k == 13:                   # near the sun or the planet
            a = r.choice((0x7065, 0x706E))
            for i in range(9):
                m[a + i] = 0
            for i in (1, 4, 7):
                m[a + i] = r.randrange(256)
            for i in (2, 5, 8):
                m[a + i] = r.choice((0, 0x80, 0, 0x80, 1))
        elif k in (14, 26, 27):                   # another view, or a screen
            m[0x7041] = r.choice((0, 0, 0, 1, 2, 3, 4, 9))
        elif k == 15:                   # hurt
            m[SHIPS + SLOT * 7 + 0x22] = 0
        elif k == 16:                   # missions
            m[0xA871] = r.choice((0, 0, 1, 2, 3, 4, 5, 0x0C))
            m[0xA872] = r.choice((0, 1, 2, 3, 7, 0x42, 0x80, 0x87, 0xC3))
            m[0xA827] = r.randrange(3)
            m[0xA825] = r.choice((0, 30, 31, 32, 126, 127, 128, 252, 253, 254, 255))
        elif k == 17:                   # the ship of the mission
            o.call(0xF2FB, a=13, ix=slot)
            m[slot + 0x26] |= 0x40
            m[slot + 0x20] |= 4
            m[0xDA0C] = r.choice((1, 2, 3))
            m[slot + 0x22] = r.randrange(1, 0xC8)
        elif k == 18:                   # new ships soon
            m[0xDA0E] = 1
        elif k == 19:                   # E.C.M. or missile of ours
            m[0xA847] = 1
            m[0xFC11] |= 0x10
        elif k == 20:                   # a missile, locked and off
            m[0xA845] = 4
            m[0xA80F] = 2
            m[0xA89A] = r.randrange(1, 9)
            m[0xFC11] = 4
        elif k == 21:                   # a missile at us
            o.call(0xF2FB, a=1, ix=slot)
            m[slot + 0x26] = 1
            m[slot + 0x25] = r.choice((0, 0, r.randrange(1, 9)))
            for i in (1, 4, 7):
                m[slot + i] = r.choice((0, 0, 0, 1, 3))
        elif k == 22:                   # keys
            m[0xFC11] |= r.choice((1, 2, 4, 8, 0x20, 0x40, 0x80))
        elif k == 23:                   # options
            m[0xFC14] = r.choice((0x8C, 0x8D, 0xCC, r.randrange(256)))
        elif k == 24:                   # our cloaking device
            m[0xA872] |= 0x40
            m[0xFC0E] |= 0x80
        elif k == 25:                   # a half dead ship
            if m[slot + 0x22]:
                m[slot + 0x22] = r.randrange(1, 60)
        # A free slot can not be in use for the count of missiles.
        self.sync()

    # --- a pass -------------------------------------------------------------------
    def step(self):
        r, o, c = self.r, self.o, self.c
        m = o.mem
        if self.state == DOCKED:
            o.given.clear()
            o.callers.clear()
            if r.random() < 0.3:        # the nova begins only here
                m[0xA843] = r.choice((0, 1))
            self.sync()
            m[0xDA10] = 0
            o.call(0x7AF8)
            self.randoms_give()
            c.launch()
            # A nova that kills us in the tunnel has no size any more.
            self.compare('launch', skip=('compass', 'message_number', 'tag')
                         + (('nova_radius',) if m[0x707A] else ()))
            self.state = FLIGHT
            self.sync()
            self.count['launch'] += 1
            return

        if self.state == FLIGHT:
            if r.random() < self.busy:
                self.event()
            for _ in range(r.randrange(1, 10)):
                self.frame()
            self.cloak_key = m[0xFC0E] & 0x80
            m[0xFC10] &= 0x7F           # no pause
            if r.random() < 0.97:       # few of the keys that end a flight
                m[0xFC11] &= ~0x60
            c.put('keys', bytes(m[0xFC0E:0xFC13]))
            c.set('dust_turn', m[0x9A09])
        before = bytes(m[SHIPS:SHIPS + SLOT * 8])
        shapes = [m[SHIPS + SLOT * i + 0x23] for i in range(8)]
        o.given.clear()
        o.callers.clear()
        self.dust = [m[0x7063]]
        self.found = None
        self.cloak_asked = False
        m[0x707D] = 0
        c.set('sounds', 0)
        c.set('asks', 0)

        if self.state == DYING:
            o.m.sp -= 2                 # the PUSH BC at 0x7356
            m[o.m.sp], m[o.m.sp + 1] = o.m.c, o.m.b
            at = o.run(0x7357, (0x7356, 0x737D))
            self.randoms_give()
            c.__getattribute__('pass')()
            if at == 0x7356 and any(m[SHIPS + SLOT * i + 0x20] & 0x30 == 0x30
                                    for i in range(SLOTS)):
                # The original leaves a ship that bursts in this scene as it is.
                # Ours goes away.
                self.count['burst in the death'] += 1
                self.state = OVER
                return
            self.compare('death')
            if at == 0x737D:
                if not c.num('asks') & ASK_OVER:
                    raise Difference('the scene of the death goes on')
                self.state = OVER
            return

        o.m.sp = STACK
        o.m.a = m[0x707C]
        at = o.run(0x728A, (TOP, 0x72F1, 0x70FB, 0x7102, 0x7356))
        if at == 0x72F1:
            at = o.run(0x732B, (TOP, 0x7356))
        if self.found:
            self.found_give()
        if at == 0x7102 and m[0x7061]:      # the pod is home, in witchspace
            at = o.run(at, (TOP, 0x7356))
        docks = at in (0x70FB, 0x7102)
        if m[0xA80B] or docks or at == 0x7356:
            self.log.append('%d: %04x' % (self.count['pass'], at))
        self.randoms_give()
        jumps = m[0xA825], m[0xA827]
        getattr(c, 'pass')()
        asks = c.num('asks')
        if docks:
            if not asks & ASK_DOCK:
                raise Difference('the original docks, and ours does not')
            self.dock(at)
            return
        if asks & ASK_DOCK:
            raise Difference('ours docks, and the original does not')
        if asks & ASK_JUMP:
            c.jump()
            if c.num('asks') & ASK_FIND:
                self.count['galaxy'] += 1
            if self.found:
                self.found_give()
            c.arrive()
            if not c.num('witch'):
                self.market_give()
            self.count['witchspace' if c.num('witch') else 'jump'] += 1
        if at == 0x7356:
            self.count['death'] += 1
            self.state = DYING
            if not c.num('asks') & ASK_DEATH:
                raise Difference('the original ends, and ours does not')
        if self.cloak_asked:        # the hook put it back
            m[0xFC0E] &= 0x7F
        self.compare('pass')
        if asks & ASK_WARP:
            self.count['in-system jump'] += 1
        self.notes(before)

    def notes(self, before):
        """Counts what was seen, to know that the flights are worth something."""
        m, n = self.o.mem, self.count
        n['pass'] += 1
        n['view %d' % m[0x7041]] += 1
        for i in range(8):
            a = SHIPS + SLOT * i
            b = before[SLOT * i:SLOT * (i + 1)]
            now = bytes(m[a:a + SLOT])
            if now[0x22] and not b[0x22] and i:
                n['ship comes'] += 1
            if b[0x22] and not now[0x22]:
                n['ship goes'] += 1
            if now[0x20] & 0x20 and not b[0x20] & 0x20:
                n['ship bursts'] += 1
            if self.c.get('ships')[SLOT * i + 0x20] & 8:
                n['ship fires'] += 1
        for bit, what in enumerate(('bomb', 'our missile', 'burst', 'hit', 'laser', 'E.C.M.', 'hurt')):
            if m[0x707D] >> bit & 1:
                n['sound: ' + what] += 1
        for i in range(9):
            if m[0xA87F + 2 * i] & 0x80:
                n['message %d' % i] += 1

    def dock(self, at):
        o, c, m = self.o, self.c, self.o.mem
        answer = self.r.randrange(2)
        m[ANSWER] = 0x59 if answer else 0x4E
        o.given.clear()
        o.callers.clear()
        self.dust = [m[0x7063]] * 2
        # A countdown that runs while we dock ends here. The original could
        # jump out of the station.
        m[0xD573] = 0
        offered = []
        o.hook(0xD219, lambda: offered.append(1))
        end = o.run(at, (0x8F02, 0xD1EC))
        del o.hooks[0xD219]
        o.m.clear_breakpoint(0xD219)
        text = o.m.a
        mission = c.at['cmdr'][0x5B]
        self.randoms_give()
        c.dock()
        if (mission in (1, 2)) != bool(offered):
            raise Difference('mission %d, and the original offers %r' % (mission, offered))
        if end == 0x8F02 or text != 0xD4:
            if c.num('dock_refused') != (end == 0xD1EC):
                raise Difference('docking: refused %d' % c.num('dock_refused'))
        elif mission != 4:
            raise Difference('mission %d, and the original ends' % mission)
        if mission in (1, 2, 5):        # the answer is work of the screens
            for i in (0x0E, 0x5B, 0x5C):
                c.at['cmdr'][i] = m[0xA816 + i]
        self.count['dock, mission %d%s' % (mission, ' refused' if end == 0xD1EC else '')] += 1
        self.compare('dock', skip=('compass', 'tag', 'view', 'keys', 'at_dock', 'dock_blocked')
                     if end == 0xD1EC else ('compass', 'tag', 'view'))
        self.state = DOCKED if end == 0x8F02 else OVER

    cloak_key, cloak_asked = 0, False


def title(library, tape):
    """The ship of the title and its turn."""
    f = Flight(library, tape, 1)
    o, c = f.o, f.c
    for n in range(8):
        o.given.clear()
        o.callers.clear()
        o.call(0xF2CA, a=n << 4 | 9)
        f.randoms_give()
        c.set('title_type', n + 3)
        c.title_ship()
        for turn in range(40):
            f.compare('title %d turn %d' % (n, turn), skip=('view',))
            o.mem[0x7041] = 0
            o.call(0xDFDD)
            c.title_turn()


def numbers(library, tape, what):
    """One routine of the original against ours, for many random states."""
    f = Flight(library, tape, 1)
    r, o, c, m = f.r, f.o, f.c, f.o.mem
    at = ctypes.addressof(c.at['ships']) + SLOT
    ship = SHIPS + SLOT
    ptr = lambda a: ctypes.c_void_p(a)
    rate = lambda n: r.randrange(n) | r.choice((0, 0x80))
    word = lambda: r.randrange(0x10000) >> r.randrange(16)

    def place(slot):
        for i in range(9):
            m[ship + i] = r.randrange(256)
        for i in (1, 4, 7):
            m[ship + i] >>= r.randrange(8)
        for i in (2, 5, 8):
            m[ship + i] = r.choice((0, 0x80))
        for i in range(0x0A, 0x1B, 2):
            m[ship + i] = r.randrange(256)
        for i in range(0x09, 0x1B, 2):
            m[ship + i] = r.choice((0, 0xFF))

    for n in range(6000 if what != 'docking' else 12000):
        o.given.clear()
        o.callers.clear()
        o.call(0xF2FB, a=r.randrange(19) if what != 'docking' else 0, ix=ship)
        place(1)
        head = m[ship + 0x23] | m[ship + 0x24] << 8
        m[0x7042], m[0x7043], m[0x7044] = rate(16), rate(16), r.randrange(32)
        m[0x7041] = r.randrange(4)
        m[0xDA18] = m[0xDA19] = m[0x707A] = m[0xDA15] = m[0xDA12] = 0
        m[0xDA0C] = r.choice((0, 0, 1, 2, 3))
        m[0xDA1C] = 7
        if what == 'docking':
            for i in (0, 1, 3, 4, 7):
                m[ship + i] = 0
            m[ship + 0x26] = 4
            m[ship + 0x21] = r.choice((0, 0, 0, 0, 4))
            m[ship + 8] = r.choice((0, 0, 0, 0x80))
            m[ship + 0x0E] = r.choice((0xFF, 0xFF, 0xFF, 0x7F))
            m[ship + 0x0A] = (n % 108) | r.choice((0, 0x80))
            m[ship + 0x0C] = (n // 108) | r.choice((0, 0x80))
        elif what == 'moving':
            m[ship + 0x1B] = r.randrange(0x40)
            m[ship + 0x1C] = r.choice((0, 1, 2, 0xFF, 0xFE))
            m[ship + 0x1D], m[ship + 0x1E] = r.randrange(256), r.randrange(256)
            m[ship + 0x26] = r.choice((0, 0, 1, 4))
        elif what == 'sights':
            m[ship + 0x20] = r.choice((0x40, 0x48, 0x50, 0x20, 0))
            m[ship + 0x26] = r.choice((0, 0x20, 0x60))
            m[ship + 0x21] |= r.choice((0, 4))
        elif what == 'steering':
            m[ship + 0x26] = r.choice((0, 0, 1, 0x20))
            m[ship + 0x21] |= r.choice((0, 4))
            m[ship + 0x25] = r.randrange(256)
            m[0xA824] = r.randrange(2)
        elif what == 'distances':
            for a in (0x7065, 0x706E, SHIPS):
                for i in range(9):
                    m[a + i] = r.randrange(256)
                for i in (2, 5, 8):
                    m[a + i] = r.choice((0, 0, 0, 1, 2, r.randrange(256))) | r.choice((0, 0x80))
                if r.random() < 0.3:
                    for i in (1, 4, 7):
                        m[a + i] >>= r.randrange(8)
            m[0x7078] = r.choice((0, 0xFF))
            m[0x7062] = r.choice((2, 4, 6, 0x63))
        f.sync()
        c.set('tag', 7)
        c.set('hurt_front', 0)
        c.set('hurt_rear', 0)
        o.given.clear()
        o.callers.clear()
        h = ctypes.c_void_p.from_address(ctypes.addressof(
            ctypes.c_void_p.in_dll(c.lib, 'head_of')) + 8).value
        c.set('randoms_used', 0)
        if what == 'docking':
            o.call(0xEA51, ix=ship, iy=head)
            c.lib.collide(ptr(at), ptr(h))
        elif what == 'moving':
            for _ in range(3):
                o.call(0xDCE0, ix=ship, iy=head)
                o.call(0xE791, ix=ship, iy=head)
                for v in range(3):
                    o.call(0xDCA3, ix=ship + 9 + 6 * v)
                c.lib.ship_move(ptr(at))
                c.lib.ship_true(ptr(at))
                o.call(0x778F)
                c.lib.bodies_move()
        elif what == 'sights':
            o.tagged(0xE008, 7, ix=ship, iy=head)
            f.randoms_give()
            c.lib.sights(ptr(at), ptr(h))
            for v in (m, c.at['ships']):    # the caller ends this
                k = (ship if v is m else SLOT) + 0x20
                if v[k] & 0x10:
                    v[k] = v[k] & ~0x10 | 0x20
        elif what == 'steering':
            away = r.randrange(2)
            o.call(0xF8EF if away else 0xF90B, ix=ship, iy=head)
            f.randoms_give()
            getattr(c.lib, 'leave' if away else 'come')(ptr(at), ptr(h))
            if c.at['hurt_front'][0] != m[0xDA18] or c.at['hurt_rear'][0] != m[0xDA19]:
                raise Difference('steering: hurt')
        else:
            o.call(0x88E1)
            c.lib.distances()
        if what not in ('sights', 'steering'):
            f.randoms_give()
        f.compare('%s %d' % (what, n))
        if bool(c.num('dead')) != bool(m[0x707A]):
            raise Difference('%s %d: dead' % (what, n))
        f.count[what + (', dead' if m[0x707A] else '')] += 1
        m[SHIPS + 0x20] = 0
    return f.count


NUMBERS = ('docking', 'moving', 'sights', 'steering', 'distances')


def fly(job):
    """One flight, in a process of its own. Gives its counts and a difference."""
    library, tape, seed, passes = job
    n, f = 0, None
    try:
        if seed == 'title':
            title(library, tape)
            return collections.Counter(), None
        if seed in NUMBERS:
            return numbers(library, tape, seed), None
        f = Flight(library, tape, seed)
        for n in range(passes):
            f.step()
            if f.state == OVER:
                break
    except (Difference, RuntimeError) as d:
        return f.count if f else collections.Counter(), 'seed %s, pass %d: %s\n  before it: %s' % (
            seed, n, d, ', '.join(f.log) if f else '')
    return f.count, None


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    library, tape = sys.argv[1:3]
    first, flights, passes = (int(a) for a in (sys.argv[3:] + ['1', '40', '1500'][len(sys.argv) - 3:]))
    jobs = [(library, tape, s, passes) for s in ['title', *NUMBERS] + list(range(first, first + flights))]
    total, bad = collections.Counter(), []
    with multiprocessing.Pool(int(os.environ.get('JOBS', '2'))) as pool:
        for count, difference in pool.imap(fly, jobs):
            total.update(count)
            if difference:
                bad.append(difference)
    for k in sorted(total):
        print('%-28s %d' % (k, total[k]))
    for d in bad[:5]:
        print(d)
    if bad:
        sys.exit('%d of %d flights differ' % (len(bad), flights))
    print('the same in all passes')


if __name__ == '__main__':
    main()
