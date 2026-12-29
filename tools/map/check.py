#!/usr/bin/env python3
"""Decodes every item of tools/map/map.json from the player's file, checks what points to what,
and lists the bytes that are in no item. Pictures and texts go to build/map/items/.

    python3 tools/map/check.py
"""
import json
import os
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import city  # noqa: E402
import memory  # noqa: E402
import shapes  # noqa: E402

OUT = os.path.join(memory.TOP, 'build', 'map', 'items')


def pgm(name, lines, top=1):
    with open(os.path.join(OUT, name.replace('/', '-') + '.pgm'), 'wb') as f:
        f.write(b'P5 %d %d 255\n' % (len(lines[0]), len(lines)))
        f.write(bytes(v * 255 // top for line in lines for v in line))


def bitmap(b, wide):
    return [[b[y * wide + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(8 * wide)] for y in range(len(b) // wide)]


def main():
    os.makedirs(OUT, exist_ok=True)
    disk = open(memory.DISK, 'rb').read()
    items = json.load(open(os.path.join(HERE, 'map.json')))
    m = memory.M if hasattr(memory, 'M') else memory.load()[0]
    owner, errors, at = {}, [], {}
    for i in items:
        first, b = int(i['address'], 16), b''
        for p in i['pieces']:
            if p['offset'] + p['length'] > len(disk):
                errors.append(i['id'] + ' is outside the file')
            b += disk[p['offset']:p['offset'] + p['length']]
        if b != m[first:first + i['length']]:
            errors.append(i['id'] + ': the pieces are not what is in memory')
        for a in range(first, first + i['length']):
            if a in owner:
                errors.append('%s and %s share 0x%04X' % (i['id'], owner[a], a))
                break
            owner[a] = i['id']
        at[first] = i
        kind = i['kind']
        if kind == 'masked':
            pgm(i['id'], shapes.picture(first, i['width_bytes'], i['height']), 2)
        elif kind == 'bitmap':
            pgm(i['id'], bitmap(b, i['width_bytes']))
        elif kind == 'font':
            pgm(i['id'], bitmap(b, 1))
        elif kind == 'rows':
            base = city.SET_TEXT if i.get('characters') == 'text' else city.SET_CITY
            chars = city.characters(i.get('swap', 0))
            lines = []
            for r in b:
                drawn = [city.bits(k, chars, base) for k in city.row(r)]
                lines += [[v for d in drawn for v in d[y]] for y in range(32)]
            pgm(i['id'], lines)
        elif kind == 'text':
            if b[-1] != 0xFF:
                errors.append(i['id'] + ' has no end')
            with open(os.path.join(OUT, i['id'].replace('/', '-') + '.txt'), 'w') as f:
                f.write(''.join(' ' if c == 0x40 else '<%d>' % c if c < 0x20 or c > 0x5A else chr(c) for c in b[:-1]) + '\n')
        elif kind == 'tune':
            for part in range(2):
                p = 4 + 4 * part
                ofs, n = b[p] | b[p + 1] << 8, b[p + 2]
                if 12 + ofs + 3 * n > len(b):
                    errors.append('the tune goes on after its end')

    # what the tables point to
    def points(what, a, kind):
        if a not in at or at[a]['kind'] != kind:
            errors.append('%s points to 0x%04X, which is no %s' % (what, a, kind))
    for n in range(city.STREETS):
        points('street %d' % n, city.word(0xD348 + 2 * n), 'rows')
        first, rows, _, _ = city.street(n)
        exits = city.word(0xD2BE + 2 * n)
        for k in range(rows * 32 // 160 + 1):
            e = exits + 2 * k
            if e < 0xD5B8 and k < rows * 32 // 160 and m[e] >= city.STREETS:
                errors.append('street %d has an exit to %d' % (n, m[e]))
    for n in range(32):
        points('the walk of the hero', city.word(0xC5BB + 2 * n), 'masked')
    for n in range(5):
        points('a burst', city.word(0xC507 + 2 * n), 'masked')
    for n in range(4):
        points('a face', city.word(0xA606 + 5 * n), 'bitmap')
        points('a mouth', city.word(0xA608 + 5 * n), 'bitmap')
    print(len(items), 'items')
    print('in no item:')
    run = None
    for a in range(0x4000, 0x10001):
        free = a < 0x10000 and a not in owner
        if free and run is None:
            run = a
        elif not free and run is not None:
            b = m[run:a]
            print('  0x%04X to 0x%04X, %d bytes%s' % (run, a - 1, a - run, ', all 0x%02X' % b[0] if len(set(b)) == 1 else ''))
            run = None
    for e in errors:
        print('ERROR', e)
    return bool(errors)


if __name__ == '__main__':
    sys.exit(main())
