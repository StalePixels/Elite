"""Compares a log of probe.lua with the original's speaker, and writes both as
WAV files.

    compare.py LOG FOLDER

For each sound: its length, how often the level crosses its middle, and how well
our samples follow the original's speaker in each 20 ms (1 is the same shape),
at the shift in time that fits best, up to 5 ms. The last column is the largest
shift.
Then the times of the interrupt's work, and what must be silent."""
import array
import bisect
import math
import os
import sys
import wave

import original

RATE = 44100
REST = 128


def speaker(writes):
    """A function: how long the speaker is on before second t. Bit 3 of the port
    is 1/8 of the level, bit 4 the rest."""
    times, sums, levels = [-1.0], [0.0], [0.0]
    for t, v in writes:
        t /= original.CLOCK
        sums.append(sums[-1] + levels[-1] * (t - times[-1]))
        times.append(t)
        levels.append((v >> 4 & 1) * 0.875 + (v >> 3 & 1) * 0.125)

    def at(t):
        i = bisect.bisect_right(times, t) - 1
        return sums[i] + levels[i] * (t - times[i])
    return at


def follow(a, b):
    ma, mb = sum(a) / len(a), sum(b) / len(b)
    a, b = [x - ma for x in a], [x - mb for x in b]
    d = math.sqrt(sum(x * x for x in a) * sum(x * x for x in b))
    return sum(x * y for x, y in zip(a, b)) / d if d > 1e-9 else None


def crossings(v):
    """Changes of side, with a dead zone of 1/8 of the largest value."""
    zone, side, n = max(map(abs, v)) / 8, 0, 0
    for x in v:
        if abs(x) > zone:
            s = 1 if x > 0 else -1
            n += side == -s
            side = s
    return n


def write_wav(path, channels):
    data = array.array("h")
    for frame in zip(*channels):
        data.extend(max(-32767, min(32767, int(x * 32767))) for x in frame)
    if sys.byteorder == "big":
        data.byteswap()
    with wave.open(path, "wb") as w:
        w.setnchannels(len(channels))
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(data.tobytes())


def held(events, start, seconds):
    """Samples of a DAC, which keeps its value until the next write."""
    times = [t for t, _ in events]
    out = []
    for i in range(int(seconds * RATE)):
        k = bisect.bisect_right(times, start + i / RATE) - 1
        out.append((events[k][1] - REST) / 128 if k >= 0 else 0.0)
    return out


def main():
    log, folder = sys.argv[1:3]
    os.makedirs(folder, exist_ok=True)
    stages, marks, dac, ay = {}, [], {"L": [], "C": [], "R": []}, []
    hz60 = 0
    try:
        lines = open(log).read().split("\n")
    except OSError:
        sys.exit("No log: the run gave nothing. Look at the file log beside %s" % log)
    for line in lines:
        if not line:
            continue
        k, t, v = line.split()
        t, v = float(t), int(v)
        if k == "S":
            stages[v] = t
        elif k == "M":
            marks.append((t, v))
        elif k in dac:
            dac[k].append((t, v))
        elif k == "A":
            ay.append((t, v >> 8, v & 255))
        elif k == "V":
            hz60 = v
    if 20 not in stages:
        sys.exit("The run did not come to its end.")
    bad = []
    print("%s Hz, sound_setup %.0f ms" % (60 if hz60 else 50, 1000 * (stages[101] - stages[100])))

    def part(name, first, last):
        a, b = stages[first], stages[last]
        return [x for x in dac[name] if a <= x[0] < b]

    print("%-11s %17s %15s %15s" % ("", "length, ms", "crossings", "follows"))
    print("%-11s %8s %8s %7s %7s %7s %7s %7s" % ("", "orig", "ours", "orig", "ours", "mean", "lowest", "ms"))
    for n, (name, what) in original.SOUNDS.items():
        writes, end = original.run(what)
        first = writes[0][0]
        writes = [(t - first, v) for t, v in writes]
        length = (end - first) / original.CLOCK
        on = speaker(writes)
        path = os.path.join(folder, name)
        write_wav(path + "-original.wav", [[
            0.4 * (on((i + 1) / RATE) - on(i / RATE)) * RATE
            for i in range(int((length + 0.1) * RATE))]])
        if n >= 13:             # a tone of the AY
            mine = [x for x in ay if stages[n] <= x[0] < stages[n + 1]]
            begin = next(t for t, r, v in mine if r == 8 and v)
            stop = next(t for t, r, v in mine if r == 8 and not v and t > begin)
            period = [v for _, r, v in mine if r == 0][-1]
            pitch = original.CLOCK / 2 / 16 / period
            theirs = (len(writes) - 1) / 2 / (writes[-1][0] / original.CLOCK)
            print("%-11s %8.1f %8.1f   %.0f Hz, ours %.0f Hz" % (name, length * 1000, (stop - begin) * 1000, theirs, pitch))
            if abs(stop - begin - length) > 0.021 or abs(pitch / theirs - 1) > 0.02:
                bad.append(name)
            write_wav(path + "-ours.wav", [[
                0.4 * (1 if (i / RATE * pitch) % 1 < 0.5 else 0) * (i / RATE < stop - begin)
                for i in range(int((stop - begin + 0.1) * RATE))]] * 2)
            continue
        mine = part("L" if n > 8 else "C", n, n + 1)
        k = next(i for i, x in enumerate(mine) if x[1] != REST)
        z = max(i for i, x in enumerate(mine) if x[1] != REST)
        begin, ours_length = mine[k][0], mine[z][0] - mine[k][0]
        body = mine[k:z + 1]
        # The speaker's level over the time of each of our samples.
        times = [t - begin for t, _ in body] + [mine[z + 1][0] - begin]
        ends = list(zip(times, times[1:]))
        a = [(on(q) - on(p)) / (q - p) - 0.5 for p, q in ends]
        b = [v - REST for _, v in body]
        scores, shift = [], 0.0
        for i in range(0, len(b), 154):
            if len(b) - i <= 40:
                continue
            tries = []
            for k in range(-100, 101):
                d = k * 5e-5
                s = follow([(on(q + d) - on(p + d)) / (q - p) for p, q in ends[i:i + 154]], b[i:i + 154])
                if s is not None:
                    tries.append((s, -abs(k), d))
            if tries:
                s, _, d = max(tries)
                scores.append(s)
                shift = max(shift, d, key=abs)
        ca, cb = crossings(a), crossings(b)
        mean = sum(scores) / len(scores)
        print("%-11s %8.1f %8.1f %7d %7d %7.3f %7.3f %7.1f" % (name, length * 1000, ours_length * 1000, ca, cb, mean, min(scores), shift * 1000))
        if abs(ours_length - length) > 0.02 or abs(cb - ca) > max(2, ca * 0.15) or mean < 0.8:
            bad.append(name)
        seconds = length + 0.1
        middle = held(part("C", n, n + 1), begin, seconds)
        sides = [held(part(c, n, n + 1), begin, seconds) for c in "LR"]
        write_wav(path + "-ours.wav", [[0.4 * (m + s) for m, s in zip(middle, side)] for side in sides])
    begin = next(t for t, v in part("C", 15, 16) if v != REST)
    middle = held(part("C", 15, 16), begin, 0.3)
    write_wav(os.path.join(folder, "together-ours.wav"), [[0.4 * m for m in middle]] * 2)

    low, high = min(v for _, v in part("C", 15, 16)), max(v for _, v in part("C", 15, 16))
    print("three together: DAC from %d to %d" % (low, high))
    after = [v for c in "LCR" for _, v in part(c, 18, 19) + part(c, 19, 20) if v != REST]
    # What the beam had reached before the list was silent
    late = [t for c in "LCR" for t, v in dac[c] if t > stages[18] + 0.0002 and v != REST]
    print("after sound_stop: %d values that are not silence; switched off: %d tones of the AY"
          % (len(late), len([1 for t, r, v in ay if r == 8 and v and stages[19] < t < stages[20]])))
    if late:
        bad.append("sound_stop")
    if any(r == 8 and v and stages[19] < t < stages[20] for t, r, v in ay):
        bad.append("option")

    video, frame, last = {}, [], 0
    for t, v in marks:
        if v == 1:
            last = t
        elif v == 2:
            s = max(k for k in stages if stages[k] <= t and k < 100) if t >= stages[1] else 0
            video.setdefault(s, []).append(1e6 * (t - last))
            last = t
        elif v == 3:
            frame.append(1e6 * (t - last))
    print("sound_video, us, longest: silent %.0f, one sound %.0f, long %.0f, three %.0f"
          % (max(video[0]), max(max(video[s]) for s in range(1, 9)), max(max(video[s]) for s in range(9, 13)), max(video[15])))
    print("sound_frame, us, longest: %.0f" % max(frame))
    print("Not as the original: " + ", ".join(bad) if bad else "All as the original")
    return 1 if bad else 0


sys.exit(main())
