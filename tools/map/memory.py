"""The memory of the original as its disk loader leaves it, with the place in the disk image
of every byte.

The loader reads tracks 1 to 12, the 8 sectors of each in the order of their ids, to 0x4000
and up. Nothing is packed or changed.
"""
import os

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
DISK = os.path.join(TOP, 'original', 'Masters Of The Universe - The Movie.dsk')


def sectors(disk):
    """(offset in the file, length) of each sector that the loader reads, in its order."""
    out, at = [], 0x1400
    for track in range(1, 13):
        head = disk[at:at + 256]
        assert head[:10] == b'Track-Info' and head[0x10] == track
        out += [(at + 256 + 512 * n, 512) for _, n in sorted((head[0x1A + 8 * n], n) for n in range(head[0x15]))]
        at += 256 + 512 * head[0x15]
    return out


def load(name=DISK):
    """(64K of memory, the offset in the file of each byte or -1)"""
    disk = open(name, 'rb').read()
    data, place, at = bytearray(65536), [-1] * 65536, 0x4000
    for off, n in sectors(disk):
        data[at:at + n] = disk[off:off + n]
        place[at:at + n] = range(off, off + n)
        at += n
    return bytes(data), place


def pieces(first, n, place):
    """The pieces in the file, as [offset, length], of n bytes from an address."""
    out = []
    for a in range(first, first + n):
        if out and out[-1][0] + out[-1][1] == place[a]:
            out[-1][1] += 1
        else:
            out.append([place[a], 1])
    return out
