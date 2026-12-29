"""The original's things: their pictures, each with a mask.

A picture is lines of words for the stack: 16 pixels wide it has right and left byte of the
mask, then right and left byte of the pixels. 24 wide it has those of the right and the
middle in that way, and then mask and pixels of the left.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import memory  # noqa: E402

M = memory.load()[0]


def run(first, n, step):
    return [first + step * k for k in range(n)]


# group: (width in bytes, height, addresses). The groups that a scene has at the same time are
# loaded together.
GROUPS = {
    'hero': (2, 24, run(0x96FA, 24, 0x60)),
    'soldier': (2, 24, run(0x7EA0, 4, 0x60)),
    'burst': (2, 24, run(0x7C00, 7, 0x60)),
    'saucer': (2, 24, run(0x9FFA, 2, 0x60)),
    'sword': (2, 8, [0xA0BA]),
    'runner': (2, 24, run(0x80E0, 3, 0x60)),
    'shooter': (2, 16, [0x8060, 0x80A0]),
    'sight': (2, 16, [0x8020]),
    'disk': (2, 24, [0x8200, 0x8260]),
    'flyer': (2, 24, [0x82C0, 0x8320]),
    'fighter': (3, 21, [0x8578, 0x85F6, 0x8674, 0x86F2, 0x87EE, 0x886C, 0x89E6]),
    'fighter-legs': (3, 21, [0x8380, 0x83FE, 0x847C, 0x84FA, 0x8770, 0x88EA, 0x8968]),
    'fighter-fist': (2, 16, [0x8A64, 0x8AA4, 0x8AE4]),
    'rival1': (3, 21, [0x908E, 0x910C, 0x918A, 0x9208, 0x9286]),
    'rival2': (3, 21, [0x8B24, 0x8E96, 0x8F14, 0x9010]),
    'rival-legs': (3, 21, [0x8BA2, 0x8C20, 0x8C9E, 0x8D1C, 0x8D9A, 0x8E18, 0x8F92]),
    'rival-fist': (2, 16, [0x957A, 0x95BA, 0x95FA, 0x963A]),
    'skeletor': (3, 42, [0x9304]),
    'skeletor-legs': (3, 16, [0x9400, 0x947E, 0x94FC]),
    'missile': (2, 10, [0x967A, 0x96BA]),
}


def picture(at, wide, high, m=M):
    """high rows of 8 * wide pixels: 0 nothing, 1 dark, 2 light."""
    out = []
    for y in range(high):
        b = m[at + 2 * wide * y:at + 2 * wide * (y + 1)]
        if wide == 2:
            keep, ink = (b[1], b[0]), (b[3], b[2])
        else:
            keep, ink = (b[4], b[1], b[0]), (b[5], b[3], b[2])
        out.append([2 if ink[x >> 3] >> (7 - (x & 7)) & 1 else 0 if keep[x >> 3] >> (7 - (x & 7)) & 1 else 1
                    for x in range(8 * wide)])
    return out
