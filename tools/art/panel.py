"""Paints the panel for the tilemap: 32 x 24 tiles of 8 x 8, and those that change.

The panel is the left and the lower part of the original's loading screen, which is at 0x4000
in its memory. A tile takes one of 16 palettes, and colour 0 is black in each.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'map'))
import memory  # noqa: E402

M = memory.load()[0]
FRAME, SWORD, STAFF, TEXT, CLOCK, FACE = 0, 1, 2, 3, 4, 5
NOTES = 8                       # palettes 8 to 12: the colours that run through the notes
DEEP, BLUE = (0, 0, 1), (0, 0, 3)

PALETTES = {
    FRAME: [(0, 0, 0), (1, 0, 1), (2, 0, 3), (3, 1, 4), (4, 2, 5), (5, 3, 6), (6, 5, 7), (7, 7, 7), DEEP, BLUE,
            (2, 0, 0), (4, 0, 0), (6, 1, 0), (7, 3, 1), (0, 0, 2), (7, 0, 0)],
    SWORD: [(0, 0, 0), DEEP, BLUE, (0, 3, 5), (1, 5, 6), (4, 7, 7), (7, 7, 7), (3, 2, 0), (5, 4, 0), (7, 6, 0), (7, 7, 4),
            (3, 0, 0), (6, 1, 0), (0, 3, 1), (2, 6, 1), (4, 7, 3)],
    STAFF: [(0, 0, 0), DEEP, BLUE, (2, 2, 2), (4, 4, 3), (6, 6, 5), (7, 7, 7), (3, 1, 0), (5, 3, 0), (7, 5, 0), (7, 7, 3),
            (0, 2, 1), (1, 4, 1), (3, 7, 2), (0, 0, 2), (7, 7, 7)],
    TEXT: [(0, 0, 0), DEEP, BLUE, (7, 7, 7), (6, 6, 7), (5, 6, 7), (4, 5, 7), (3, 4, 6), (7, 7, 4), (7, 6, 1), (7, 5, 0), (6, 4, 0),
           (4, 2, 0), (0, 0, 2), (0, 0, 0), (7, 7, 7)],
    CLOCK: [(0, 0, 0), (0, 1, 0), (1, 6, 1), (3, 7, 3), (0, 3, 0)] + [(0, 0, 0)] * 11,
    FACE: [(0, 0, 0), DEEP, BLUE, (7, 6, 1), (5, 4, 0), (7, 5, 3), (4, 2, 1), (2, 1, 0)] + [(0, 0, 0)] * 8,
}
for _n, _c in enumerate([(7, 1, 1), (7, 2, 7), (2, 7, 1), (1, 7, 7), (7, 7, 1)]):
    _d = tuple(v * 4 // 7 for v in _c)
    PALETTES[NOTES + _n] = [(0, 0, 0), DEEP, BLUE, (7, 7, 7), _c, _d] + [(0, 0, 0)] * 10


def screen(x, y):
    return M[0x4000 | (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1


def ink(x, y):
    return M[0x5800 + (y >> 3) * 32 + (x >> 3)] & 7


def palette_of(c, r):
    if 1 <= c <= 6 and 1 <= r <= 18:
        return SWORD if c < 4 else STAFF
    if r in (20, 21):
        if 1 <= c <= 14:
            return TEXT
        if c in (18, 19):
            return TEXT if r == 20 else FACE
        if 24 <= c <= 30:
            return CLOCK
    return FRAME


def lit(x, y):
    """2 at an edge to the light, 0 at one away from it, or 1."""
    if not screen(x - 1, y) or not screen(x, y - 1):
        return 2
    return 0 if not screen(x + 1, y) or not screen(x, y + 1) else 1


def under(x, y):
    """The blue behind the things of the panel."""
    return 1 if x < 10 or y < 10 or 144 <= x < 145 or 158 < y < 162 else 2


def pixel(x, y):
    p, v = palette_of(x >> 3, y >> 3), screen(x, y)
    if p == FRAME:
        if ink(x, y) == 2 or 128 <= x < 137 and 158 <= y < 177 or 168 <= x < 184 and 158 <= y < 177:
            return (12 if (y - 158) % 5 < 2 else 11) if v else 10 if y % 5 == 0 else 1
        if not v:
            return 0
        return 2 + lit(x, y) * 2 - (1 if y > 167 else 0) + (1 if y < 4 else 0)
    if p == SWORD:
        if not v:
            inside = 113 > y > 38 and 17 < x < 23
            return 3 if inside else under(x, y)
        if y < 24:
            return 15 if lit(x, y) == 2 else 14
        if y < 120 and 16 <= x < 24 and ink(x, y) == 5:
            return 6 if x in (18, 19) and y < 40 else 5 if x < 19 else 4 if x < 22 else 3
        if ink(x, y) == 6:
            return 7 + lit(x, y) + (1 if y < 122 else 0)
        if y < 144:
            return 12 if x < 21 else 11
        return 14 if x < 20 else 13
    if p == STAFF:
        if not v:
            if 27 < y < 70 and sum(screen(x + a, y + b) for a in (-1, 0, 1) for b in (-1, 0, 1)) > 3:
                return 14
            return under(x, y) if x != 44 or y < 72 else 7
        if y < 24:
            return 5 if lit(x, y) else 4
        i = ink(x, y)
        if i == 4:
            return 13 if lit(x, y) == 2 else 12
        if y >= 72:
            return 10 if x == 42 else 9 if x == 43 else 8
        if x < 48 and y < 48 or i == 7:
            return 4 + lit(x, y)
        return 8 + lit(x, y)
    if p == TEXT:
        if x >= 56 and x < 120 or 152 <= x < 160:
            v = 0                               # digits and notes come later
        if not v:
            return under(x, y)
        if y >= 168:
            return 8 + min(4, (y - 168) // 2)
        return 3 + min(4, (y - 160) // 2)
    if p == FACE:
        return under(x, y) if not v else 3 + (y > 172) if y < 171 or x < 150 or x > 155 else 5
    return 0


def picture():
    """24 rows of 32 tiles: (palette, 64 pixels)."""
    return [[(palette_of(c, r), [pixel(8 * c + x, 8 * r + y) for y in range(8) for x in range(8)]) if c < 8 or r > 18 else (FRAME, [0] * 64)
             for c in range(32)] for r in range(24)]


def empty(col, rows):
    """A column of the panel with no blade in it."""
    return [[under(8 * col + x, 8 * r + y) for y in range(8) for x in range(8)] for r in rows]


def glyph(at, n=8):
    return [[M[at + y] >> (7 - x) & 1 for x in range(8)] for y in range(n)]


def digits():
    """0 to 9 for the score."""
    out = []
    for n in range(10):
        g = glyph(0xDED8 + 8 * n)
        out.append([(3 + y // 2 if g[y][x] else under(80, 160 + y)) for y in range(8) for x in range(8)])
    return out


def note():
    g = glyph(0xC7AE)
    return [(3 if g[y][x] and x < 4 and y > 3 and not g[y - 1][x] else 5 if g[y][x] and y > 5 else 4 if g[y][x] else 2) for y in range(8) for x in range(8)]


def clock():
    """The parts of the digits of the clock: character 0 is none, then 1 to 21."""
    out = []
    for n in range(22):
        g = glyph(0xDFF8 + 8 * n) if n else [[0] * 8] * 8
        out.append([(3 if g[y][x] and (not y or not g[y - 1][x]) else 2 if g[y][x] else 0) for y in range(8) for x in range(8)])
    return out


def arrow_up():
    """The compass in a street that goes up: 2 x 2 tiles from line 8. In the others the arrow
    of the loading screen is there."""
    shape = {11: (11, 13), 12: (10, 14), 13: (9, 15), 14: (8, 16)}
    shape.update({y: (10, 14) for y in range(15, 23)})
    out = []
    for r in range(2):
        for c in range(2):
            t = []
            for y in range(8 + 8 * r, 16 + 8 * r):
                for x in range(8 * c, 8 * c + 8):
                    a, b = shape.get(y, (0, 0))
                    t.append((6 if x == a or y == 14 else 3 if x == b - 1 and y > 14 else 5) if a <= x < b else under(32 + x, y))
            out.append(t)
    return out


if __name__ == '__main__':
    from PIL import Image
    im = Image.new('RGB', (256, 232), (60, 60, 60))

    def put(px, py, p, t):
        for i, v in enumerate(t):
            im.putpixel((px + i % 8, py + i // 8), tuple(c * 255 // 7 for c in PALETTES[p][v]))
    tiles = picture()
    for r in range(24):
        for c in range(32):
            put(8 * c, 8 * r, *tiles[r][c])
    for n, t in enumerate(digits()):
        put(9 * n, 200, TEXT, t)
    for n in range(5):
        put(100 + 9 * n, 200, NOTES + n, note())
    for n, t in enumerate(clock()):
        put(9 * n, 210, CLOCK, t)
    for n, t in enumerate(arrow_up()):
        put(160 + (n & 1) * 8, 194 + (n >> 1 & 1) * 8, STAFF, t)
    print(len({(p, bytes(t)) for row in tiles for p, t in row}), 'different tiles')
    im.resize((1024, 928), 0).save(os.path.join(memory.TOP, 'build', 'art', 'panel.png'))
