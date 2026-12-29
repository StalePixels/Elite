"""The original's own code, from the player's tape file, in a Z80 in Python.

Its drawing, text and sound are replaced by a RET. Random numbers come from the
test, and each one is kept so that the other program can have the same.
"""
import os
import random

import z80

CODE, FIRST, LENGTH = 7109, 0x6048, 40801
RET = 0xC9
STACK = 0x5CF0          # below the font
END = 0x0008            # where a call from the test returns to
ANSWER = 0x0010         # the key that the stubbed key wait gives

# Drawing, text, sound and waiting. The numbers are addresses in the game.
STUBS = [
    0x741C, 0x745F, 0x7398, 0x7425, 0x7CF0, 0x7CFE, 0x7D04, 0x7859, 0x8E1D, 0x8DF2,
    0x8AC7, 0x8E95, 0x8F42, 0x9030, 0x903B, 0x9046, 0x9051, 0x9287, 0x9291, 0x9A6E,
    0xA660, 0xA6D3, 0xAF39, 0xAF56, 0xB1C0, 0xB0AF, 0xB75C, 0xB760, 0xBA99, 0xBA9D,
    0xBAD7, 0xBA5A, 0xAFF7, 0xAFFA, 0xBC9E, 0xD0B9, 0xD258, 0xE164, 0xE2F1, 0xE729,
    0xE923, 0xEE10, 0x03B5, 0x22B1, 0x8C34,
]


def tape(path):
    with open(path, 'rb') as f:
        return f.read()[CODE:CODE + LENGTH]


class GameOver(Exception):
    pass


class Original:
    def __init__(self, path, stubs=True):
        self.m = m = z80.Z80Machine()
        code = tape(path)
        mem = m.memory
        mem[FIRST:FIRST + LENGTH] = code
        mem[0x5D70:0x5D70 + 0x2D8] = bytes(mem[0xC000:0xC2D8])
        mem[0x5B00:0x5C00] = bytes(mem[0xC700:0xC800])
        self.mem = mem
        self.clean = bytes(mem)
        self.random = random.Random(1)
        self.given = []
        self.callers = []       # where each random number was wanted
        self.hooks = {}
        self.ports = bytearray(b'\xff') * 0x10000
        m.set_input_callback(lambda a: self.ports[a])
        m.set_output_callback(lambda *a: None)
        self.hook(0xED24, self.rnd)
        self.hook(END, None)
        if stubs:
            for a in STUBS:
                mem[a] = RET
            mem[0x8F68:0x8F6A] = b'\xb7\xc9'            # no pause
            mem[0xAF48:0xAF4C] = bytes([0x3A, ANSWER, 0, RET])

    def hook(self, address, what):
        self.hooks[address] = what
        self.m.set_breakpoint(address)

    def rnd(self):
        r = self.random.randrange(256)
        self.given.append(r)
        self.callers.append(self.word(self.m.sp))
        self.m.af = r << 8 | self.random.randrange(2)
        self.ret()

    def ret(self):
        m = self.m
        m.pc = self.word(m.sp)
        m.sp = (m.sp + 2) & 0xFFFF

    def word(self, a):
        return self.mem[a] | self.mem[a + 1] << 8

    def run(self, start, stops, limit=400_000_000):
        """Runs from start to one of stops, and gives the address."""
        m = self.m
        m.pc = start
        for s in stops:
            if s not in self.hooks:
                m.set_breakpoint(s)
        try:
            m.ticks_to_stop = limit
            while True:
                e = m.run()
                pc = m.pc
                if not e & (m._BREAKPOINT_HIT | m._TICKS_LIMIT_HIT):
                    continue            # the end of a frame
                if not e & m._BREAKPOINT_HIT:
                    raise RuntimeError('the original does not end, at %04x' % pc)
                h = self.hooks.get(pc)
                if h:
                    was = pc
                    h()
                    if m.pc == was:
                        self.step_over()
                    m.ticks_to_stop = limit
                elif pc in stops:
                    return pc
        finally:
            for s in stops:
                if s not in self.hooks:
                    m.clear_breakpoint(s)

    def step_over(self):
        m = self.m
        a = m.pc
        m.clear_breakpoint(a)
        m.ticks_to_stop = 1
        m.run()
        m.set_breakpoint(a)

    def call(self, address, **regs):
        m = self.m
        m.sp = STACK
        self.mem[STACK] = END & 255
        self.mem[STACK + 1] = END >> 8
        for k, v in regs.items():
            setattr(m, k, v)
        self.run(address, (END,))

    def tagged(self, address, tag, **regs):
        """A call with the tag of a ship on the stack, as the loop of ships has it."""
        m, mem = self.m, self.mem
        mem[STACK + 2], mem[STACK + 3] = 0, tag
        self.call(address, **regs)
