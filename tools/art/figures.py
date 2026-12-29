"""Paints everything that moves: 4-bit pictures, 0 is nothing and 1 the outline.

The shape and the lines are the original's. Each part of a body has a material here, by the
place in the picture, and a material has 3 shades: light, middle, dark. The light comes from
the top left.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'map'))
import shapes  # noqa: E402

# Colours have 3 bits for each of red, green and blue. In each palette: nothing, the outline,
# 3 of A, 3 of B, 3 of C, 2 of D, 2 of E, and one light.
PALETTES = {
    'hero': [(0, 0, 0), (0, 0, 1), (7, 6, 2), (7, 5, 0), (4, 2, 0), (7, 5, 4), (6, 4, 2), (3, 1, 1), (7, 1, 1), (5, 0, 1), (2, 0, 1),
             (5, 3, 1), (2, 1, 0), (6, 6, 7), (3, 3, 4), (7, 7, 7)],
    'soldier': [(0, 0, 0), (0, 0, 1), (5, 6, 7), (3, 4, 5), (1, 2, 3), (4, 4, 4), (2, 2, 3), (1, 1, 2), (7, 2, 1), (5, 0, 0), (2, 0, 0),
                (6, 5, 1), (3, 2, 0), (4, 5, 6), (2, 2, 4), (7, 7, 6)],
    'fire': [(0, 0, 0), (2, 0, 0), (7, 7, 5), (7, 6, 1), (6, 3, 0), (7, 4, 0), (5, 1, 0), (3, 0, 0), (5, 7, 7), (2, 5, 7), (0, 2, 5),
             (5, 4, 4), (2, 2, 2), (4, 7, 7), (1, 3, 6), (7, 7, 7)],
    'metal': [(0, 0, 0), (0, 0, 1), (7, 7, 7), (4, 5, 6), (2, 2, 4), (7, 6, 2), (5, 4, 0), (3, 1, 0), (7, 2, 1), (5, 0, 0), (2, 0, 1),
              (3, 7, 7), (0, 4, 6), (5, 7, 2), (1, 4, 1), (7, 7, 5)],
    'lizard': [(0, 0, 0), (0, 1, 0), (6, 7, 2), (3, 5, 1), (1, 2, 1), (7, 5, 2), (5, 3, 1), (2, 1, 0), (6, 2, 6), (4, 1, 4), (2, 0, 2),
               (5, 5, 5), (2, 2, 3), (7, 4, 1), (4, 1, 0), (7, 7, 4)],
    'rival1': [(0, 0, 0), (1, 0, 0), (7, 4, 1), (5, 2, 0), (2, 1, 0), (6, 4, 2), (5, 2, 1), (2, 1, 1), (6, 1, 2), (4, 0, 1), (1, 0, 1),
               (4, 2, 1), (2, 1, 0), (5, 5, 6), (2, 2, 3), (7, 7, 5)],
    'rival2': [(0, 0, 0), (0, 0, 1), (7, 5, 4), (5, 3, 2), (3, 1, 1), (7, 5, 3), (5, 3, 2), (3, 1, 1), (3, 5, 6), (1, 3, 4), (0, 1, 2),
               (4, 3, 2), (2, 1, 1), (6, 6, 7), (3, 3, 4), (7, 7, 7)],
    'skeletor': [(0, 0, 0), (1, 0, 1), (7, 7, 3), (6, 5, 0), (3, 2, 0), (7, 7, 6), (5, 5, 4), (2, 2, 2), (5, 2, 7), (3, 0, 5), (1, 0, 2),
                 (4, 2, 0), (2, 1, 0), (3, 7, 7), (1, 4, 5), (7, 7, 7)],
}
SLOTS = ['hero', 'soldier', 'fire', 'metal', 'lizard', 'rival1', 'rival2', 'skeletor']
A, B, C, D, E = (2, 3, 4), (5, 6, 7), (8, 9, 10), (11, 11, 12), (13, 13, 14)
HAIR, SKIN, CAPE, LEATHER, STEEL = A, B, C, D, E

# These have a white line around them in the original, for a screen of one colour. Here it is
# the outline, and the black line inside it is the dark shade of what it is around.
WHITE_LINE = {'hero', 'soldier', 'disk', 'flyer', 'saucer', 'burst'}


def hero(k, x, y):
    way, step = k // 3, k % 3
    low = {0: 12, 1: 13, 2: 12, 3: 14, 4: 13, 5: 14, 6: 12, 7: 13}[way]
    foot = {0: 15, 1: 16, 2: 17, 3: 18, 4: 15, 5: 18, 6: 17, 7: 16}[way] + (1 if step and way in (0, 4) else 0)
    if way in (0, 1, 7):                    # from behind
        if y < 7:
            return HAIR
        if y < low:
            if (x < 4 or x > 11) and way == 0 or way == 1 and x > 12 or way == 7 and x < 3:
                return SKIN
            return CAPE
    elif way in (2, 6):
        s = x if way == 2 else 15 - x
        if y < 8:
            return SKIN if y > 3 and s + (y < 5) > 8 else HAIR
        if y < low:
            return CAPE if s < 6 else SKIN if s > 9 else LEATHER
    else:
        s = x if way in (3, 4) else 15 - x
        if y < 8:
            if way == 4:
                return SKIN if 3 < x < 12 and y > 3 else HAIR if 2 < x < 13 else CAPE
            return SKIN if y > 3 and 5 < s < 13 else HAIR if 3 < s < 13 else CAPE
        if y < low:
            if s < 4 or s > 12:
                return SKIN
            return STEEL if y == 9 or 6 < s < 10 and y < 11 else LEATHER
    if y < low + 1:
        return LEATHER
    return LEATHER if y >= foot else SKIN


def soldier(k, x, y):
    if y < 6:
        return A
    if y < 8:
        return C if 4 < x < 12 else A       # the light of the eyes
    if y < 10 and k in (0, 3):
        return D
    if y < 13:
        return D if k in (1, 2) and 5 < x < 11 and y == 10 else E
    return B if y < 18 else A


def disk(k, x, y):
    if y >= 17:
        return A
    if k == 0:
        return hero(0, x, y) if y < 12 else C if y < 13 else SKIN
    return hero(12, x, y) if y < 12 else SKIN


def flyer(k, x, y):
    if y >= 17:
        return C
    if k == 0:
        return A if y < 9 else E if y < 12 else B
    if 3 < y < 8 and 5 < x < 11:
        return C
    return A if y < 9 else E if y < 12 else B


def saucer(k, x, y):
    r = (x - 7.5) ** 2 + (y - (11 if k == 0 else 11)) ** 2
    if r < 8:
        return C
    return A if y < 14 else B


def runner(k, x, y):
    if y < 7:
        return A
    if y < 13:
        return C if 5 < x < 10 else A
    return B if y < 20 else D


def shooter(k, x, y):
    if y < 6:
        return A
    if k == 1 and x < 6 and y > 7:
        return E                            # the shot goes off
    return C if y < 10 and 4 < x < 10 else A if y < 12 else B


def fighter(k, x, y):
    if y < 10:
        faces = [(9, 5), (9, 5), (11, 5), (11, 5), (10, 4), (6, 3), (9, 5)]
        fx, fy = faces[k]
        return SKIN if x >= fx and y >= fy else HAIR
    if y < 13:
        return CAPE if x < 5 else STEEL if y < 12 else LEATHER
    if y > 18:
        return LEATHER
    if k in (2, 3) and x > 18:
        return LEATHER                      # the band at his hand
    if k in (0, 4, 5, 6) and x > 9 and y < 15:
        return LEATHER
    return SKIN


def fighter_legs(k, x, y):
    if y < 2:
        return LEATHER
    if k == 5 and x > 12:
        return SKIN if y < 7 else STEEL if y < 11 else LEATHER
    if k == 6 and x > 6 and y < 9:
        return SKIN if x < 15 else LEATHER
    return SKIN if y < 10 else STEEL if y < 13 else LEATHER


def rival1(k, x, y):
    if y < 11:
        dx = 0 if k in (0, 1, 2) else -1
        if k == 4:
            return B if 4 < y < 9 and x < 15 else A
        return B if 4 < y < 10 and x < 14 + dx else A
    if x > 19 - (k in (2, 3)) * 1:
        return C
    if k in (1, 2, 3) and x < 8:
        return D
    if k == 0 and x < 14:
        return C
    return B if y < 19 else D


def rival2(k, x, y):
    if y < 9 and x + y < 25:
        return E if y in (4, 5) and x < 13 else B
    if y < 13:
        return C
    if k in (1, 2) and x < 8:
        return C
    if k in (0, 3) and x < 15:
        return D
    return B if y < 19 else D


def rival_legs(k, x, y):
    if y < 2:
        return D
    if k == 4 and x < 12:
        return C if y < 8 else E if y < 11 else D
    if k == 5 and y < 9:
        return C if x > 8 else D
    return C if y < 10 else E if y < 13 else D


def skeletor(k, x, y):
    if x < 5:
        return E if y < 11 else A
    if 9 < y < 18 and x < 12:
        return B
    if y < 17 or x < 9:
        return A
    if y < 22:
        return A
    return C if x > 16 or y > 33 else A


def skeletor_legs(k, x, y):
    return A if x < 5 else C if y < 9 else A


def missile(k, x, y):
    return (A if k == 0 else B)


def burst(k, x, y):
    if k < 3:
        return C                            # a star
    r = (x - 7.5) ** 2 + (y - 11.5) ** 2
    return A if r < 12 else B


def one(material):
    return lambda k, x, y: material


PARTS = {
    'hero': ('hero', hero), 'soldier': ('soldier', soldier), 'burst': ('fire', burst), 'saucer': ('metal', saucer),
    'sword': ('metal', lambda k, x, y: B if x < 7 else D), 'runner': ('lizard', runner), 'shooter': ('lizard', shooter),
    'sight': ('metal', one(E)), 'disk': ('hero', disk), 'flyer': ('soldier', flyer),
    'fighter': ('hero', fighter), 'fighter-legs': ('hero', fighter_legs), 'fighter-fist': ('hero', one(SKIN)),
    'rival1': ('rival1', rival1), 'rival2': ('rival2', rival2), 'rival-legs': ('rival1', rival_legs), 'rival-fist': ('rival1', one(B)),
    'skeletor': ('skeletor', skeletor), 'skeletor-legs': ('skeletor', skeletor_legs), 'missile': ('fire', missile),
}


def paint(group, k):
    """Lines of pixels, 0 to 15."""
    wide, high, at = shapes.GROUPS[group]
    p = shapes.picture(at[k], wide, high)
    w = wide * 8
    part = PARTS[group][1]
    get = lambda x, y: p[y][x] if 0 <= x < w and 0 <= y < high else 0
    out = []
    for y in range(high):
        line = []
        for x in range(w):
            v = p[y][x]
            if not v:
                line.append(0)
                continue
            m = part(k, x, y)
            near = [get(x + a, y + b) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))]
            around = near + [get(x + a, y + b) for a, b in ((1, 1), (-1, 1), (1, -1), (-1, -1))]
            if group == 'sight':            # a bright ring, seen on any wall
                line.append(13 if v == 1 else 15 if 4 < x < 11 and 4 < y < 11 else 1)
                continue
            if group in WHITE_LINE and v == 2 and 0 in around:
                line.append(1 if group != 'burst' else m[2] if k > 2 else m[1])
                continue
            if v == 1:
                mixed = near.count(2) >= 3
                line.append(m[1] if mixed else m[2] if group in WHITE_LINE else 1)
                continue
            if near.count(1) >= 3:
                line.append(m[1])           # the original's mix of dark and light
            elif get(x + 1, y) == 2 and get(x, y + 1) == 2:
                line.append(m[0])
            else:
                line.append(m[1])
        out.append(line)
    return out


if __name__ == '__main__':
    from PIL import Image, ImageDraw
    z, cols = 5, 12
    todo = [(g, k) for g in shapes.GROUPS for k in range(len(shapes.GROUPS[g][2]))]
    todo = [t for t in todo if not sys.argv[1:] or t[0] in sys.argv[1:]]
    ch = max(shapes.GROUPS[g][1] for g, _ in todo) * z + 14
    sheet = Image.new('RGB', (cols * 128, (len(todo) + cols - 1) // cols * ch), (60, 60, 72))
    d = ImageDraw.Draw(sheet)
    for i, (g, k) in enumerate(todo):
        x0, y0 = i % cols * 128, i // cols * ch
        pal = PALETTES[PARTS[g][0]]
        if g in ('rival-legs', 'rival-fist'):
            pal = PALETTES['rival2' if k % 2 else 'rival1']
        d.text((x0, y0), '%s %d' % (g, k), fill=(255, 255, 255))
        for y, line in enumerate(paint(g, k)):
            for x, v in enumerate(line):
                if v:
                    d.rectangle((x0 + x * z, y0 + 12 + y * z, x0 + x * z + z - 1, y0 + 12 + y * z + z - 1),
                                fill=tuple(c * 255 // 7 for c in pal[v]))
    os.makedirs(os.path.join(shapes.memory.TOP, 'build', 'art'), exist_ok=True)
    sheet.save(os.path.join(shapes.memory.TOP, 'build', 'art', 'figures.png'))
