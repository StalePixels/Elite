#!/usr/bin/env python3
"""Decodes every item of map.json from original/ELITE128.TAP into build/map/.

It stops when an item is outside the file, when two items have the same byte,
when a pointer of a table leads to no item, when texts do not end where the
item ends, or when the squares, the tape or a ship are not what they should
be. Then it lists the bytes of the file that are in no item. The pictures need
Pillow. The outputs are parts of the original: they stay in build/.
"""
import json
import os
import sys

import ships

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..', '..')
OUT = os.path.join(ROOT, 'build', 'map')


def stop(item, why):
    sys.exit('%s: %s' % (item['id'], why))


def picture(name, w, h, bit):
    from PIL import Image
    im = Image.new('L', (w, h))
    im.putdata([255 if bit(x, y) else 0 for y in range(h) for x in range(w)])
    to = os.path.join(OUT, name.replace('/', '-') + '.png')
    im.resize((w * 4, h * 4), 0).save(to)


def spectrum(b, x, y):
    return b[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7)) & 1


def texts(item, b):
    parts = b.split(b'\0')
    if parts[-1] or len(parts) - 1 != item['count']:
        stop(item, '%d texts, and %d bytes after the last' % (len(parts) - 1, len(parts[-1])))
    with open(os.path.join(OUT, item['id'].replace('/', '-') + '.txt'), 'w') as f:
        for n, t in enumerate(parts[:-1]):
            f.write('%d %s\n' % (n, ''.join(chr(c) if 32 <= c < 96 else '{%d}' % c for c in t)))


def main():
    with open(os.path.join(ROOT, 'original', 'ELITE128.TAP'), 'rb') as f:
        data = f.read()
    with open(os.path.join(HERE, 'map.json')) as f:
        items = json.load(f)
    os.makedirs(OUT, exist_ok=True)
    owner = [None] * len(data)
    at, bytes_of = {}, {}
    for i in items:
        b = b''
        for p in i['pieces']:
            if p['offset'] < 0 or p['offset'] + p['length'] > len(data):
                stop(i, 'is outside the file')
            for x in range(p['offset'], p['offset'] + p['length']):
                if owner[x]:
                    stop(i, 'has a byte of %s, at %d' % (owner[x], x))
                owner[x] = i['id']
            b += data[p['offset']:p['offset'] + p['length']]
        bytes_of[i['id']] = b
        if 'address' in i:
            at[int(i['address'], 16)] = i
    m = ships.Memory()
    for i in items:
        b, kind = bytes_of[i['id']], i['kind']
        if kind == 'texts':
            texts(i, b)
        elif kind == 'screen':
            picture(i['id'], 256, 192, lambda x, y: spectrum(b, x, y))
        elif kind == 'screen-third':
            picture(i['id'], 256, 64, lambda x, y: spectrum(b, x, y))
        elif kind in ('bitmap', 'font'):
            w, h, n = i.get('width_bytes', 1), i.get('height', 8), i.get('count', 1)
            if w * h * n != len(b):
                stop(i, 'has another size')
            picture(i['id'], w * 8, h * n, lambda x, y: b[y * w + (x >> 3)] >> (7 - (x & 7)) & 1)
        elif kind == 'squares':
            for n in range(256):
                if b[n] | b[256 + n] << 8 != n * n:
                    stop(i, 'is not a table of squares')
        elif kind == 'pairs':
            if any(not (65 <= c <= 90 or c in b'?@ ') for c in b[:-2]) and i['id'] != 'text/pairs-long':
                stop(i, 'has something that is no letter')
        elif kind == 'ship-table':
            for n in range(i['count']):
                if b[4 * n] != 0xC3 or b[4 * n + 1] | b[4 * n + 2] << 8 not in at:
                    stop(i, 'record %d leads to no item' % (n + 1))
        elif kind == 'ship':
            s = ships.Ship(m, i['type'])
            for a in s.lists[:2] + ((s.lists[2],) if s.f else ()):
                if a not in at:
                    stop(i, 'has a list at %04X that is no item' % a)
            if any(max(p, q) >= s.nv or (s.f and max(f, g) >= s.nf) for _, p, q, f, g in s.e):
                stop(i, 'has an edge to a vertex or a face that it has not')
    where = 0
    for n in range(1, 7):                       # the blocks of the tape
        size = data[where] | data[where + 1] << 8
        x = 0
        for c in data[where + 2:where + 2 + size]:
            x ^= c
        if x:
            sys.exit('tape block %d: the checksum is wrong' % n)
        where += 2 + size
    if where != len(data):
        sys.exit('the tape goes on after its last block')
    print('%d items' % len(items))
    start = None
    for x in range(len(data) + 1):
        free = x < len(data) and owner[x] is None
        if free and start is None:
            start = x
        elif not free and start is not None:
            a = start - ships.CODE + ships.FIRST
            what = 'all 0' if not any(data[start:x]) else 'NOT 0'
            print('in no item: %d:%d  (%04X to %04X)  %s' % (start, x - start, a, a + x - start - 1, what))
            start = None


if __name__ == '__main__':
    sys.exit(main())
