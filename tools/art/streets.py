"""Paints the blocks of the city: 32 x 32 pixels, each with a colour of the Layer 2 palette.

The lines are the original's. A character of the original always is the same material: roof,
ledge, wall, window, pavement, bush. So a material is chosen by the character, and what the
original mixes from black and white becomes one shade.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'map'))
import city  # noqa: E402

# Indexes of the palette. 0 is black. WALL, ROOF and LEDGE get other colours in each street.
ROAD, PAVE, WOOD, WALL, ROOF, LEDGE, LEAF, GLASS = 8, 16, 24, 32, 40, 48, 56, 64
GOLD, STONE, RED, MESH, GREY = 72, 80, 88, 96, 1

COMMON = {
    GREY: [(1, 1, 1), (2, 2, 2), (3, 3, 3), (4, 4, 4), (5, 5, 5), (6, 6, 6), (7, 7, 7)],
    ROAD: [(0, 0, 1), (1, 1, 1), (1, 1, 2), (2, 2, 2), (2, 2, 3), (3, 3, 3), (0, 0, 0), (1, 2, 2)],
    PAVE: [(1, 1, 1), (2, 2, 2), (3, 3, 2), (3, 3, 3), (4, 4, 3), (4, 4, 4), (5, 5, 4), (6, 6, 5)],
    WOOD: [(1, 0, 0), (2, 1, 0), (3, 1, 0), (3, 2, 1), (4, 2, 1), (5, 3, 1), (6, 4, 2), (7, 5, 3)],
    LEAF: [(0, 1, 0), (0, 2, 0), (0, 2, 1), (1, 3, 1), (1, 4, 1), (2, 5, 1), (3, 6, 2), (5, 7, 2)],
    GLASS: [(0, 0, 2), (0, 1, 3), (0, 2, 4), (1, 3, 5), (2, 5, 6), (4, 6, 7), (7, 7, 4), (7, 6, 2)],
    GOLD: [(2, 1, 0), (3, 2, 0), (4, 3, 0), (5, 4, 0), (6, 5, 0), (7, 6, 1), (7, 7, 3), (7, 7, 5)],
    STONE: [(1, 1, 1), (2, 2, 2), (2, 3, 3), (3, 4, 4), (4, 4, 5), (5, 5, 5), (6, 6, 6), (7, 7, 7)],
    RED: [(1, 0, 0), (2, 0, 0), (3, 0, 0), (4, 0, 0), (5, 1, 0), (6, 1, 1), (7, 2, 1), (7, 4, 3)],
    MESH: [(0, 0, 1), (1, 1, 2), (1, 2, 3), (2, 3, 4), (3, 4, 5), (4, 5, 6), (5, 6, 7), (7, 7, 7)],
}

# The streets have five colours in the original, by the ink of their attribute: so the player
# knows where he is.
SCHEMES = {
    3: {WALL: [(1, 0, 0), (2, 0, 1), (3, 1, 1), (4, 1, 1), (5, 2, 1), (6, 2, 2), (6, 3, 2), (7, 4, 3)],       # red brick
        ROOF: [(1, 0, 1), (2, 1, 2), (3, 1, 2), (3, 2, 3), (4, 2, 3), (4, 3, 4), (5, 3, 4), (6, 4, 5)],
        LEDGE: [(1, 0, 1), (2, 1, 1), (4, 2, 3), (5, 3, 4), (6, 4, 5), (7, 5, 5), (7, 6, 6), (7, 7, 7)]},
    4: {WALL: [(0, 1, 0), (1, 1, 0), (1, 2, 1), (2, 3, 1), (3, 4, 2), (4, 5, 2), (5, 5, 3), (6, 6, 4)],       # moss
        ROOF: [(0, 1, 1), (1, 2, 1), (1, 3, 1), (2, 3, 2), (2, 4, 2), (3, 4, 2), (3, 5, 3), (4, 6, 4)],
        LEDGE: [(0, 1, 0), (1, 2, 1), (2, 4, 2), (3, 5, 3), (4, 5, 3), (5, 6, 4), (6, 7, 5), (7, 7, 6)]},
    5: {WALL: [(0, 0, 1), (0, 1, 2), (1, 2, 3), (1, 3, 4), (2, 3, 5), (3, 4, 5), (4, 5, 6), (5, 6, 7)],       # slate
        ROOF: [(0, 1, 2), (1, 2, 3), (1, 2, 4), (2, 3, 4), (2, 4, 5), (3, 4, 5), (3, 5, 6), (5, 6, 7)],
        LEDGE: [(0, 0, 1), (1, 2, 3), (2, 4, 5), (3, 5, 6), (4, 6, 6), (5, 6, 7), (6, 7, 7), (7, 7, 7)]},
    6: {WALL: [(1, 0, 0), (2, 1, 0), (3, 2, 1), (4, 3, 1), (5, 3, 1), (6, 4, 2), (6, 5, 3), (7, 6, 4)],       # sandstone
        ROOF: [(2, 1, 0), (3, 2, 1), (4, 2, 1), (4, 3, 1), (5, 4, 2), (5, 4, 3), (6, 5, 3), (7, 6, 4)],
        LEDGE: [(1, 0, 0), (3, 2, 1), (4, 3, 2), (5, 4, 2), (6, 5, 3), (7, 6, 4), (7, 7, 5), (7, 7, 6)]},
    7: {WALL: [(0, 0, 0), (1, 1, 1), (2, 2, 2), (3, 3, 3), (4, 4, 4), (5, 5, 4), (5, 5, 5), (6, 6, 6)],       # concrete
        ROOF: [(1, 1, 1), (2, 2, 2), (3, 2, 2), (3, 3, 3), (4, 3, 3), (4, 4, 4), (5, 5, 5), (6, 6, 6)],
        LEDGE: [(0, 0, 0), (2, 2, 2), (3, 3, 3), (4, 4, 4), (5, 5, 5), (6, 6, 6), (7, 7, 6), (7, 7, 7)]},
}
SCHEMES[0] = SCHEMES[4]             # street 44, that nothing leads to

ROOFS = {0x0B}
LEDGES = set(range(0x01, 0x0B)) | {0x0C, 0xF9, 0xFA}
WALLS = {0x0D, 0x0E, 0x0F}
WINDOWS = {0x10, 0x11}
DOORS = set(range(0x23, 0x2C))
SIGNS = {0x21, 0x22, 0x2F, 0x39, 0xF4, 0xF5, 0x9B, 0x9C}
SHOP = set(range(0x5E, 0x65)) | {0xF0}
PAVES = set(range(0x77, 0x86))
FENCE = {0x3A, 0x3B, 0x3C, 0x3D, 0x3E}
POSTS = {0x3F, 0x46, 0x48, 0x49}
PLATE = set(range(0x40, 0x46)) | {0x47, 0x4A, 0x4B}
NOTE = {0x65, 0x66, 0x67}
ARM = set(range(0x4C, 0x54))
GRAVE = {0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x73, 0x74, 0x75, 0x76}
LADDER = {0xB1, 0xB2, 0xB3}


def noise(x, y, k=0):
    """0 to 255, the same at a distance of 32."""
    v = ((x & 31) * 374761 + (y & 31) * 668265 + k * 69069) & 0xFFFFFFFF
    v = (v ^ v >> 13) * 1274126177 & 0xFFFFFFFF
    return (v ^ v >> 16) & 255


def road(x, y):
    n = noise(x, y)
    return ROAD + (1 if n < 26 else 3 if n > 244 else 2)


def paint(block, swap):
    """32 lines of 32 indexes."""
    p = city.bits(block, city.characters(swap), city.SET_CITY)
    code = city.cells(block)
    at = lambda x, y: p[min(31, max(0, y))][min(31, max(0, x))]

    def near(x, y, r=1):
        return sum(at(x + a, y + b) for a in range(-r, r + 1) for b in range(-r, r + 1))

    def mixed(x, y):
        v = p[y][x]
        return sum(at(x + a, y + b) != v for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))) >= 3

    def brick(x, y, base, plain):
        """The bricks of the original, each in its own shade."""
        if plain:
            return base + (3 if noise(x, y) < 40 else 5 if noise(x, y) > 225 else 4)
        if not p[y][x]:
            return base + 1
        a = x
        while a & 31 and p[y][a - 1]:
            a -= 1
        t = y
        while t & 31 and p[t - 1][x]:
            t -= 1
        shade = 3 + noise(a >> 1, t >> 1, 5) % 3
        return base + min(7, shade + (1 if t == y else 0))

    plain_wall = swap == 3 and 0x0E or None
    # the ones of a bush are thick inside it and thin at its edge
    out = []
    for y in range(32):
        line = []
        for x in range(32):
            c, v = code[y >> 3][x >> 3], p[y][x]
            if c == 0:
                i = road(x, y)
            elif c in PAVES:
                solid = any(all(at(x + a + i2, y + b + j) or at(x + a + i2 + 1, y + b + j) or at(x + a + i2, y + b + j + 1)
                                for i2 in (0,) for j in (0,)) for a in (-1, 0) for b in (-1, 0)) and near(x, y) >= 3
                if c in (0x77, 0x78) or not (v or solid):
                    dark = c in (0x77, 0x78)            # in the shadow of the wall
                    i = ROAD + (0 if dark and not v else 4 if dark else 2)
                    if not dark:
                        i = road(x, y)
                elif swap in (1, 7):                    # small stones
                    i = PAVE + (4 + (noise(x >> 1, y >> 1, 9) & 1) if v else 2)
                else:                                   # slabs
                    i = PAVE + (5 if v else 3) if mixed(x, y) else PAVE + (6 if v else 1)
            elif c in ROOFS:
                if swap == 7:                           # tiles
                    i = brick(x, y, ROOF, False)
                else:
                    n = noise(x, y, 3)
                    i = ROOF + (2 if not v else 6 if not at(x - 1, y - 1) else 5 if n > 236 else 3 if n < 12 else 4)
            elif c in LEDGES:
                if mixed(x, y):
                    i = ROOF + 1 + (x + y & 1 if near(x, y, 2) > 14 else 0)
                elif swap == 7 and c == 0x0A or swap == 7 and c == 0x0C:
                    i = brick(x, y, ROOF, False)
                elif not v:
                    i = LEDGE + (1 if near(x, y) > 4 else 0)
                else:
                    i = LEDGE + (7 if not at(x, y - 1) or not at(x - 1, y) else 4 if not at(x, y + 1) or not at(x + 1, y) else 5)
            elif c in WALLS:
                i = brick(x, y, WALL, plain_wall is not None)
                if c == 0x0D and x < 1 or c == 0x0F and x == 31:
                    i = WALL
            elif c in WINDOWS:
                lit = noise(block, y >> 3, 7) & 1 and block in (0x12, 0x20, 0x13)
                s = (x + 2 * y) % 13
                i = GLASS + ((7 if s < 4 else 6) if lit else (5 if s < 2 else 4 if s < 5 else 2 + (y & 7 < 3))) if v else WALL
            elif c in DOORS:
                if mixed(x, y):
                    i = GLASS + 2 + (x + y & 1)
                else:
                    i = WOOD + (6 if not at(x, y - 1) or not at(x - 1, y) else 4) if v else WOOD
            elif c in SIGNS:
                i = GOLD + (6 if y & 7 < 3 else 5) if v else RED + 2
            elif c in SHOP:
                i = GLASS + (6 if y < 8 else 7) if v and c in (0x5F, 0xF0) else GOLD + 5 if v else WOOD + 1
            elif c in FENCE:
                i = MESH + (3 if v else 1) if near(x, y) > 2 else (MESH + 2 if v else road(x, y))
            elif c in POSTS:
                i = MESH + (6 if v and not mixed(x, y) else 3 if v else 0)
            elif c in PLATE:
                i = GOLD + (6 if y & 7 < 4 else 5) if v else RED + 1
            elif c in NOTE:
                i = GOLD + (7 if not at(x - 1, y) else 5) if v else ROAD + 6 if near(x, y) else road(x, y)
            elif c in ARM:
                i = STONE + (7 if not at(x - 1, y) else 5 if not at(x + 1, y) else 6) if v else STONE + 1 if near(x, y) > 5 else road(x, y)
            elif c in LADDER:
                i = MESH + (6 if v else 0) if not mixed(x, y) else WALL + 2
            elif c in GRAVE or block == 0x54 and 8 <= x < 24:
                n = near(x, y)
                if block in (0x5F, 0x60, 0x63) and n < 4:
                    i = LEAF + 1 if n else road(x, y)
                elif v:
                    i = STONE + (7 if not at(x, y - 1) or not at(x - 1, y) else 5 if not at(x + 1, y) or not at(x, y + 1) else 6)
                else:
                    i = STONE + 1 if n > 2 else ROAD + 6 if n else road(x, y)
            else:                                       # bushes
                n = near(x, y, 2)
                if v:
                    i = LEAF + (7 if n > 20 and noise(x >> 1, y >> 1, 1) > 214 else 6 if n > 21 and noise(x, y, 2) > 150 else 5 if n > 16 else 4 if n > 8 else 3 if n > 3 else 2)
                else:
                    i = LEAF + (3 if n > 18 else 2 if n > 12 else 1 if n > 5 else 0) if n > 3 else road(x, y)
            line.append(i)
        out.append(line)
    return out


def palette(ink):
    """{index: colour} of a street with this ink in its attribute."""
    out = {0: (0, 0, 0)}
    for ramps in (COMMON, SCHEMES[ink]):
        for base, colours in ramps.items():
            for k, c in enumerate(colours):
                out[base + k] = c
    return out


def kinds():
    """[(block, swap)] of all that look different, and {(block, swap of the street): its number}."""
    seen, order, number = {}, [], {}
    for n in range(city.STREETS):
        first, rows, swap, _ = city.street(n)
        for a in range(first, first + rows):
            for b in city.row(city.M[a]):
                if (b, swap) in number:
                    continue
                art = paint(b, swap)
                key = repr(art)
                if key not in seen:
                    seen[key] = len(order)
                    order.append((b, swap, art))
                number[b, swap] = seen[key]
    return order, number


if __name__ == '__main__':
    from PIL import Image
    todo = [(0, 0, 14), (1, 0, 34), (4, 14, 34), (7, 0, 34), (9, 0, 34), (13, 0, 34), (16, 0, 34), (8, 0, 34), (32, 0, 23), (35, 0, 18), (41, 0, 34), (21, 0, 34)]
    if len(sys.argv) > 1:
        todo = [(int(a), int(b), 34) for a, b in (t.split('.') for t in sys.argv[1:])]
    sheet = Image.new('RGB', (len(todo) * 196, 34 * 32), (0, 0, 0))
    for i, (n, start, rows) in enumerate(todo):
        first, count, swap, attr = city.street(n)
        pal = palette(attr & 7)
        for r in range(min(rows, count - start)):
            for c, b in enumerate(city.row(city.M[first + start + r])):
                for y, line in enumerate(paint(b, swap)):
                    for x, v in enumerate(line):
                        sheet.putpixel((i * 196 + c * 32 + x, r * 32 + y), tuple(k * 255 // 7 for k in pal[v]))
    os.makedirs(os.path.join(city.memory.TOP, 'build', 'art'), exist_ok=True)
    sheet.save(os.path.join(city.memory.TOP, 'build', 'art', 'city.png'))
