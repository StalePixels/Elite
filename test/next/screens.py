"""The cases of screens.sh, and what must be on the tilemap after each one.

    screens.py cases SCREENS.so MAP CASES       writes the file for the probe
    screens.py check SCREENS.so MAP OUT         compares

The tilemap must be the same as from the C on this computer, which
test/screens compares with the original."""
import ctypes as C
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "test", "screens"))
import compare  # noqa: E402

MAIN = ("cmdr chosen here_name price fuel_price view danger witch keys key_char options sun "
        "message_time message_col message_text message_name message_number countdown "
        "jump_kind text_number job ready leave result title_again hidden_bank").split()
SCREEN = {"buy": 4, "sell": 5, "equip": 6, "chart": 7, "near": 8, "data": 9, "prices": 10,
          "status": 11, "stock": 12}
ENTER, DELETE = b"\r", b"\xfe"


def symbols(path):
    out = {}
    with open(path) as f:
        for line in f:
            m = re.match(r"_(\w+)\s*= \$([0-9A-F]+) ; addr", line)
            if m and m[1] in MAIN:
                out[m[1]] = int(m[2], 16)
    missing = [n for n in MAIN if n not in out]
    if missing:
        sys.exit("not in the link map: " + " ".join(missing))
    return out


class Case:
    def __init__(self, name, job, keys=b"", quit=b"A", hold=None, function=None, **state):
        self.name, self.job, self.keys, self.quit = name, job, keys, quit
        self.hold, self.state, self.function = hold, state, function


def cases(check):
    """Each case with its commander."""
    check.start()

    def page(name, screen, keys=b"", who="plain", **more):
        return who, Case(name, 1, keys, view=SCREEN[screen], **more)

    yield page("chart", "chart")
    yield page("chart-find", "chart", check.all_names()[46] + b"\r", hold=("keys", 4, 0x40, 1))
    yield page("near", "near")
    yield page("near-distance", "near", hold=("keys", 4, 0x20, 1))
    yield page("near-move", "near", hold=("keys", 1, 0x02, 9))
    yield page("data", "data")
    yield page("prices", "prices")
    yield page("status", "status")
    yield page("status-rich", "status", who="rich")
    yield page("stock", "stock")
    yield page("stock-rich", "stock", who="rich")
    yield page("buy", "buy", b"\r\r3")
    yield page("buy-poor", "buy", b"\r\r\r\r\r99")
    yield page("sell", "sell", b"1\r2", who="rich")
    yield page("equip", "equip")
    yield page("equip-laser", "equip", b"5\r", who="rich")
    yield page("equip-fitted", "equip", b"5\r1", who="rich")
    yield page("nova", "buy", who="nova")
    yield page("refugees", "buy", b"Y", who="nova")
    yield page("prices-flight", "prices", who="flight")
    yield page("status-red", "status", who="red")
    text = dict(view=0, message_col=3, message_number=125)
    yield "flight", Case("flight", 2, message_time=14, message_text=0x64, countdown=21, **text)
    yield "flight", Case("flight-gone", 2, message_time=14, message_text=0xFD, message_name=0x6C, **text)
    yield "flight", Case("flight-bounty", 2, message_time=14, message_text=0xE2, **text)
    yield "plain", Case("title", 3, function="title_open", quit=b" ")
    yield "plain", Case("title-second", 3, b"N", function="title_open", quit=b" ")
    yield "plain", Case("files", 4, function="title_file_menu", quit=b"\r3")
    yield "rich", Case("save", 4, b"2TEST\r", function="title_file_menu", quit=b"3")
    yield "plain", Case("load", 4, b"1TEST\r", function="title_file_menu", quit=b"3")
    yield "rich", Case("save-long", 4, b"2ABCDEFGHIJ\r", function="title_file_menu", quit=b"3")
    yield "plain", Case("load-long", 4, b"1ABCDEFGHIJ\r", function="title_file_menu", quit=b"3")
    yield "plain", Case("load-none", 4, b"1NOBODY\r", function="title_file_menu", quit=b"3")
    yield "plain", Case("load-broken", 4, b"1BROKEN\r", function="title_file_menu", quit=b"3")
    yield "plain", Case("load-short", 4, b"1SHORT\r", function="title_file_menu", quit=b"3")
    # No name: the first commander in the folder, which is the broken one.
    yield "plain", Case("load-first", 4, b"1\r", function="title_file_menu", quit=b"3")
    yield "mission", Case("offer", 5, function="screen_offer", quit=b"N")
    yield "mission", Case("offer-yes", 5, b"Y", function="screen_offer", quit=b" ")
    yield "mission", Case("won", 6, function="screen_won", quit=b" ")
    yield "plain", Case("end", 7, function="screen_end", quit=b" ", text_number=0x0D)
    # Damping off, sound off, then the title.
    yield "plain", Case("pause", 9, b"DQ1", quit=b" ")
    yield "plain", Case("reward", 1, view=5, missions=0x20)


def commander(check, who, case):
    """The state of a case in the original's memory, then in ours."""
    check.dice.seed(5)
    if who in ("rich", "red", "nova"):
        check.rich()
        check.put("legal", 20)
        check.put("kills", 7, 200, 3)
        check.put("hold", 5, 0, 12, 0, 0, 3, 0, 0, 0, 0, 1, 0, 0, 14, 0, 20, 0)
        check.put("tech", 11)
        check.put("missions", 0x40)
        check.put("bay", 255, 255, 0, 0, 255, 255, 255, 255, 255, 255)
        check.put("laser", 1, 2, 0, 4)
        check.o.put_word(compare.COMMANDER + compare.AT["high"], 3)
        check.o.put_word(compare.COMMANDER + compare.AT["low"], 4055)
    else:
        check.start()
    if who == "red":
        check.put("legal", 200)
        check.put("missions", 0)
        check.o.poke(compare.DANGER, b"\2")
    if who == "nova":
        check.put("missions", 0)
        check.put("nova", 1)
    if who == "flight":
        check.o.poke(compare.DANGER, b"\4")
        check.put("fuel", 32)
    if who == "mission":
        check.put("mission", 1)
    if "missions" in case.state:
        check.put("missions", case.state["missions"])
    check.share()


def ours(check, case):
    """The tilemap of the C on this computer, and the state after it."""
    us = check.us
    lib = us.lib
    for name, value in case.state.items():
        if name == "missions":
            continue
        kind = C.c_uint16 if name == "message_number" else C.c_uint8
        us.var(name, kind).value = value
    us.var("options", C.c_uint8).value = 0x8C
    us.var("message_time", C.c_uint8).value = case.state.get("message_time", 0)
    us.var("countdown", C.c_uint8).value = case.state.get("countdown", 0)
    if case.name == "load-broken" or case.name == "load-short":
        us.var("host_file_name", C.c_char * 13).value = case.keys[1:-1] + b".ELI"
        us.var("host_file", C.c_uint8 * 108)[:] = b"ELI\1" + bytes(104)
    if case.job in (1, 2):
        lib.host_call(lib.galaxy_start)
    keys = case.keys
    if case.name.startswith("title"):
        us.call("title_open")
        for k in b"\xff" + keys:
            us.byte("key_char", k)
            lib.title_step()
        us.byte("key_char", 255)
    elif case.job == 2:
        lib.screen_clear()
        lib.screen_flight_text()
    elif case.job == 1:
        first = b"" if case.hold else keys
        us.call("screen_open", first)
        if case.hold:
            name, at, value, n = case.hold
            for _ in range(n):
                us.var("keys", C.c_uint8 * 5)[at] = value
                us.call("screen_step", keys)
        us.call("screen_step")
    else:
        us.call(case.function, keys)
    return bytes(us.var("host_map", C.c_uint8 * 2560)), bytes(us.cmdr), bytes(us.chosen)


def clean(tiles):
    """The 32x24 characters over Layer 2. The colour of a space does not count,
    and the block that blinks is one."""
    out = []
    for row in range(4, 28):
        for col in range(4, 36):
            code, colour = tiles[(row * 40 + col) * 2:(row * 40 + col) * 2 + 2]
            out.append((32, 0) if code in (0, 32, 0x7C) else (code, colour))
    return out


def named(data, at, n):
    """The same bytes with zeros after the end of the name at `at`."""
    name = data[at:at + n].split(b"\0")[0]
    return data[:at] + name.ljust(n, b"\0") + data[at + n:]


def lines(cells):
    return "\n".join("%2d %s" % (r, "".join(chr(c) for c, _ in cells[r * 32:r * 32 + 32]))
                     for r in range(24) if any(c != 32 for c, _ in cells[r * 32:r * 32 + 32]))


def main():
    if len(sys.argv) != 5 or sys.argv[1] not in ("cases", "check"):
        sys.exit(__doc__)
    check, at = compare.Check(sys.argv[2]), symbols(sys.argv[3])
    if sys.argv[1] == "cases":
        with open(sys.argv[4], "w") as f:
            for name in MAIN:
                f.write("var %s %d\n" % (name, at[name]))
            for who, case in cases(check):
                commander(check, who, case)
                us = check.us
                f.write("case %s\n" % case.name)
                state = dict(cmdr=bytes(us.cmdr), chosen=bytes(us.chosen), fuel_price=us.var("fuel_price", C.c_uint8).value,
                             danger=us.var("danger", C.c_uint8).value, witch=0, jump_kind=0, countdown=0,
                             message_time=0, options=0x8C)
                state.update({k: v for k, v in case.state.items() if k != "missions"})
                for name, value in state.items():
                    if name == "message_number":
                        value = value.to_bytes(2, "little")
                    elif not isinstance(value, bytes):
                        value = bytes([value])
                    f.write("poke %d %s\n" % (at[name], value.hex()))
                f.write("job %d\nsettle %d\n" % (case.job, 200 if case.name in ("end", "reward", "won", "offer-yes") else 45))
                if case.hold:
                    name, n, value, times = case.hold
                    f.write("hold %d %d %d\n" % (at[name] + n, value, times))
                f.write("keys %s\nquit %s\n" % (case.keys.hex(), case.quit.hex()))
        return 0
    with open(sys.argv[4], "rb") as f:
        got = f.read()
    bad, at = 0, 0
    for who, case in cases(check):
        commander(check, who, case)
        tiles, cmdr, chosen = ours(check, case) if case.job != 9 else (b"", b"", b"")
        head = b"case %s\n" % case.name.encode()
        if got[at:at + len(head)] != head:
            print("no result for", case.name)
            return 1
        at += len(head)
        there = got[at:at + 2560]
        at += 2560
        theirs = got[at:at + 0x66]
        system = got[at + 0x66:at + 0x66 + 25]
        after = got[at + 0x66 + 25:at + 0x66 + 25 + 3]
        at += 0x66 + 25 + 3
        if case.name == "pause":
            if after[1:] != b"\4\1":
                bad += 1
                print("DIFFERENT pause: options %02x, title %d" % (after[1], after[2]))
            continue
        a, b = clean(tiles), clean(there)
        cmdr, theirs = named(cmdr, 0, 11), named(theirs, 0, 11)
        chosen, system = named(chosen, 16, 9), named(system, 16, 9)
        for what, x, y in (("tilemap", a, b), ("commander", cmdr, theirs), ("system", chosen, system)):
            if x != y:
                bad += 1
                print("DIFFERENT", case.name, what)
                if what == "tilemap":
                    n = [i for i in range(768) if a[i] != b[i]]
                    print("  %d cells, first at column %d, row %d: %s %s" % (
                        len(n), n[0] % 32, n[0] // 32, a[n[0]], b[n[0]]))
                    print("-- wanted\n%s\n-- on the Next\n%s" % (lines(a), lines(b)))
                else:
                    print("  wanted %s\n  got    %s" % (x.hex(" "), y.hex(" ")))
    print("%s: %d differences" % ("screens on the Next", bad))
    return bad != 0


if __name__ == "__main__":
    sys.exit(main())
