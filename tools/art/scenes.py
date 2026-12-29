"""Paints the full scenes, 192 x 152, and the faces of the briefings, 48 x 40 with a mouth.

The lines are the original's. Sky, stars, ground and light are ours.
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'map'))
import streets as art  # noqa: E402
from streets import noise  # noqa: E402

pic = art.city
M = pic.M
W, H = 192, 152

# Texts: a ramp of 8 goes down each letter. They are in every palette.
SILVER, YELLOW, GREEN, PURPLE, BRIGHT = 104, 112, 120, 128, 136
FONTS = {
    SILVER: [(7, 7, 7), (7, 7, 7), (6, 6, 7), (5, 6, 7), (4, 5, 6), (3, 4, 6), (3, 3, 5), (2, 2, 4)],
    YELLOW: [(7, 7, 5), (7, 7, 3), (7, 6, 1), (7, 5, 0), (6, 4, 0), (6, 3, 0), (5, 2, 0), (4, 1, 0)],
    GREEN: [(6, 7, 5), (4, 7, 3), (3, 6, 2), (2, 6, 2), (1, 5, 2), (1, 4, 2), (0, 3, 2), (0, 2, 1)],
    PURPLE: [(7, 6, 7), (7, 5, 7), (7, 3, 6), (6, 2, 6), (5, 1, 5), (4, 1, 5), (3, 0, 4), (2, 0, 3)],
    BRIGHT: [(7, 7, 7)] * 8,
}
# Ramps that only scenes have.
SKY, GROUND, BRICK, GLOW, BONE, FLESH, HAIR, NIGHT = 144, 152, 160, 168, 176, 184, 192, 200
METAL = 208
SCENE = {
    SKY: [(0, 0, 1), (0, 0, 2), (0, 1, 2), (0, 1, 3), (1, 1, 4), (1, 2, 4), (2, 2, 5), (3, 3, 5)],
    GROUND: [(0, 0, 0), (1, 1, 1), (2, 1, 1), (2, 2, 2), (3, 2, 2), (3, 3, 3), (4, 3, 3), (5, 4, 4)],
    BRICK: [(1, 0, 1), (2, 0, 1), (3, 1, 1), (3, 1, 2), (4, 1, 2), (4, 2, 2), (5, 2, 2), (6, 3, 3)],
    GLOW: [(1, 0, 1), (2, 0, 2), (3, 0, 3), (4, 0, 4), (5, 1, 5), (6, 3, 6), (7, 5, 7), (7, 7, 7)],
    BONE: [(1, 1, 1), (2, 2, 1), (3, 3, 2), (4, 4, 3), (5, 5, 3), (6, 6, 4), (7, 7, 5), (7, 7, 7)],
    FLESH: [(2, 0, 0), (3, 1, 1), (4, 2, 1), (5, 3, 2), (6, 4, 2), (7, 5, 3), (7, 6, 4), (7, 7, 6)],
    HAIR: [(2, 0, 0), (3, 1, 0), (4, 1, 0), (5, 2, 0), (6, 3, 1), (7, 4, 1), (7, 5, 1), (7, 7, 3)],
    NIGHT: [(0, 0, 0), (0, 0, 1), (1, 0, 1), (1, 0, 2), (2, 0, 2), (2, 0, 3), (3, 0, 3), (3, 1, 4)],
    METAL: [(0, 0, 1), (1, 1, 2), (2, 2, 3), (3, 3, 4), (4, 4, 5), (5, 5, 6), (6, 6, 7), (7, 7, 7)],
}


def palette(ink=6):
    """The palette of the streets, and that of texts and scenes."""
    out = art.palette(ink)
    for ramps in (FONTS, SCENE):
        for base, colours in ramps.items():
            for k, c in enumerate(colours):
                out[base + k] = c
    return out


def place(first, base, scroll=0):
    """(lines of bits, lines of characters) of a scene."""
    b, c = [], []
    for r in range(5):
        blocks = pic.row(M[first + r])
        drawn = [pic.bits(k, M, base) for k in blocks]
        codes = [pic.cells(k) for k in blocks]
        for y in range(32):
            b.append([v for k in drawn for v in k[y]])
        for y in range(4):
            c.append([v for k in codes for v in k[y]])
    return b[scroll:scroll + H], c[scroll >> 3:]


class Look:
    def __init__(self, b):
        self.b = b

    def at(self, x, y):
        return self.b[min(len(self.b) - 1, max(0, y))][min(len(self.b[0]) - 1, max(0, x))]

    def near(self, x, y, r=1):
        return sum(self.at(x + a, y + b) for a in range(-r, r + 1) for b in range(-r, r + 1))

    def mixed(self, x, y):
        v = self.b[y][x]
        return sum(self.at(x + a, y + b) != v for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))) >= 3

    def lit(self, x, y):
        """2 at an edge to the light, 0 at one away from it, or 1."""
        return 2 if not self.at(x - 1, y) or not self.at(x, y - 1) else 0 if not self.at(x + 1, y) or not self.at(x, y + 1) else 1


def steps(v, x, y, last=7):
    """A shade from a real number, with a small change at each step so that it does not band."""
    n = int(v + (0.5 if (x + y) & 1 else 0.0) + 0.25)
    return max(0, min(last, n))


def star(x, y, some=3):
    n = (x * 7919 + y * 104729 + x * y * 31) % 1009
    return 7 if n < some else 4 if n < some * 3 else 0


def areas(at, ink):
    """The cells that a list of the original gives this ink. It has x, y, width, height and
    colour of each area, and ends with 0xFF."""
    out = set()
    while M[at] != 0xFF:
        x, y, w, h, colour = M[at:at + 5]
        cells = {(x + a - 8, y + c) for a in range(w) for c in range(h)}
        out = out | cells if colour & 7 == ink else out - cells
        at += 5
    return out


def scrapyard():
    b, code = place(0x63CE, pic.SET_TEXT)
    crates, lamp, candle = areas(0xCE37, 2), areas(0xCE37, 6), areas(0xCE37, 5)
    k = Look(b)
    out = []
    for y in range(H):
        line = []
        for x in range(W):
            v, c = b[y][x], code[y >> 3][x >> 3]
            if y < 48:
                moon = (x - 88) ** 2 + (y - 15) ** 2
                cell = (x >> 3, y >> 3)
                if v and (cell in lamp or cell in candle):
                    i = art.GLASS + (7 if cell in lamp else 5)
                elif v and k.near(x, y, 4) < 45 and k.near(x, y, 2) < 17:
                    i = art.GLASS + 1
                elif v:
                    i = art.STONE + (7 if (x - 85) ** 2 + (y - 12) ** 2 < 50 else 6) if moon < 81 else SKY + 7 if moon < 130 else \
                        SILVER if star(x, y) == 7 and y < 34 else SKY + steps(y / 9.0, x, y, 6)
                else:
                    i = SKY + (2 if k.at(x - 1, y) or k.at(x, y - 1) else 0)
            elif y < 96:
                if (x >> 3, y >> 3) in crates:
                    crate = v and not k.mixed(x, y)
                    i = art.WOOD + (3 + k.lit(x, y) + (noise(x >> 3, y >> 1) & 1) if crate else 2 if v else 0)
                elif v:
                    i = art.MESH + (4 if y < 60 else 3 if y < 80 else 2)
                else:
                    i = SKY + (3 if y < 60 else 2 if y < 80 else 1)
            else:                               # the ground
                d = (y - 94) / 58.0
                n = noise(x >> 1, y, 3)
                crack = abs(((x - 96) / (0.35 + d)) % 60 - 30) < 0.8 or y in (99, 105, 114, 127, 144)
                i = GROUND + (steps(1.6 + d * 3.4, x, y) if not crack else 1)
                if n < 12:
                    i = GROUND + 1
                elif n > 246:
                    i = GROUND + 6
            line.append(i)
        out.append(line)
    return out


def store():
    b, code = place(0x63C4, pic.SET_CITY, 8)
    k = Look(b)
    windows = [(8, 33, 17, 16), (8, 97, 17, 16), (55, 57, 26, 16), (111, 57, 26, 16), (55, 89, 26, 16), (111, 89, 26, 16), (167, 33, 17, 16), (167, 97, 17, 16)]
    out = []
    for y in range(H):
        line = []
        for x in range(W):
            v, c = b[y][x], code[y >> 3][x >> 3]
            sky = y < 24 and not k.near(x, y, 2) or 64 <= x < 128 and y < 39
            hole = [w for w in windows if w[0] <= x < w[0] + w[2] and w[1] <= y < w[1] + w[3]]
            if sky and not v:
                i = SILVER if star(x, y, 4) == 7 else SKY + steps(y / 9.0, x, y, 5)
            elif hole and not v and k.near(x, y) < 3:
                wx, wy = hole[0][0], hole[0][1]
                edge = x - wx < 2 or y - wy < 2
                i = NIGHT + (0 if edge else 1 + min(3, (y - wy) // 4))
            elif y >= 144:
                i = art.road(x, y) if not v else art.ROAD + 5
            elif y >= 136:
                i = art.PAVE + (6 if y == 136 else 5 if v else 3)
            elif c in art.DOORS or 103 <= x < 128 and y > 112:
                i = art.GLASS + 2 + (x + y & 1) if k.mixed(x, y) else art.WOOD + (4 + k.lit(x, y) if v else 0)
            elif k.mixed(x, y) and y < 24:
                i = art.LEDGE + 1
            elif y < 24:
                i = art.LEDGE + (3 + 2 * k.lit(x, y) if v else 0)
            elif not v:
                i = BRICK + (1 if y > 30 else 0)
            else:
                a = x
                while a and b[y][a - 1] and x - a < 8:
                    a -= 1
                light = 1.5 * math.exp(-((x - 96) / 70.0) ** 2) - (y - 80) / 110.0
                i = BRICK + max(2, min(7, int(3.4 + light + (noise(a >> 1, y >> 1, 4) % 3) * 0.7)))
                if y == 24 or 64 <= x < 128 and 40 <= y < 42 or k.near(x, y) > 7:
                    i = art.LEDGE + 5
            line.append(i)
        out.append(line)
    return out


def castle():
    b, code = place(0x63BF, pic.SET_CITY)
    k = Look(b)
    out = []
    for y in range(H):
        line = []
        for x in range(W):
            v = b[y][x]
            r = math.hypot((x - 95.5) / 1.15, y - 100)
            if y >= 128 and 32 <= x < 160:
                n = k.near(x, y, 2)
                edge = min(x - 32, 159 - x)
                if v:
                    i = art.GOLD + (4 + k.lit(x, y) - (2 if y > 142 else 1 if y > 134 else 0) - (1 if edge < 14 else 0) if n > 9 else 1)
                else:
                    i = art.WOOD + (1 if n > 12 else 0)
                if y < 130 and v:
                    i = art.GOLD + 6
            elif v and 64 <= x < 128 and y >= 56 or 64 <= x < 128 and y >= 56 and k.near(x, y, 1) > 3:
                ring = math.hypot(x - 96, y - 97)
                ramp = art.GOLD if ring < 9 else art.STONE
                if k.mixed(x, y):
                    i = ramp + 2 + (x + y & 1)
                else:
                    i = ramp + ((5 + k.lit(x, y) - (1 if 82 < x < 88 or x > 120 else 0)) if v else 0)
            else:                               # the deep behind the throne
                glow = max(0.0, 5.2 - abs(r - 6) / 11.0)
                far = max(0.0, (r - 78) / 7.0)
                if star(x, y, 5) == 7 and glow < 2.5:
                    i = SILVER + (noise(x, y) & 3)
                elif star(x, y, 5) == 4 and glow < 2.5:
                    i = SKY + 6
                elif far > glow:
                    i = SKY + steps(min(6.4, far), x, y)
                else:
                    i = NIGHT + steps(glow, x, y, 6)
            line.append(i)
        out.append(line)
    return out


def screen():
    b, code = place(0x63C9, pic.SET_TEXT)
    k = Look(b)
    out = []
    for y in range(H):
        line = []
        for x in range(W):
            v = b[y][x]
            i = 0
            lamps = 32 <= y < 128 and (48 <= x < 56 or 168 <= x < 176)
            inside = 64 <= x < 160 and 40 <= y < 96
            if lamps:
                i = art.GOLD + (6 if v else 1) if v or k.near(x, y) else 0
            elif inside:
                hole = 72 <= x < 120 and 48 <= y < 88 or 128 <= x < 152 and 48 <= y < 88
                i = 0 if hole else art.GLASS + (2 if v else 1)
                if not hole and (y == 40 or x == 64):
                    i = art.GLASS
            elif v or k.near(x, y) > 5:
                if k.mixed(x, y):
                    i = METAL + 3 + (y >> 2 & 1)
                else:
                    i = METAL + (4 + k.lit(x, y) if v else 1)
            elif k.near(x, y):
                i = METAL
            line.append(i)
        out.append(line)
    return out


def logo():
    """The name from the menu, 64 x 24, at the place of its characters."""
    b, _ = place(0x63D3 + 5, pic.SET_TEXT, 8)
    cut = [line[64:128] for line in b[:24]]
    k = Look(cut)
    out = []
    for y in range(24):
        line = []
        for x in range(64):
            v = cut[y][x]
            if y < 17:
                i = YELLOW + min(7, y * 8 // 17) if v else art.RED + 2 if k.near(x, y) > 1 else 0
            else:
                i = SILVER + (y - 17 >> 1) if v else 0
            line.append(i)
        out.append(line)
    return out


# --- faces -----------------------------------------------------------------------------

FACES = [M[0xA606 + 5 * n] | M[0xA607 + 5 * n] << 8 for n in range(4)]
MOUTHS = [M[0xA608 + 5 * n] | M[0xA609 + 5 * n] << 8 for n in range(4)]


def face_bits(n, talks=False):
    b = [[M[FACES[n] + 6 * y + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(48)] for y in range(40)]
    if talks:
        for y in range(8):
            for x in range(16):
                b[24 + y][16 + x] = M[MOUTHS[n] + 2 * y + (x >> 3)] >> (7 - (x & 7)) & 1
    return b


def face(n, talks=False):
    """The original has the lines as ones. So a zero is what is light."""
    b = face_bits(n, talks)
    hair = [([x for x in range(48) if not line[x]] or [48])[0] for line in b], [([x for x in range(48) if not line[x]] or [-1])[-1] for line in b]
    back = [[0] * 48 for _ in range(40)]
    todo = [(x, y) for x in range(48) for y in (0, 39)] + [(x, y) for x in (0, 47) for y in range(40)]
    while todo:
        x, y = todo.pop()
        if 0 <= x < 48 and 0 <= y < 40 and b[y][x] and not back[y][x]:
            back[y][x] = 1
            todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    out = []
    for y in range(40):
        line = []
        for x in range(48):
            v = not b[y][x]
            light = (1 if x < 22 else 0 if x < 28 else -1)
            if back[y][x] and not (n == 2 and hair[0][y] < x < hair[1][y]):
                i = art.GLASS + (2 if (y & 3) else 1)
            elif n == 0:                        # Gwildor
                inner = ((x - 23.5) / 15.0) ** 2 + ((y - 18) / 12.0) ** 2 < 1
                eyes = 9 < y < 17 and (14 < x < 22 or 26 < x < 34)
                if y < 4:
                    i = art.WOOD + (5 if v else 2)
                elif eyes:
                    i = art.GLASS + 6 if not v else art.WOOD + 1
                else:
                    i = (FLESH if inner else HAIR) + (5 + light if v else 1 if inner else 0)
            elif n == 1:                        # He-Man
                skin = 15 < x < 32 and y > 10 and not (y < 13 and noise(x, 0) & 1)
                eyes = 13 < y < 19 and (16 <= x < 22 or 25 <= x < 31)
                if eyes:
                    i = (FLESH + 1 if y == 14 else art.GREY + 6 if x not in (19, 28) else art.GLASS + 2) if not v else FLESH + 3
                elif skin:
                    i = FLESH + (5 + light if v else 2)
                    if y > 26 and not v and 19 < x < 28:
                        i = art.RED + 4
                else:
                    i = art.GOLD + (5 + light - (1 if y > 24 else 0) if v else 2)
            elif n == 2:                        # Teela
                skin = v and 16 < x < 34 and y > 12 or 16 < x < 34 and 12 < y < 32 and 18 - (y - 12) * 0.1 < x < 33
                eyes = 11 < y < 19 and (17 <= x < 24 or 26 <= x < 33)
                if eyes:
                    i = (art.GREY + 6 if y < 17 and x not in (20, 29) else art.GLASS + 1) if not v else FLESH + (3 if y > 15 else 1)
                elif skin and v:
                    i = FLESH + 5 + light
                elif skin and 20 < x < 30:
                    i = art.RED + 5 if y > 25 else FLESH + 2
                elif v:
                    i = HAIR
                else:
                    wave = (x + (y >> 2)) % 5
                    i = HAIR + (4 if wave < 2 else 3 if wave < 4 else 2) + (1 if y < 10 and x < 24 else 0)
            else:                               # Skeletor
                skull = v and 12 < x < 34 and 2 < y < 31 or 13 < x < 33 and 9 < y < 29
                eyes = 10 < y < 18 and (13 < x < 22 or 24 < x < 33)
                if eyes:
                    i = art.RED + (6 if not v else 1)
                elif skull:
                    i = BONE + (5 + light - (1 if y > 22 else 0) if v else 1)
                elif v:
                    i = GLOW + 1
                else:
                    i = NIGHT + (4 if x + y < 26 else 3 if x < 30 else 2)
            line.append(i)
        out.append(line)
    return out


SCENES = [scrapyard, store, castle, screen]
ADDRESSES = [(0x63CE, pic.SET_TEXT, 0), (0x63C4, pic.SET_CITY, 8), (0x63BF, pic.SET_CITY, 0), (0x63C9, pic.SET_TEXT, 0)]

if __name__ == '__main__':
    from PIL import Image
    pal = palette()
    sheet = Image.new('RGB', (2 * W + 8, 2 * H + 130), (90, 90, 90))

    def put(x0, y0, lines):
        for y, line in enumerate(lines):
            for x, v in enumerate(line):
                sheet.putpixel((x0 + x, y0 + y), tuple(c * 255 // 7 for c in pal[v]))
    for i, f in enumerate(SCENES):
        put(i % 2 * (W + 4), i // 2 * (H + 4), f())
    for i in range(4):
        put(i * 52, 2 * H + 8, face(i))
        put(i * 52, 2 * H + 52, face(i, True))
    put(220, 2 * H + 10, logo())
    sheet.resize((sheet.width * 3, sheet.height * 3), 0).save(os.path.join(pic.memory.TOP, 'build', 'art', 'scenes.png'))
