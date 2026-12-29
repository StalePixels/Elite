"""The original's own code in a Z80, to compare with the C.

The code comes from the player's tape file: $ELITE_TAPE, or
original/ELITE128.TAP in the project. Needs the Python module z80."""
import os
import sys

try:
    import z80
except ImportError:
    sys.exit("This Python has no module z80. Set PYTHON to one that has it.")

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TAPE = os.environ.get("ELITE_TAPE", os.path.join(ROOT, "original", "ELITE128.TAP"))
FIRST, LENGTH, OFFSET = 0x6048, 40801, 7109
STOP, STACK = 0x5C10, 0x5D6E       # free memory. A return to STOP ends a call
PRINT, WAIT_KEY, PIXEL = 0xBB69, 0xAF48, 0x22AA     # PRINT: the place is counted on
CURSOR = 0xA80D


def tape():
    try:
        with open(TAPE, "rb") as f:
            data = f.read()
    except OSError:
        sys.exit("No tape file. Set ELITE_TAPE to the player's ELITE128.TAP.")
    return data[OFFSET:OFFSET + LENGTH]


class Done(Exception):
    """The code asked for a key and there is none."""


class Original:
    def __init__(self):
        self.code = tape()
        self.m = z80.Z80Machine()
        self.stops = {STOP}
        self.reset()
        for a in (PRINT, WAIT_KEY, PIXEL, STOP):
            self.m.set_breakpoint(a)

    def reset(self):
        code = self.code
        self.poke(0, bytes(65536))
        self.poke(FIRST, code)
        self.poke(0x5D70, code[0xC000 - FIRST:0xC000 - FIRST + 0x2D8])
        self.poke(0x5B00, code[0xC700 - FIRST:0xC800 - FIRST])
        # No sound, no waits for the interrupt, no cursor, no circle.
        for a in (0xB1C0, 0x8461, 0xAF39, 0xB0AB, 0xB0AF, 0x9291, 0x929B, 0xAF56):
            self.poke(a, b"\xC9")
        self.poke(0xB18F, b"\0")
        self.poke(0xB1A2, b"\xC9")
        self.text, self.keys = [], []
        self.points = []

    def poke(self, a, data):
        self.m.set_memory_block(a, bytes(data))

    def peek(self, a, n=1):
        d = bytes(self.m.memory[a:a + n])
        return d[0] if n == 1 else d

    def word(self, a):
        d = self.peek(a, 2)
        return d[0] | d[1] << 8

    def put_word(self, a, v):
        self.poke(a, bytes((v & 255, v >> 8 & 255)))

    def ret(self):
        m = self.m
        m.pc = self.word(m.sp)
        m.sp = (m.sp + 2) & 0xFFFF

    def call(self, address, **regs):
        """Runs a routine to its end. Fills text with (column, row, character)
        and points with (x, y) of each pixel address it asks for. Raises Done
        when it wants a key and `keys` is empty."""
        m = self.m
        m.sp = STACK
        self.put_word(m.sp, STOP)
        for k, v in regs.items():
            setattr(m, k, v)
        m.pc = address
        turns = 0
        while turns < 200:
            m.ticks_to_stop = 1000000
            events = m.run()
            pc = m.pc
            if not events & z80.Z80Machine._BREAKPOINT_HIT:
                if m.halted:
                    raise RuntimeError("halt at %04x" % pc)
                turns += 1
                continue
            if pc in self.stops:
                return
            if pc == PRINT:
                self.character(m.a)
                m.step_over_breakpoint()
            elif pc == WAIT_KEY:
                if not self.keys:
                    raise Done
                m.a = self.keys.pop(0)
                self.ret()
            elif pc == PIXEL:
                y, x = 175 - m.b, m.c
                self.points.append((x, y))
                m.hl = 0x4000 | (y & 0xC0) << 5 | (y & 0x38) << 2 | (y & 7) << 8 | x >> 3
                m.a = x & 7
                self.ret()
        raise RuntimeError("no end, at %04x" % m.pc)

    def set_stop(self, *addresses):
        """A call also ends when it gets to one of these."""
        for a in addresses:
            self.m.set_breakpoint(a)
        self.stops = {STOP, *addresses}

    def character(self, a):
        if a != 32:             # ours leaves a space out
            self.text.append((self.peek(CURSOR), self.peek(CURSOR + 1), a))

    def picture(self, name, scale=2):
        from PIL import Image
        im = Image.new("RGB", (256, 192))
        scr = self.peek(0x4000, 6912)
        for y in range(192):
            for x in range(256):
                b = scr[(y & 0xC0) << 5 | (y & 0x38) << 2 | (y & 7) << 8 | x >> 3]
                at = scr[6144 + (y >> 3) * 32 + (x >> 3)]
                c = at & 7 if b >> (7 - (x & 7)) & 1 else at >> 3 & 7
                v = 255 if at & 64 else 200
                im.putpixel((x, y), (v * (c >> 1 & 1), v * (c >> 2), v * (c & 1)))
        im.resize((256 * scale, 192 * scale), 0).save(name)
