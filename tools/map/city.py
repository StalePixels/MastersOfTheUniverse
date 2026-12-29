"""The original's streets and places: which blocks they are made of, and their pixels.

A place is a list of rows. A row is 6 blocks of 32 x 32 pixels, a block is 4 x 4 characters,
column by column, and a character is 8 bytes of a set of 256. 0 is empty.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import memory  # noqa: E402

M = memory.load()[0]
STREETS = 46
LAST_ROW = 0x63BF               # the first row list that is not a street
SET_CITY, SET_TEXT = 0xE600, 0xDE00

# What a street changes in the set of characters before it is drawn: two ranges change
# places. The list is from the code at 0xD1C9: address, address, length.
SWAPS = {
    0: [], 1: [(0xE9B8, 0xEA30, 0x78)], 2: [(0xE650, 0xE6D8, 0x18)],
    3: [(0xE650, 0xE6D8, 0x18), (0xE668, 0xE780, 0x18)], 4: [(0xE668, 0xE798, 0x18)],
    5: [(0xE668, 0xE7B0, 0x18)], 6: [(0xE650, 0xE6D8, 0x18), (0xE608, 0xE690, 0x48)],
    7: [(0xE650, 0xE7B0, 0x18), (0xE9B8, 0xEA30, 0x78)],
}


def word(a):
    return M[a] | M[a + 1] << 8


def street(n):
    """(address of its rows, how many, its swap, its colour as an attribute)"""
    first = word(0xD348 + 2 * n)
    starts = sorted({word(0xD348 + 2 * k) for k in range(STREETS)} | {LAST_ROW})
    end = min(a for a in starts if a > first)
    return first, end - first, M[0xD31A + n], M[0xD290 + n]


def characters(swap=0):
    """The 64K with the characters of that swap in place."""
    m = bytearray(M)
    for a, b, n in SWAPS[swap]:
        m[a:a + n], m[b:b + n] = m[b:b + n], m[a:a + n]
    return m


def row(n):
    """The 6 blocks of a row."""
    return M[0x7400 + 8 * n:0x7400 + 8 * n + 6]


def cells(block):
    """[row][column] of the characters of a block."""
    c = M[0x6400 + 16 * block:0x6410 + 16 * block]
    return [[c[4 * x + y] for x in range(4)] for y in range(4)]


def bits(block, chars, base):
    """32 rows of 32 pixels, 0 or 1."""
    out = [[0] * 32 for _ in range(32)]
    for y, line in enumerate(cells(block)):
        for x, c in enumerate(line):
            if c:
                for r in range(8):
                    v = chars[base + 8 * c + r]
                    for k in range(8):
                        out[8 * y + r][8 * x + k] = v >> (7 - k) & 1
    return out


def used():
    """{(block, swap)} of all streets, as swap 0 when the swap changes nothing in it."""
    out = set()
    sets = {s: characters(s) for s in SWAPS}
    for n in range(STREETS):
        first, rows, swap, _ = street(n)
        for a in range(first, first + rows):
            for b in row(M[a]):
                same = bits(b, sets[swap], SET_CITY) == bits(b, sets[0], SET_CITY)
                out.add((b, 0 if same else swap))
    return out


if __name__ == '__main__':
    u = used()
    print(len({b for b, _ in u}), 'blocks,', len(u), 'with their changes')
    px = {}
    for b, s in sorted(u):
        px.setdefault(str(bits(b, characters(s), SET_CITY)), []).append((b, s))
    print(len(px), 'different ones', sorted(b for b, s in u if s))
