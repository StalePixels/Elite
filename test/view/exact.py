"""The same view in exact maths: which faces of a ship show, and where its
corners are on the screen. It reads the shapes with tools/map/ships.py."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'tools', 'map'))
import ships as original          # noqa: E402

WIDE, HIGH, FOCUS = 256, 128, 256
MEMORY = original.Memory()


def dot(a, b): return sum(p * q for p, q in zip(a, b))
def sub(a, b): return tuple(p - q for p, q in zip(a, b))
def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def unit(v):
    n = dot(v, v) ** .5
    return tuple(c / n for c in v)


class Shape:
    """Faces as (number, corners in order); spikes as edges with a loose end."""

    def __init__(self, n):
        s = original.Ship(MEMORY, n)
        self.v = s.v
        edges = [[p, q, a, b] for _, p, q, a, b in s.e]
        if n == 19:
            for e in edges:
                if e[:2] == [6, 7]:
                    e[2:] = [2 if f == 1 else f for f in e[2:]]
        self.loose = []
        self.faces = []
        for f in range(len(s.f)):
            own = [e for e in edges if e[2] != e[3] and f in e[2:]]
            while True:
                ends = [v for e in own for v in e[:2]]
                out = [e for e in own if 1 in (ends.count(e[0]), ends.count(e[1]))]
                if not out:
                    break
                self.loose += [e for e in out if e not in self.loose]
                own = [e for e in own if e not in out]
            ring = original.outline([e[:2] for e in own])
            normal = original.newell([s.v[i] for i in ring])
            if dot(normal, s.f[f][0]) < 0:
                ring = ring[::-1]
            if n == 14 and f in (5, 6):
                self.faces += [(f, t) for t in self.fold(ring)]
            else:
                self.faces.append((f, ring))
        if not s.f:
            ring = original.outline([e[:2] for e in edges])
            self.faces = [(0, ring), (0, ring[::-1])]

    def fold(self, r):
        """The two triangles of a bent face that make the hull bulge."""
        n = original.newell([self.v[i] for i in r[:3]])
        if dot(n, sub(self.v[r[3]], self.v[r[0]])) <= 0:
            return [r[:3], [r[2], r[3], r[0]]]
        return [r[1:], [r[3], r[0], r[1]]]


def turned(v, side, roof, nose):
    return tuple(v[0] * s + v[1] * r + v[2] * n for s, r, n in zip(side, roof, nose))


def of_view(p, view):
    x, y, z = p
    return [(x, y, z), (-x, y, -z), (z, y, -x), (-z, y, x)][view]


class Seen:
    """A ship at a place: corners before the eye, faces that show, polygons."""

    def __init__(self, shape, place, side, roof, nose, view=0):
        self.shape = shape
        self.c = [of_view(tuple(p + q for p, q in zip(place, turned(v, side, roof, nose))), view)
                  for v in shape.v]

    def facing(self, ring):
        """How far we are in front of the plane of the face."""
        ps = [self.c[i] for i in ring]
        n = unit(original.newell(ps))
        return -dot(n, tuple(sum(p[k] for p in ps) / len(ps) for k in range(3)))

    def polygon(self, ring):
        """The face on the screen, cut by the view."""
        ps = [self.c[i] for i in ring]
        for side in (lambda p: p[2] / 2 - p[0], lambda p: p[2] / 2 + p[0],
                     lambda p: p[2] / 4 - p[1], lambda p: p[2] / 4 + p[1]):
            out = []
            for a, b in zip(ps, ps[1:] + ps[:1]):
                da, db = side(a), side(b)
                if da >= 0:
                    out.append(a)
                if (da >= 0) != (db >= 0):
                    t = da / (da - db)
                    out.append(tuple(p + (q - p) * t for p, q in zip(a, b)))
            ps = out
        return [(128 + FOCUS * x / z, 64 - FOCUS * y / z) for x, y, z in ps if z > 1e-6]


def rows(poly, grow):
    """For each row of the view, the first and the last pixel of a clockwise
    convex polygon that is made larger by `grow` pixels. (1, 0) is none."""
    out = []
    n = len(poly)
    edges = []
    for i in range(n):
        (ax, ay), (bx, by) = poly[i], poly[(i + 1) % n]
        dx, dy = bx - ax, by - ay
        length = (dx * dx + dy * dy) ** .5
        if length > 1e-6:
            # inside: a * x + b * y + c >= 0
            edges.append((-dy / length, dx / length, (dy * ax - dx * ay) / length + grow))
    for y in range(HIGH):
        lo, hi = 0.0, WIDE - 1.0
        for a, b, c in edges:
            rest = b * y + c
            if abs(a) < 1e-9:
                if rest < 0:
                    lo, hi = 1, 0
            elif a > 0:
                lo = max(lo, -rest / a)
            else:
                hi = min(hi, -rest / a)
        lo, hi = -int(-lo // 1), int(hi // 1)
        out.append((lo, hi) if len(edges) > 2 and lo <= hi else (1, 0))
    return out
