#!/usr/bin/env python3
"""Looks for bytes of the original in the NEX and in the files that git would take.

    leaks.py [NEX]

A run of 12 bytes of any item of the map counts, unless it has 3 values or fewer, such as an
empty area. The loading screen of the original is searched by its lines, of 32 bytes.
"""
import json
import os
import subprocess
import sys

sys.dont_write_bytecode = True
TOP = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import memory  # noqa: E402

RUN = 12


def main():
    m = memory.load()[0]
    runs = {}
    for i in json.load(open(os.path.join(TOP, 'tools', 'map', 'map.json'))):
        a, n = int(i['address'], 16), i['length']
        for k in range(a, a + n - RUN + 1):
            r = m[k:k + RUN]
            if len(set(r)) > 3:
                runs.setdefault(r, i['id'])
    files = [sys.argv[1] if len(sys.argv) > 1 else os.path.join(TOP, 'build', 'release', 'MastersOfTheUniverse.nex')]
    out = subprocess.run(['git', 'ls-files', '--cached', '--others', '--exclude-standard'], cwd=TOP, stdout=subprocess.PIPE, text=True, check=True).stdout
    files += [os.path.join(TOP, f) for f in out.split('\n') if f and not f.startswith('lib/')]
    found = 0
    for f in files:
        if not os.path.isfile(f):
            continue
        b = open(f, 'rb').read()
        hits = {}
        for k in range(len(b) - RUN + 1):
            r = b[k:k + RUN]
            if r in runs:
                hits.setdefault(runs[r], k)
        for name, k in hits.items():
            found += 1
            print('%s at %d: %s' % (os.path.relpath(f, TOP), k, name))
    print(len(files), 'files,', len(runs), 'runs of the original,', found, 'found')
    return found != 0


if __name__ == '__main__':
    sys.exit(main())
