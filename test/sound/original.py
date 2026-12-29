"""The original's own sound code in a Z80: every write to the speaker with its
T-state.

The code comes from the player's tape file: $ELITE_TAPE, or
original/ELITE128.TAP in the project. The noise is the bytes of a 48K ROM: the
last 16K of the file $ROM. Needs the Python module z80."""
import os
import sys

try:
    import z80
except ImportError:
    sys.exit("This Python has no module z80. Set PYTHON to one that has it.")

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TAPE = os.environ.get("ELITE_TAPE", os.path.join(ROOT, "original", "ELITE128.TAP"))
FIRST, LENGTH, OFFSET = 0x6048, 40801, 7109
FRAME = 69888                   # T-states of an interrupt
CLOCK = 3500000
STOP, STACK = 0x5C10, 0x5D6E    # free memory. A return to STOP ends a call
REQUESTS, OPTIONS, STEP = 0x707D, 0xFC14, 0x9082
HALT = 0x900E                   # in the chirp of the pause

# name: a bit of the requests, or the address of a routine
SOUNDS = {
    1: ("bomb", 0x01), 2: ("missile", 0x02), 3: ("explosion", 0x04),
    4: ("hit", 0x08), 5: ("laser", 0x10), 6: ("ecm", 0x20), 7: ("hurt", 0x40),
    8: ("pause", 0x9009), 9: ("launch", 0x9030), 10: ("docking", 0x903B),
    11: ("hyperspace", 0x9046), 12: ("death", 0x9051), 13: ("beep", 0xAF39),
    14: ("lock", 0xA725),
}


def read(path, what):
    try:
        with open(path, "rb") as f:
            return f.read()
    except OSError:
        sys.exit("Cannot read %s: %s" % (what, path))


def run(what):
    """Returns the writes as (T-state, port value), and the T-state of the end."""
    m = z80.Z80Machine()
    if "ROM" not in os.environ:
        sys.exit("Set ROM. The top of original.py says what it is.")
    m.set_memory_block(0, read(os.environ["ROM"], "the ROM")[-16384:])
    code = read(TAPE, "the tape file")[OFFSET:OFFSET + LENGTH]
    m.set_memory_block(FIRST, code)
    m.set_memory_block(OPTIONS, b"\x80")
    # The death takes the step of the noise before it: that of an explosion.
    m.set_memory_block(0x90C6, code[0x91A1 - FIRST:0x91A2 - FIRST])
    out, base = [], [0]
    LIMIT = 1 << 20

    def now():
        return base[0] + LIMIT - m.ticks_to_stop

    def write(port, value):
        if not port & 1:
            out.append((now(), value))
    m.set_output_callback(write)
    m.set_breakpoint(STOP)
    m.set_breakpoint(HALT)
    if what == 0xA725:
        m.set_breakpoint(0xA72E)

    def call(address):
        m.sp = STACK
        m.set_memory_block(STACK, bytes((STOP & 255, STOP >> 8)))
        m.pc = address
        while True:
            m.ticks_to_stop = LIMIT
            m.run()
            base[0] += LIMIT - m.ticks_to_stop
            m.ticks_to_stop = LIMIT
            if m.pc == HALT:        # until the next interrupt
                base[0] = (base[0] // FRAME + 1) * FRAME
                m.pc += 1
            elif m.pc in (STOP, 0xA72E):
                return

    if what > 0x80:
        call(what)
        return out, base[0]
    m.set_memory_block(REQUESTS, bytes((what,)))
    while m.memory[REQUESTS]:
        call(STEP)
        end = base[0]
        # an interrupt that comes during the sound is lost
        base[0] = (end // FRAME + 1) * FRAME
    return out, end
