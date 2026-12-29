#!/usr/bin/env python3
"""The ship shapes of the original, from original/ELITE128.TAP.

ships.py    lists each ship's faces, and says which can be filled: the outline
            is closed, flat and convex, and the normal agrees with it.

The game's code block is at 7109 in the file and runs at 0x6048.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TAPE = os.path.join(HERE, '..', '..', 'original', 'ELITE128.TAP')
CODE, FIRST, LENGTH = 7109, 0x6048, 40801
TABLE, TYPES = 0x6180, 19


class Memory:
    def __init__(self, path=TAPE):
        with open(path, 'rb') as f:
            self.data = f.read()[CODE:CODE + LENGTH]

    def __getitem__(self, a):
        return self.data[a - FIRST]

    def word(self, a):
        return self[a] | self[a + 1] << 8


def signed(v, bit):
    return -v if bit else v


class Ship:
    def __init__(self, m, n):
        at = m.word(TABLE + 4 * (n - 1) + 1)
        self.type, self.at = n, at
        self.nv, self.ne, self.nf = m[at + 3], m[at + 4], m[at + 5]
        va, ea, fa = (at + m.word(at + o) for o in (12, 14, 16))
        self.lists = va, ea, fa
        self.v, self.vinfo, self.e, self.f = [], [], [], []
        for i in range(self.nv):
            x, y, z, s, a, b = (m[va + 6 * i + k] for k in range(6))
            self.v.append((signed(x, s & 128), signed(y, s & 64), signed(z, s & 32)))
            self.vinfo.append((s & 31, a & 15, a >> 4, b & 15, b >> 4))
        for i in range(self.ne):
            vis, p, q, fs = (m[ea + 4 * i + k] for k in range(4))
            self.e.append((vis, p, q, fs & 15, fs >> 4))
        if m.word(at + 16):
            for i in range(self.nf):
                x, y, z, s = (m[fa + 4 * i + k] for k in range(4))
                self.f.append(((signed(x, s & 128), signed(y, s & 64), signed(z, s & 32)), s & 31))


def outline(edges):
    """The corners of the closed outline that the edges make, or None."""
    left = [tuple(e) for e in edges]
    if len(left) < 3:
        return None
    a, b = left.pop(0)
    ring = [a, b]
    while left:
        for e in left:
            if ring[-1] in e:
                left.remove(e)
                ring.append(e[0] if e[1] == ring[-1] else e[1])
                break
        else:
            return None
    return ring[:-1] if ring[0] == ring[-1] and len(set(ring[:-1])) == len(ring) - 1 else None


def sub(a, b): return tuple(p - q for p, q in zip(a, b))
def dot(a, b): return sum(p * q for p, q in zip(a, b))
def cross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def size(a): return dot(a, a) ** .5


def newell(ps):
    n = [0, 0, 0]
    for p, q in zip(ps, ps[1:] + ps[:1]):
        c = cross(p, q)
        n = [i + j for i, j in zip(n, c)]
    return tuple(n)


def check(ship, face):
    """(outline, faults) of one face."""
    ring = outline([(p, q) for _, p, q, a, b in ship.e if face in (a, b) and a != b])
    if ring is None:
        return None, ['open']
    ps, faults = [ship.v[i] for i in ring], []
    n = newell(ps)
    g = ship.f[face][0]
    if not size(g) or not size(n):
        return ring, ['no normal']
    if dot(n, g) < 0:
        n = tuple(-c for c in n)
        ring, ps = ring[::-1], ps[::-1]
    u = tuple(c / size(n) for c in n)
    angle = dot(u, g) / size(g)
    if angle < .95:
        faults.append('normal %.2f' % angle)
    h = [dot(u, p) for p in ps]
    if max(h) - min(h) > 3:
        faults.append('not flat %.1f' % (max(h) - min(h)))
    k = len(ps)
    if any(dot(cross(sub(ps[(i+1) % k], ps[i]), sub(ps[(i+2) % k], ps[(i+1) % k])), u) < -1e-6 * k for i in range(k)):
        faults.append('not convex')
    return ring, faults


def main():
    m = Memory()
    for n in range(1, TYPES + 1):
        s = Ship(m, n)
        print('type %2d at %04X: %d vertices, %d edges, %d faces' % (n, s.at, s.nv, s.ne, len(s.f)))
        for i in range(len(s.f)):
            ring, faults = check(s, i)
            if faults:
                print('   face %2d %s %s normal %s' % (i, ring, ', '.join(faults), s.f[i][0]),
                      [(p, q) for _, p, q, a, b in s.e if i in (a, b)] if ring is None else '')
        same = [(p, q, a) for _, p, q, a, b in s.e if a == b]
        if same:
            print('   lines on one face', same)


if __name__ == '__main__':
    sys.exit(main())
