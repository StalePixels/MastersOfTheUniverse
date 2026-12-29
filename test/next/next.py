#!/usr/bin/env python3
"""Runs the program on the emulated Next from NextZXOS, with a Lua probe.

    next.py PROBE [SECONDS] [key=value ...]

Variables of the shell: MOTU_HARNESS, the folder of pinesy-harness; MOTU_BUILD, debug or
release (release). The original is in original/. The pairs go to the probe in its table `opt`.
original=none leaves the original out. The run's folder is in build/test/runs/.
"""
import os
import shutil
import subprocess
import sys

NAME = 'MastersOfTheUniverse'
ORIGINAL = 'Masters Of The Universe - The Movie.dsk'
TOP = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))


def symbols(build):
    out = {}
    for line in open(os.path.join(TOP, 'build', build, 'tmp', NAME + '.map')):
        part = line.split()
        if len(part) > 3 and part[1] == '=' and part[2][0] == '$':
            name = part[0]
            name = name[1:] if name[0] == '_' else name.replace('_c__', '.', 1)
            out[name] = int(part[2][1:], 16)
    return out


def run(probe, seconds, pairs):
    harness = os.environ.get('MOTU_HARNESS')
    if not harness:
        sys.exit('MOTU_HARNESS is missing: the folder of pinesy-harness')
    build = os.environ.get('MOTU_BUILD', 'release')
    tag = probe + ''.join('-' + a.replace('=', '').replace(':', '').replace(',', '')[:12] for a in pairs)
    work = os.path.join(TOP, 'build', 'test', 'work', tag)
    os.makedirs(work, exist_ok=True)
    disk = os.path.join(work, 'orig.dsk')
    shutil.copy(os.path.join(TOP, 'original', ORIGINAL), disk)
    with open(os.path.join(work, 'probe.lua'), 'w') as f:
        f.write('local pinesy = ...\nlocal sym = {\n')
        f.writelines(' ["%s"] = 0x%X,\n' % s for s in symbols(build).items() if s[0][0].isalpha())
        f.write('}\nlocal opt = {%s}\nlocal out = "%s/"\n' % (', '.join('%s = "%s"' % tuple(a.split('=')) for a in pairs), work))
        f.write(open(os.path.join(TOP, 'test', 'next', 'common.lua')).read())
        f.write(open(os.path.join(TOP, 'test', 'next', probe + '.lua')).read())
    scn = os.path.join(work, tag + '.scn')
    with open(scn, 'w') as f:
        f.write('put %s/build/%s/%s.nex /motu/motu.nex\n' % (TOP, build, NAME))
        f.write('no-network\nautostart .cd "/motu"\n')
        if 'original=none' not in pairs:
            f.write('put %s /motu/orig.dsk\nautostart MOVE "orig.dsk" TO "%s"\n' % (disk, ORIGINAL))
        f.write('autostart .nexload motu.nex\nseconds %s\n' % seconds)
    env = dict(os.environ, PINESY_HARNESS_PROBE=os.path.join(work, 'probe.lua'),
               PINESY_HARNESS_RUNS=os.path.join(TOP, 'build', 'test', 'runs'))
    env.setdefault('PINESY_HARNESS_IMAGES', os.path.join(TOP, 'build', 'test', 'images'))
    r = subprocess.run([os.path.join(harness, 'run.py'), scn], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    folder = [line.split(None, 2)[2] for line in r.stdout.split('\n') if line.startswith('run dir')]
    if not folder:
        return r.returncode or 1, r.stdout, None, work
    log = open(os.path.join(folder[0], 'mame.log')).read()
    return r.returncode, '\n'.join(line for line in log.split('\n') if line.startswith('probe:')), folder[0], work


if __name__ == '__main__':
    code, text, folder, work = run(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 and '=' not in sys.argv[2] else '40', [a for a in sys.argv[2:] if '=' in a])
    print(text)
    print('run', folder)
    sys.exit(code)
