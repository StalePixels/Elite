"""Compares the screens with the original: compare.py SCREENS.so [GROUP]...
run.sh builds the library and calls this."""
import ctypes as C
import random
import sys

from original import Done, Original

COMMANDER, SIZE = 0xA816, 0x66
VIEW, DANGER, WITCH = 0x7041, 0x7062, 0x7061
CURSOR_X, CURSOR_Y = 0xA87D, 0xA87E
HERE_NAME, CHOSEN_NAME = 0xAC37, 0xAC40
PRICES, FUEL_PRICE, TYPED = 0xAF0E, 0x9237, 0xAC25
AT = {n: a - COMMANDER for n, a in dict(
    legal=0xA821, kills=0xA822, galaxy=0xA827, high=0xA828, low=0xA82A, market=0xA82C,
    hold=0xA82D, space=0xA83E, laser=0xA83F, nova=0xA843, fuel=0xA844, missiles=0xA845,
    bay=0xA846, seeds=0xA852, here=0xA858, tech=0xA85E, government=0xA85F, stock=0xA860,
    mission=0xA871, missions=0xA872).items()}


class System(C.Structure):
    _pack_ = 1
    _fields_ = [("seed", C.c_uint8 * 6), ("x", C.c_uint8), ("y", C.c_uint8),
                ("economy", C.c_uint8), ("government", C.c_uint8), ("tech", C.c_uint8),
                ("population", C.c_uint8), ("productivity", C.c_uint16),
                ("distance", C.c_uint16), ("name", C.c_char * 9)]


class Cell(C.Structure):
    _pack_ = 1
    _fields_ = [(n, C.c_uint8) for n in ("col", "row", "code", "colour")]


class Ours:
    def __init__(self, path, memory):
        self.lib = C.CDLL(path)
        self.cmdr = self.var("cmdr", C.c_uint8 * SIZE)
        self.chosen = self.var("chosen", System)
        self.here_name = self.var("here_name", C.c_char * 9)
        self.price = self.var("price", C.c_uint16 * 17)
        self.cells = self.var("host_text", Cell * 8192)
        self.count = self.var("host_texts", C.c_int)
        self.var("host_memory", C.c_uint8 * 65536)[:] = memory
        self.keys = self.var("host_keys", C.c_uint8 * 64)
        self.lib.text_setup()

    def var(self, name, kind):
        return kind.in_dll(self.lib, name)

    def byte(self, name, value):
        self.var(name, C.c_uint8).value = value

    def call(self, name, keys=b""):
        """Returns the text, and whether it asked for another key."""
        self.count.value = 0
        for i, k in enumerate(keys):
            self.keys[i] = k
        self.var("host_key_at", C.c_int).value = 0
        self.var("host_key_count", C.c_int).value = len(keys)
        more = self.lib.host_call(getattr(self.lib, name))
        return self.text(), bool(more)

    def text(self):
        return [(c.col, c.row, c.code) for c in self.cells[:self.count.value]]


def show(text):
    """Lines of the text, for a report."""
    rows = {}
    for col, row, code in text:
        rows.setdefault(row, {})[col] = chr(code) if 32 <= code < 123 else "#"
    return "\n".join("%2d %s" % (r, "".join(rows[r].get(c, " ") for c in range(1, 32)))
                     for r in sorted(rows))


class Check:
    def __init__(self, path):
        self.o = Original()
        self.us = Ours(path, self.o.peek(0, 65536))
        self.bad = self.good = 0
        self.dice = random.Random(1)

    def same(self, what, a, b, where=""):
        if a == b:
            self.good += 1
            return
        self.bad += 1
        if self.bad > 6:
            return
        print("DIFFERENT", what, where)
        if isinstance(a, list):
            n = next((i for i, (p, q) in enumerate(zip(a, b)) if p != q), min(len(a), len(b)))
            print("from character", n, a[n:n + 4], b[n:n + 4])
            print("-- original\n%s\n-- ours\n%s" % (show(a), show(b)))
        else:
            print("original", a, "\nours    ", b)

    def start(self):
        """A new commander in both."""
        self.o.reset()
        self.o.call(0xA976)
        self.share()

    def share(self):
        """Ours gets the state of the original."""
        o, us = self.o, self.us
        us.cmdr[:] = o.peek(COMMANDER, SIZE)
        c = us.chosen
        c.seed[:] = o.peek(0xAC0F, 6)
        c.x, c.y = o.peek(CURSOR_X), o.peek(CURSOR_Y)
        c.economy, c.government, c.tech, c.population = o.peek(0xAC4B, 4)
        c.productivity, c.distance = o.word(0xAC4F), o.word(0xAC49)
        c.name = o.peek(CHOSEN_NAME, 9).split(b"\0")[0]
        us.here_name.value = o.peek(HERE_NAME, 9).split(b"\0")[0]
        us.price[:] = [o.word(PRICES + 2 * i) for i in range(17)]
        us.byte("fuel_price", o.peek(FUEL_PRICE))
        us.byte("view", o.peek(VIEW))
        us.byte("danger", o.peek(DANGER))
        us.byte("witch", o.peek(WITCH))

    def put(self, name, *values):
        self.o.poke(COMMANDER + AT[name], bytes(values))

    def original(self, address, keys=b"", **regs):
        self.o.text, self.o.keys = [], list(keys)
        try:
            self.o.call(address, **regs)
            return self.o.text, False
        except Done:
            return self.o.text, True

    def state(self, what, where=""):
        self.same(what + ", commander", self.o.peek(COMMANDER, SIZE).hex(" "),
                  bytes(self.us.cmdr).hex(" "), where)

    def chosen(self):
        o, c = self.o, self.us.chosen
        a = (o.peek(0xAC0F, 6), o.peek(CURSOR_X), o.peek(CURSOR_Y), tuple(o.peek(0xAC4B, 4)),
             o.word(0xAC4F), o.word(0xAC49), o.peek(CHOSEN_NAME, 9).split(b"\0")[0])
        b = (bytes(c.seed), c.x, c.y, (c.economy, c.government, c.tech, c.population),
             c.productivity, c.distance, c.name)
        return a, b

    def page(self, what, address, ours, view, keys=b"", where=""):
        self.o.poke(VIEW, bytes([view]))
        self.share()
        a, b = self.original(address, keys), self.us.call(ours, keys)
        self.same(what, a[0], b[0], where)
        self.same(what + ", keys", a[1], b[1], where)

    def rich(self):
        """A commander with everything at random."""
        d = self.dice
        self.start()
        b = lambda *top: [d.randrange(t) for t in top]
        self.put("legal", d.choice((0, 1, 49, 50, 255)))
        self.put("kills", *b(256, 256), d.choice((0, 0, 1, 2, 3, 10, 11, 25, 26, 255)))
        self.put("fuel", *b(71))
        self.put("missiles", *b(5))
        self.put("laser", *b(5, 5, 5, 5))
        self.put("bay", *(255 * d.randrange(2) for _ in range(10)))
        self.put("hold", *(d.choice((0, 0, 1, 5, 20, 99, 200, 250)) for _ in range(17)))
        self.put("stock", *(d.choice((0, 1, 9, 40, 63)) for _ in range(16)), 0)
        self.put("space", *b(36))
        self.o.put_word(COMMANDER + AT["high"], d.choice((0, 0, 1, 9, 10, 99, 6000)))
        self.o.put_word(COMMANDER + AT["low"], d.randrange(10000))
        self.put("tech", *b(16))
        self.o.poke(FUEL_PRICE, bytes(b(80)))

    # --- what is compared ---------------------------------------------------

    def galaxies(self):
        for g in range(8):
            self.start()
            for _ in range(g):
                self.original(0xAC56)
                self.us.lib.galaxy_next()
            self.state("next galaxy", g)
            self.share()
            places = self.systems()
            self.same("systems", 256, len(places))
            for n, (x, y) in enumerate(places):
                self.o.poke(CURSOR_X, bytes([x, y]))
                self.o.poke(VIEW, b"\x09")
                self.share()
                a, b = self.original(0xB991), self.us.call("screen_open")
                self.same("data", *self.chosen(), (g, n))
                self.same("page of data", a[0], b[0], (g, n))
            for _ in range(100):
                here = bytes(self.dice.randrange(256) for _ in range(6))
                self.o.poke(COMMANDER + AT["here"], here)
                self.o.poke(CURSOR_X, bytes(self.dice.randrange(256) for _ in range(2)))
                self.share()
                self.original(0xACC7)
                self.us.lib.galaxy_find()
                self.same("nearest", *self.chosen(), g)

    def systems(self):
        lib, seeds, out = self.us.lib, self.us.var("seeds", C.c_uint16 * 3), []
        lib.seeds_first()
        for _ in range(256):
            out.append((seeds[1] >> 8, seeds[0] >> 8))
            lib.seeds_next()
        return out

    def all_names(self):
        """The names of the systems of this galaxy."""
        lib, seeds = self.us.lib, self.us.var("seeds", C.c_uint8 * 6)
        lib.seeds_first()
        found = []
        for _ in range(256):
            s = C.create_string_buffer(9)
            lib.seeds_name(seeds, s)
            found.append(s.value)
            lib.seeds_next()
        return found

    def names(self):
        self.start()
        lib, found = self.us.lib, self.all_names()
        for name in found[::5] + [b"NOTHING", b"A", found[7] + b"S"]:
            self.o.poke(TYPED, name + b"\0")
            self.original(0xAC77)
            lib.galaxy_search(name)
            if name in found:
                self.same("search", *self.chosen(), name)

    def markets(self):
        self.start()
        for economy in range(8):
            for r in range(256):
                self.o.poke(0xAC4B, bytes([economy]))
                self.o.poke(0x7063, bytes([r]))
                self.share()
                self.us.var("rnd_seed", C.c_uint16).value = r
                self.original(0xAE96)
                self.us.lib.galaxy_market()
                self.state("market", (economy, r))
                self.same("prices", [self.o.word(PRICES + 2 * i) for i in range(17)],
                          list(self.us.price), (economy, r))

    def numbers(self):
        self.start()
        self.o.poke(0xA891, b"\0")
        ours = self.us.lib
        values = list(range(0, 1200)) + [9999, 10000, 10001, 65535] + \
            [self.dice.randrange(65536) for _ in range(1500)]
        for v in values:
            for width in (0, 2, 3, 5, 7):
                for point in (0, 1):
                    self.place()
                    self.o.poke(0xA88E, bytes([width]))
                    self.o.text = []
                    self.o.call(0xB760, hl=v, af=point)
                    self.us.count.value = 0
                    ours.say_number(v, width, point)
                    self.same("number", self.o.text, self.us.text(), (v, width, point))
        for high in (0, 1, 5, 10, 99, 100, 999, 1000, 9999, 65535):
            for low in (0, 1, 9, 10, 99, 100, 999, 1000, 5005, 9999):
                self.place()
                self.o.text = []
                self.o.put_word(0xA828, high)
                self.o.put_word(0xA82A, low)
                self.o.call(0xB7A8)
                self.us.count.value = 0
                ours.say_money(high, low)
                self.same("cash", self.o.text, self.us.text(), (high, low))

    def place(self, col=1, row=3):
        self.o.poke(0xA80D, bytes([col, row]))
        self.us.byte("text_x", col)
        self.us.byte("text_y", row)

    def texts(self):
        """Every text by itself. What one leaves behind counts for the next."""
        self.start()
        for n in range(1, 256):
            self.place(0, 1)
            for a, name in ((0xA892, "text_start"), (0xA893, "text_one"), (0xA891, "text_caps")):
                self.us.byte(name, self.o.peek(a))
            self.us.lib.text_random()
            self.o.poke(0xAC21, self.o.peek(0xAC11, 4))
            a = self.original(0xBAD7, a=n)[0]
            self.us.count.value = 0
            self.us.lib.host_call_number(self.us.lib.say_long, n)
            self.same("long text", a, self.us.text(), n)
        self.start()

    def pages(self):
        for i in range(150):
            self.rich()
            if i & 1:
                self.put("missions", self.dice.randrange(256))
            self.page("status", 0xD0B9, "screen_open", 11)
            self.page("inventory", 0xD279, "screen_open", 12)
            self.page("prices", 0xD07D, "screen_open", 10)
        self.o.poke(WITCH, b"\1")
        self.page("prices in witchspace", 0xD07D, "screen_open", 10)
        self.start()
        self.page("galaxy", 0xAB4E, "screen_open", 7)
        for g in range(3):
            self.start()
            for _ in range(g):
                self.original(0xAC56)
            self.share()
            for n, (x, y) in enumerate(self.systems()):
                self.o.poke(0xA859, bytes([y]))
                self.o.poke(0xA85B, bytes([x]))
                self.page("near systems", 0xA9CA, "screen_open", 8, where=(g, n))

    def keys(self, digits):
        d = self.dice
        out = []
        while len(out) < 40:
            r = d.random()
            if r < 0.45:
                out.append(d.choice(digits))
            elif r < 0.9:
                out.append(13)
            elif r < 0.97:
                out.append(0xFE)
            else:
                out.append(d.choice(b"AZ "))
        return bytes(out)

    def deals(self):
        for what, address, view, digits in (("buy", 0xB27B, 4, b"0123456789"),
                                            ("sell", 0xB474, 5, b"0123456789"),
                                            ("equip", 0xB53F, 6, b"01234567891")):
            for i in range(700):
                self.rich()
                if i % 10 == 9:
                    self.put("nova", 1)
                if i % 10 > 7:
                    self.put("missions", 0x20 * self.dice.randrange(2))
                keys = self.keys(digits)
                if i % 20 == 9:
                    keys = b"Y" + keys
                self.page(what, address, "screen_open", view, keys, (i, keys))
                self.state(what, (i, keys))
                self.same(what + ", fuel price", self.o.peek(FUEL_PRICE),
                          self.us.var("fuel_price", C.c_uint8).value, i)

    def notices(self):
        for keys in (b"N", b"Y ", b"Y"):
            self.start()
            self.put("mission", 1)
            self.page("offer", 0xD219, "screen_offer", 11, keys)
            self.state("offer")
        self.start()
        self.page("won", 0xD243, "screen_won", 11, b" ")
        self.state("won")
        for n in (0x0D, 0xD4):
            self.start()
            self.share()
            a = self.original(0xD1EC, b" ", a=n)
            self.us.byte("text_number", n)
            self.same("end", a, self.us.call("screen_end", b" "), n)
        self.start()
        self.o.poke(0xD5F2, b"\xC9")
        self.page("jump in the station", 0xD5D6, "screen_docked_jump", 11)
        self.start()

    def finds(self):
        self.start()
        a, b = self.all_names()[46:48]
        for typed in (b"\r", a + b"\r", a[:-1] + b"9\xfe" + a[-1:] + b"\r", b"\xfe\xfe" + b + b"\r", b"NOWHERE\r",
                      b"A-B.C\r", b"ABCDEFGHIJ", b"9@\r"):
            self.start()
            self.o.poke(VIEW, b"\7")
            self.share()
            a = self.original(0xB0E9, typed)
            self.us.byte("view", 7)
            self.us.var("keys", C.c_uint8 * 5)[4] = 0x40
            self.same("find", a, self.us.call("screen_step", typed), typed)
            self.same("find, system", *self.chosen(), typed)
        for x, y in ((20, 170), (18, 180), (100, 100)):
            self.start()
            self.o.poke(VIEW, b"\7")
            self.o.poke(CURSOR_X, bytes([x, y]))
            self.share()
            a = self.original(0xB1AC)
            self.us.var("keys", C.c_uint8 * 5)[4] = 0x20
            self.same("distance", a, self.us.call("screen_step"), (x, y))

    def files(self):
        self.o.set_stop(0xD33A, 0xD381, 0xD3E2)
        for _ in range(300):
            self.rich()
            self.put("galaxy", self.dice.randrange(8))
            self.put("missions", self.dice.randrange(256))
            self.share()
            a, b = C.c_uint16(), C.c_uint16()
            self.us.lib.competition_make(C.byref(a), C.byref(b))
            self.place()
            self.o.text = []
            self.o.poke(0xA88E, b"\0\0")
            self.o.call(0xD391)
            got = "".join(chr(c) for _, _, c in self.o.text)
            self.same("competition", got, "%d%05d" % (a.value, b.value))

    def run(self, names):
        for what in names and [getattr(self, n) for n in names] or (self.numbers, self.texts, self.names, self.markets, self.galaxies,
                     self.pages, self.deals, self.notices, self.finds, self.files):
            good, bad = self.good, self.bad
            what()
            print("%-9s %7d right, %d wrong" % (what.__name__, self.good - good, self.bad - bad), flush=True)
        return self.bad != 0


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    sys.exit(Check(sys.argv[1]).run(sys.argv[2:]))
