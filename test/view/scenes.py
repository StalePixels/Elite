"""Scenes of a flight, for the tests that measure and compare."""
import math
from viewlib import ship

COBRAS = [(-120, 60, 520), (150, -50, 560), (0, 0, 420), (-190, -70, 640), (210, 90, 700), (60, -110, 610)]
AXES = [((.5, .35, -.79), (-.2, .93, .29)), ((-.6, .1, -.79), (.1, .99, .05)), ((0, .2, -.98), (0, .98, .2)),
        ((.8, -.2, .56), (.1, .97, .2)), ((-.3, -.5, .81), (.7, .5, .57)), ((.9, .3, -.3), (-.3, .95, .05))]


def six(kinds, scale=1.0, flags=0x40, **more):
    return [ship(k, tuple(int(c * scale) for c in p), *a, speed=20, roll=0x80 | 5, pitch=0x80 | 3, flags=flags, **more)
            for k, p, a in zip(kinds, COBRAS, AXES)]


FAR = ((3000000, 500000, -4000000), (-3600000, 1200000, 5000000))
SUN = ((-30000, 12000, 100000), (900000, 0, 6000000))
SUN_NEAR = ((-9000, 3000, 45000), (900000, 0, 6000000))
WORLD = ((900000, 0, -6000000), (30000, -12000, 100000))
WORLD_NEAR = ((900000, 0, -6000000), (9000, -26000, 47000))
BOTH_NEAR = ((-60000, 12000, 80000), (30000, -14000, 60000))
NONE = bytes(0x27)

# name: (ships from slot 0, (sun, planet), roll, pitch, speed, more)
SCENES = {
    'empty': ([], FAR, 0, 0, 12, {}),
    'one Cobra': ([NONE] + six([13])[:1], FAR, 3, 2, 12, {}),
    'three far': ([NONE] + six([13, 9, 17], 4), FAR, 5, 2, 20, {}),
    'three near': ([NONE] + six([14, 9, 18]), FAR, 5, 2, 20, {}),
    'six at 1000 to 1700': ([NONE] + six([13, 12, 9, 14, 17, 18], 2.4), FAR, 8, 4, 20, {'firing': 1}),
    'six near': ([NONE] + six([13, 12, 9, 14, 17, 18]), FAR, 8, 4, 20, {}),
    'six Cobras near': ([NONE] + six([13] * 6), FAR, 8, 4, 20, {}),
    'fight, all fire': ([NONE] + six([13, 9, 14, 17, 18, 16], .8, 0x48), WORLD, 8, 4, 20, {'firing': 1}),
    'station': ([ship(1, (60, -30, 900), (.2, .1, -.97), (.3, .94, .16), roll=0x80 | 15)], WORLD, 4, 0, 8, {}),
    'station very near': ([ship(1, (40, 20, 330), (.1, .05, -.99), (.4, .91, .1), roll=0x80 | 15)], WORLD, 4, 0, 8, {}),
    'station near, six Cobras': ([ship(1, (60, -30, 900), (.2, .1, -.97), (.3, .94, .16), roll=0x80 | 15)] + six([13] * 6), WORLD, 8, 4, 20, {'firing': 1}),
    'sun near': ([], SUN_NEAR, 4, 2, 20, {}),
    'planet near': ([], WORLD_NEAR, 4, 2, 20, {}),
    'sun and planet near, six': ([NONE] + six([13] * 6), BOTH_NEAR, 8, 4, 20, {}),
}
