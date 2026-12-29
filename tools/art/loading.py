#!/usr/bin/env python3
"""Paints the loading screen to art/loading/screen.png: the panel, and He-Man before Skeletor.

    python3 tools/art/loading.py
    tools/masks.py palette loading art/loading/screen.png
    tools/masks.py make loading
"""
import math
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import panel  # noqa: E402
import scenes  # noqa: E402
from streets import noise  # noqa: E402

TOP = panel.memory.TOP
SKIN, HAIR, HIDE, CLOAK, SKY, SKULL, IRON, NAME = 100, 108, 116, 124, 132, 140, 148, 156
RAMPS = {
    SKIN: [(1, 0, 0), (2, 1, 0), (3, 1, 1), (4, 2, 1), (5, 3, 2), (6, 4, 2), (7, 5, 3), (7, 6, 4)],
    HAIR: [(2, 1, 0), (3, 2, 0), (4, 3, 0), (5, 4, 0), (6, 5, 0), (7, 6, 1), (7, 7, 2), (7, 7, 5)],
    HIDE: [(1, 0, 0), (2, 0, 0), (2, 1, 0), (3, 1, 0), (3, 2, 1), (4, 3, 1), (5, 4, 2), (6, 5, 3)],
    CLOAK: [(0, 0, 0), (1, 0, 1), (1, 0, 2), (2, 0, 2), (2, 0, 3), (3, 1, 4), (4, 2, 5), (5, 3, 6)],
    SKY: [(0, 0, 1), (0, 0, 2), (0, 1, 2), (0, 1, 3), (1, 2, 4), (2, 3, 5), (3, 4, 6), (5, 6, 7)],
    SKULL: [(1, 1, 1), (2, 2, 1), (3, 3, 2), (4, 4, 3), (5, 5, 4), (6, 6, 5), (7, 7, 5), (7, 7, 7)],
    IRON: [(1, 1, 2), (2, 2, 3), (3, 3, 4), (4, 4, 5), (5, 5, 6), (6, 6, 7), (7, 7, 7), (6, 1, 0)],
    NAME: scenes.FONTS[scenes.YELLOW],
}

# Outlines in the picture, 7 times as large and 80 pixels from the left of the screen.
MANE = [(545, 215), (590, 165), (650, 155), (705, 172), (750, 215), (772, 290), (780, 400), (745, 445), (640, 450), (595, 445), (540, 410)]
BODY = [(560, 400), (500, 410), (440, 455), (418, 490), (428, 560), (440, 600), (415, 690), (375, 740), (352, 830), (335, 877), (355, 877), (400, 830),
        (450, 750), (478, 690), (485, 850), (530, 870), (660, 885), (770, 888), (800, 877), (850, 877), (862, 830), (848, 750), (850, 640),
        (895, 560), (850, 490), (760, 445)]
CAPE = [(850, 480), (895, 550), (912, 690), (948, 800), (945, 888), (850, 888), (850, 640)]
CLOTH = [(320, 110), (345, 90), (378, 76), (435, 88), (505, 130), (538, 160), (560, 220), (780, 280), (870, 292), (975, 310), (1105, 335), (1100, 355),
         (1088, 410), (1075, 520), (1060, 660), (1030, 800), (1010, 1064), (100, 1064), (100, 700), (120, 630), (145, 530), (158, 400), (180, 340),
         (130, 295), (128, 250), (240, 290), (275, 282), (298, 250), (300, 180)]
SKULL_AT = [(338, 186), (355, 140), (370, 132), (420, 145), (442, 172), (442, 215), (425, 250), (385, 282), (368, 250), (355, 215)]
# His face is nearly all shadow in the original. This one is ours, 15 x 25: skin a to g from
# dark to light, w and b the eyes, . what is there already.
FACE = '''
....fff.ee.....
..ffgffffeed...
.fgggffffeedd..
.fgggggfffeed..
ffgggggfffeedd.
fccccgffcccced.
gcbbccgfcbbbcd.
gfwbwfgecwbwcd.
gffffggedeeedc.
gggffggeceeedc.
gggfgggeceeedc.
gggfggfecdeedc.
ggffgffdbceddc.
fgffcfdcacdddc.
fggffddcceddcc.
.fgfffeeeddcc..
.ffffbbbbbccc..
.fffeddddcccb..
..fffeccccdcb..
..ffffeeeddcb..
...fffeeddcb...
....ffeedcb....
.....feddc.....
......ccb......
'''.strip().split('\n')
STRAPS = [(530, 520), (600, 545), (640, 545), (580, 620), (590, 665), (660, 665), (770, 600), (760, 690), (640, 760), (620, 840), (615, 760),
          (530, 670), (500, 660)]


def inside(poly, x, y):
    x, y, hit = (x - 80) * 7 + 3, y * 7 + 3, False
    for (ax, ay), (bx, by) in zip(poly, poly[1:] + poly[:1]):
        if (ay > y) != (by > y) and x < (bx - ax) * (y - ay) / (by - ay) + ax:
            hit = not hit
    return hit


def face(x, y):
    x, y = x - 171, y - 38
    if not (0 <= x < 15 and 0 <= y < len(FACE)):
        return None
    c = FACE[y][x]
    if c == '.':
        return None
    return {'w': IRON + 6}.get(c, SKIN + 'abcdefg'.find(c))


def near(x, y, r=1):
    return sum(panel.screen(min(255, max(0, x + a)), min(191, max(0, y + b))) for a in range(-r, r + 1) for b in range(-r, r + 1))


def sky(x, y):
    d = math.hypot((x - 136) / 1.3, y - 36)
    n = (x * 7919 + y * 104729 + x * y * 31) % 1013
    if n < 4 and d > 40:
        return IRON + 6
    return SKY + scenes.steps(max(0.0, 5.6 - d / 17.0) + (0.6 if noise(x >> 2, y >> 1) > 200 else 0), x, y)


def paint(x, y):
    v = panel.screen(x, y)
    if x < 64 or y >= 152:
        p = panel.palette_of(x >> 3, y >> 3)
        if p == panel.TEXT and v and (56 <= x < 120 or x >= 152):
            return p * 16 + (3 + min(4, (y - 160) // 2) if y < 168 else 8 + min(4, (y - 168) // 2))
        return p * 16 + panel.pixel(x, y)
    if 126 <= x < 194 and 127 <= y < 145:
        return NAME + min(7, (y - 128) // 2) if v else HIDE + 1 if near(x, y) > 1 or 128 < x < 191 and 129 < y < 143 and near(x, y, 2) > 3 else CLOAK + 1
    if y >= 145 and 132 <= x < 190:
        return IRON + max(3, 6 - (y - 145) // 2) if v else CLOAK + 1
    light = near(x, y)
    f = face(x, y)
    if f is not None:
        return f
    if inside(MANE, x, y):
        if v:
            return HAIR + (7 if noise((x + y // 3) >> 1, y >> 3, 2) > 190 and y < 52 else 5 if light < 7 else 6 if x < 172 else 5)
        return HAIR + (2 if light > 4 else 1)
    if inside(BODY, x, y):
        strap = inside(STRAPS, x, y)
        if v:
            if strap and light < 7:
                return IRON + 5 if light > 4 else HIDE + 6
            shade = 5 + (1 if light > 7 else 0) - (1 if panel.M[0x5800 + (y >> 3) * 32 + (x >> 3)] & 64 == 0 and x > 160 else 0)
            left = panel.screen(x - 2, y)
            return SKIN + (shade + (1 if not left else 0) if shade < 7 else 7)
        return HIDE + (3 if light > 3 else 2 if light else 1) if strap else SKIN + (2 if light > 4 else 1 if light else 0)
    if inside(CAPE, x, y):
        return IRON + 7 if v else HIDE + (1 if (x * 3 + y) % 17 > 5 else 0)
    if inside(SKULL_AT, x, y):
        if v:
            return SKULL + (7 if light > 7 else 6 if x < 135 else 4)
        eye = 25 <= y <= 27
        return IRON + 7 if eye and x in (131, 132, 138, 139) else SKULL + (1 if light > 2 else 0)
    if v and y < 15 and x < 118:
        return IRON + (5 if not panel.screen(x - 1, y) or not panel.screen(x, y - 1) else 3)
    if inside(CLOTH, x, y):
        fold = math.sin((x - 130) / (3.0 + y / 26.0)) + math.sin((x + y) / 23.0)
        n = 1 + (1 if fold > 0.3 else 0) + (1 if fold > 1.2 else 0)
        edge = not inside(CLOTH, x - 1, y) or not inside(CLOTH, x, y - 1) or not inside(CLOTH, x + 1, y)
        return CLOAK + (6 if v and light > 1 else 5 if edge else 4 if v and light > 1 else n)
    return SKY + 6 if v and light > 1 else sky(x, y)


def main():
    pal = [(0, 0, 0)] * 256
    for p in (panel.FRAME, panel.SWORD, panel.STAFF, panel.TEXT, panel.CLOCK, panel.FACE):
        pal[16 * p:16 * p + 16] = panel.PALETTES[p]
    for base, ramp in RAMPS.items():
        pal[base:base + 8] = ramp
    im = Image.new('P', (256, 192))
    im.putpalette([v * 255 // 7 for c in pal for v in c])
    im.putdata([paint(x, y) for y in range(192) for x in range(256)])
    os.makedirs(os.path.join(TOP, 'art', 'loading'), exist_ok=True)
    im.save(os.path.join(TOP, 'art', 'loading', 'screen.png'))
    os.makedirs(os.path.join(TOP, 'build', 'art'), exist_ok=True)
    im.convert('RGB').resize((1024, 768), 0).save(os.path.join(TOP, 'build', 'art', 'loading.png'))


if __name__ == '__main__':
    main()
