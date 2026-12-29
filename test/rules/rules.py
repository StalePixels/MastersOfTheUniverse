#!/usr/bin/env python3
"""The rules of src/rules beside the original's own code, on this computer.

    rules.py [PASSES [SEEDS]]
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, '..', '..'))
OUT = os.path.join(TOP, 'build', 'test')
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import memory  # noqa: E402


def build():
    os.makedirs(OUT, exist_ok=True)
    name, exe = os.path.join(OUT, 'memory.bin'), os.path.join(OUT, 'compare')
    with open(name, 'wb') as f:
        f.write(memory.load()[0])
    subprocess.run(['cc', '-O2', '-std=gnu99', '-w', '-DHOST', '-I' + os.path.join(TOP, 'src'), '-o', exe, os.path.join(HERE, 'compare.c'),
                    os.path.join(TOP, 'src/rules/rules.c'), os.path.join(TOP, 'src/game/state.c')], check=True, stderr=subprocess.DEVNULL)
    return name, exe


def main():
    passes = sys.argv[1] if len(sys.argv) > 1 else '10000'
    seeds = int(sys.argv[2]) if len(sys.argv) > 2 else 4
    name, exe = build()
    todo = [(s, c) for c in range(6) for s in range(1, seeds + 1)]
    with ThreadPoolExecutor(6) as pool:
        got = list(pool.map(lambda t: subprocess.run([exe, name, str(t[0]), passes, str(t[1])], stdout=subprocess.PIPE, text=True), todo))
    for (s, c), r in zip(todo, got):
        print('seed %d:' % s, r.stdout.strip())
    return any(r.returncode for r in got)


if __name__ == '__main__':
    sys.exit(main())
