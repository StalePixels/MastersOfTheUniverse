#!/usr/bin/env python3
"""Plays parts of the game on the Next with keys at random, and the same keys in the rules here.
The state after each pass must be equal.

    play.py [CASE ...]        cases 0 to 3, or all of them, two at a time
"""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', 'rules'))
import next as rig  # noqa: E402
import rules  # noqa: E402

CASES = [(1, None, None), (2, 1, 32), (3, 2, 35), (4, 3, 41)]       # seed, stage, street


def one(n):
    seed, stage, street = CASES[n]
    pairs = ['seed=%d' % seed] + ([] if stage is None else ['stage=%d' % stage, 'street=%d' % street])
    code, text, _, work = rig.run('rules', 58, pairs)
    first = re.search(r'first (\d+)', text)
    if code or not first:
        return 1, 'case %d: the run failed: %s' % (n, text[-300:])
    r = subprocess.run([os.path.join(rules.OUT, 'replay'), os.path.join(rules.OUT, 'memory.bin'), os.path.join(work, 'passes.bin'), str(int(first.group(1)) + 1)]
                       + ([] if stage is None else [str(stage), str(street)]), stdout=subprocess.PIPE, text=True)
    if int(re.search(r'(\d+) passes', r.stdout).group(1)) < 300:
        return 1, 'case %d: the game did not start: %s' % (n, r.stdout.strip())
    return r.returncode, 'case %d: %s\n  %s' % (n, text.strip(), r.stdout.strip())


def main():
    rules.build()
    subprocess.run(['cc', '-O2', '-std=gnu99', '-w', '-DHOST', '-I' + os.path.join(rules.TOP, 'src'), '-o', os.path.join(rules.OUT, 'replay'),
                    os.path.join(HERE, 'replay.c'), os.path.join(rules.TOP, 'src/rules/rules.c'), os.path.join(rules.TOP, 'src/game/state.c')],
                   check=True, stderr=subprocess.DEVNULL)
    with ThreadPoolExecutor(2) as pool:
        got = list(pool.map(one, [int(a) for a in sys.argv[1:]] or range(len(CASES))))
    print('\n'.join(t for _, t in got))
    return any(c for c, _ in got)


if __name__ == '__main__':
    sys.exit(main())
