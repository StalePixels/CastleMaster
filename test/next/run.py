#!/usr/bin/env python3
"""Runs a scenario of this folder on an emulated Next.

    test/next/run.py NAME [KEY=VALUE ...]

NAME.scn has the lines for pinesy-harness and NAME.lua reads the program. A
KEY=VALUE goes to the Lua script as CM_KEY. $CM_HARNESS is the folder of the
harness. $CM_BUILD is release or debug. $CM_FILES is another folder with
CastleMaster.nex, CastleMaster.map and the disk image, for a computer that has
no copy of this project. The exit code is that of the harness: not 0 when a
check of the Lua script is not as it should be.
"""
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
DISK = 'Castle Master.dsk'


def find(*names):
    for n in names:
        if os.path.exists(n):
            return n
    sys.exit('run.py: %s is missing' % names[0])


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    harness = os.environ.get('CM_HARNESS') or sys.exit('run.py: set CM_HARNESS to the folder of the harness')
    build = os.environ.get('CM_BUILD', 'release')
    files = os.environ.get('CM_FILES')
    name = sys.argv[1]
    out = os.path.join(ROOT, 'build', build)
    nex = find(os.path.join(files, 'CastleMaster.nex') if files else os.path.join(out, 'CastleMaster.nex'))
    link = find(os.path.join(files, 'CastleMaster.map') if files else os.path.join(out, 'tmp', 'CastleMaster.map'))
    disk = find(os.path.join(files, DISK) if files else os.path.join(ROOT, 'original', DISK))
    env = dict(os.environ, CM_MAP=link, CM_LUA=HERE)
    for a in sys.argv[2:]:
        k, v = a.split('=', 1)
        env['CM_' + k] = v
    with tempfile.TemporaryDirectory() as work:
        # The harness takes no name with a space, so BASIC gives it back.
        shutil.copy(disk, os.path.join(work, 'cm.dsk'))
        text = open(os.path.join(HERE, name + '.scn')).read()
        head = 'put %s /cm/CastleMaster.nex\nput %s/cm.dsk /cm/cm.dsk\nautostart .cd /cm\n' % (nex, work)
        if '# no original' not in text:
            head += 'autostart MOVE "cm.dsk" TO "%s"\n' % DISK
        head += 'autostart .nexload CastleMaster.nex\n'
        # what uses the network runs at real speed
        head += 'live cdn.nextbestnetwork.com\n' if '# network' in text else 'no-network\nmame -nothrottle\n'
        scn = os.path.join(work, name + ''.join('-' + a.split('=', 1)[1] for a in sys.argv[2:]) + '.scn')
        with open(scn, 'w') as f:
            f.write(head + text)
        lua = os.path.join(HERE, name + '.lua')
        if os.path.exists(lua):
            env['PINESY_HARNESS_PROBE'] = lua
        r = subprocess.run([sys.executable, os.path.join(harness, 'run.py'), scn], env=env)
    sys.exit(r.returncode)


if __name__ == '__main__':
    main()
