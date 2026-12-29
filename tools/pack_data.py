#!/usr/bin/env python3
"""Paints everything and writes data/game.bin and src/game/data.h.

The file has the differences between our pictures and the original's, our palettes, and
tables. Nothing in it can be seen without the original. It needs the original.

    python3 tools/pack_data.py

Each part starts at a multiple of 512 bytes, and goes to pages of its own (src/game/pages.h).
"""
import os
import sys
from concurrent.futures import ProcessPoolExecutor

sys.dont_write_bytecode = True
TOP = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
sys.path.insert(0, os.path.join(TOP, 'tools', 'art'))
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import figures  # noqa: E402
import panel  # noqa: E402
import scenes  # noqa: E402
import shapes  # noqa: E402
import streets  # noqa: E402

city = streets.city

# The sets of pictures that are in the sprites' memory at one time.
STREET, FIGHT1, FIGHT2, LAST = 1, 2, 4, 8
FIGHTS = FIGHT1 | FIGHT2 | LAST
WHEN = {
    'hero': STREET, 'soldier': STREET, 'burst': 15, 'saucer': STREET, 'sword': STREET, 'runner': STREET, 'shooter': STREET,
    'sight': STREET, 'disk': STREET, 'flyer': STREET, 'fighter': FIGHTS, 'fighter-legs': FIGHTS, 'fighter-fist': FIGHTS,
    'rival1': FIGHT1, 'rival2': FIGHT2, 'rival-legs': FIGHT1 | FIGHT2, 'rival-fist': FIGHT1 | FIGHT2, 'skeletor': LAST,
    'skeletor-legs': LAST, 'missile': FIGHTS,
}
SPARE = 7                       # patterns for shots, a beam and four shooters that are half seen


def nine(c):
    """The two bytes of a colour in the hardware's order."""
    r, g, b = c
    if (r, g, b >> 1) == (7, 0, 3):                 # the transparent colour of Layer 2
        g = 1
    return bytes((r << 5 | g << 2 | b >> 1, b & 1))


def flat(colours):
    out = bytearray(512)
    for n, c in colours:
        out[2 * n:2 * n + 2] = nine(c)
    return bytes(out)


def palettes():
    out = b''.join(flat(scenes.palette(ink).items()) for ink in (3, 4, 5, 6, 7))
    out += flat((16 * n + k, c) for n, name in enumerate(figures.SLOTS) for k, c in enumerate(figures.PALETTES[name]))
    return out + flat((16 * n + k, c) for n, p in panel.PALETTES.items() for k, c in enumerate(p))


def block(args):
    b, swap, art = args
    bits = city.bits(b, city.characters(swap), city.SET_CITY)
    return bytes(v ^ (255 if w else 0) for a, c in zip(art, bits) for v, w in zip(a, c))


def scene(n):
    first, base, scroll = scenes.ADDRESSES[n]
    bits, _ = scenes.place(first, base, scroll)
    return bytes(v ^ (255 if w else 0) for a, b in zip(scenes.SCENES[n](), bits) for v, w in zip(a, b))


def faces():
    """For each face 48 x 40, then its open mouth 16 x 8. Then the name, 64 x 24."""
    out = b''
    for n in range(4):
        out += bytes(v ^ (255 if w else 0) for a, b in zip(scenes.face(n), scenes.face_bits(n)) for v, w in zip(a, b))
        art, bits = scenes.face(n, True), scenes.face_bits(n, True)
        out += bytes(art[y][x] ^ (255 if bits[y][x] else 0) for y in range(24, 32) for x in range(16, 32))
    bits, _ = scenes.place(0x63D3 + 5, city.SET_TEXT, 8)
    return out + bytes(v ^ (255 if bits[y][64 + x] else 0) for y, line in enumerate(scenes.logo()) for x, v in enumerate(line))


def nibbles(t):
    return bytes(t[k] << 4 | t[k + 1] for k in range(0, len(t), 2))


def people():
    """(masks of the tiles, lines of C for the table)"""
    masks, table, groups, tiles = b'', [], [], 0
    load = {s: SPARE for s in (1, 2, 4, 8)}
    for g, (wide, high, at) in shapes.GROUPS.items():
        first = len(table)
        slot = figures.SLOTS.index(figures.PARTS[g][0])
        for k, a in enumerate(at):
            art, plain = figures.paint(g, k), shapes.picture(a, wide, high)
            places = []
            for ty in range(0, high, 16):
                for tx in range(0, wide * 8, 16):
                    t, o = [], []
                    for y in range(ty, ty + 16):
                        for x in range(tx, tx + 16):
                            there = y < high and x < wide * 8
                            t.append(art[y][x] if there else 0)
                            o.append(plain[y][x] if there else 0)
                    if any(t):
                        places.append((tx, ty))
                        masks += nibbles([v ^ w for v, w in zip(t, o)])
            table.append('    { 0x%04X, %d, %d, %d, %d, %d },' % (a, tiles, len(places), wide, high, sum(1 << (y // 16 * 2 + x // 16) for x, y in places)))
            tiles += len(places)
        for s in load:
            if WHEN[g] & s:
                load[s] += sum(int(t.split(',')[2]) for t in table[first:])
        groups.append('    { %d, %d, %d, %d },      /* %s */' % (first, len(table) - first, slot, WHEN[g], g))
    assert max(load.values()) <= 128, load
    return masks, tiles, table, groups, load


def board():
    """The panel: tiles of 32 bytes in order of number, each with where the original's bits
    are. 0x0000 is none, up to 0x03FF a cell of the loading screen + 1, more a character."""
    order, where, cells = [], {}, []

    def add(t, source):
        key = bytes(t)
        if key not in where:
            where[key] = len(order)
            if not source:
                bits = [0] * 64
            elif source < 0x400:
                r, c = divmod(source - 1, 32)
                bits = [panel.screen(8 * c + x, 8 * r + y) for y in range(8) for x in range(8)]
            else:
                bits = [panel.M[source + y] >> (7 - x) & 1 for y in range(8) for x in range(8)]
            order.append((source, nibbles([v ^ 15 * w for v, w in zip(t, bits)])))
        return where[key]
    tiles = panel.picture()
    add([0] * 64, 0)
    # The blade and the staff change, so they have their numbers to themselves, from 1 on.
    named = {'BLADE': len(order)}
    for c, r in [(2, r) for r in range(4, 14)] + [(5, r) for r in range(9, 19)]:
        t = tiles[r][c][1]
        where.pop(bytes(t), None)
        where[len(order)] = len(order)
        order.append(None)
        n = len(order) - 1
        order[n] = (r * 32 + c + 1, nibbles([v ^ 15 * panel.screen(8 * c + k % 8, 8 * r + k // 8) for k, v in enumerate(t)]))
        tiles[r][c] = (tiles[r][c][0], n)
    for r in range(24):
        for c in range(32):
            p, t = tiles[r][c]
            n = t if isinstance(t, int) else add(t, r * 32 + c + 1 if any(t) else 0)
            cells += [n, p << 4]

    def row(name, some, sources):
        first = len(order)
        for t, s in zip(some, sources):
            before = len(order)
            where.pop(bytes(t), None)
            add(t, s)
            assert len(order) == before + 1
        named[name] = first
    row('DIGIT', panel.digits(), [0xDED8 + 8 * n for n in range(10)])
    row('NOTE', [panel.note(), [2] * 64], [0xC7AE, 0])
    row('LED', panel.clock(), [0] + [0xDFF8 + 8 * n for n in range(1, 22)])
    row('ARROW_UP', panel.arrow_up(), [0] * 4)
    named['ARROW'] = 0
    empty = b''.join(nibbles(t) for col, rows in ((2, range(4, 14)), (5, range(9, 19))) for t in panel.empty(col, rows))
    out = bytes(cells) + empty + b''.join(s.to_bytes(2, 'little') + m for s, m in order)
    return out, len(order), named


def main():
    order, number = streets.kinds()
    with ProcessPoolExecutor(8) as pool:
        blocks = list(pool.map(block, order))
        views = list(pool.map(scene, range(4)))
    table = bytearray(8 * 256)
    for (b, swap), n in number.items():
        table[swap * 256 + b] = n
    kinds = b''.join(bytes((b, swap)) for b, swap, _ in order)
    masks, tiles, people_table, groups, load = people()
    parts, n_board, named = board()
    out, where = bytearray(), {}

    def part(name, data):
        where[name] = len(out), len(data)
        out.extend(data + bytes(-len(data) % 512))
    part('PALETTES', palettes())
    part('NUMBERS', bytes(table) + kinds)
    part('BOARD', parts)
    part('BLOCKS', b''.join(blocks))
    part('SCENES', b''.join(views))
    part('FACES', faces())
    part('TILES', masks)
    os.makedirs(os.path.join(TOP, 'data'), exist_ok=True)
    with open(os.path.join(TOP, 'data', 'game.bin'), 'wb') as f:
        f.write(out)
    text = '/* Written by tools/pack_data.py: where things are in data/game.bin. */\n#ifndef DATA_H\n#define DATA_H\n\n'
    text += '#define GAME_BIN %dUL\n' % len(out)
    text += ''.join('#define AT_%s %dUL\n#define SIZE_%s %dUL\n' % (n, a, n, s) for n, (a, s) in where.items())
    text += '\n#define KINDS %d                    /* blocks that look different */\n#define TILES %d\n#define BOARD_TILES %d\n' % (len(order), tiles, n_board)
    text += ''.join('#define TILE_%s %d\n' % (n, v) for n, v in named.items() if n != 'ARROW')
    text += '\n#endif\n'
    with open(os.path.join(TOP, 'src', 'game', 'data.h'), 'w') as f:
        f.write(text)
    text = '/* Written by tools/pack_data.py. The pictures: address in the original, first tile, tiles,\n * bytes wide, lines, and which of the 2 x 3 tiles are there. */\n#define FIGURES %d\n' % len(people_table)
    text += 'static const figure_t figures[FIGURES] = {\n' + '\n'.join(people_table) + '\n};\n\n'
    text += '/* Groups of them: first, how many, palette, and in which sets. */\n#define GROUPS %d\nstatic const group_t groups[GROUPS] = {\n' % len(groups) + '\n'.join(groups) + '\n};\n'
    with open(os.path.join(TOP, 'src', 'game', 'figures.h'), 'w') as f:
        f.write(text)
    print(len(out), 'bytes,', len(order), 'blocks,', tiles, 'tiles, sets', load, ',', n_board, 'tiles of the panel')


if __name__ == '__main__':
    main()
