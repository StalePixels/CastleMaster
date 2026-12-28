#!/usr/bin/env python3
"""Looks for the original in the NEX and in the files that git takes: its texts, and
runs of 16 bytes of its files that are not all alike.

    test/leaks.py [NEX]         build/release/CastleMaster.nex without a name
"""
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RUN = 16


def main():
    disk = open(os.path.join(ROOT, 'original', 'Castle Master.dsk'), 'rb').read()
    items = json.load(open(os.path.join(ROOT, 'tools', 'map', 'map.json')))
    runs, texts = {}, set()
    for it in items:
        b = b''.join(disk[p['offset']:p['offset'] + p['length']] for p in it['pieces'])
        for i in range(len(b) - RUN):
            r = b[i:i + RUN]
            # numbers that only count up are in any table
            if len(set(r)) > 6 and len({(y - x) & 255 for x, y in zip(r, r[1:])}) > 2:
                runs.setdefault(b[i:i + RUN], it['id'])
        if it['kind'] in ('text', 'riddle'):
            texts |= {t.strip() for t in re.findall(rb"[A-Z][A-Z', !?.]{9,23}", b) if b' ' in t.strip()}
    texts -= {b'CASTLE MASTER'}
    files = subprocess.run(['git', 'ls-files', '-co', '--exclude-standard'], cwd=ROOT, stdout=subprocess.PIPE, text=True).stdout.split('\n')
    files = [f for f in files if f and os.path.isfile(os.path.join(ROOT, f))]
    nex = sys.argv[1] if len(sys.argv) > 1 else 'build/release/CastleMaster.nex'
    bad = 0
    for name in [nex] + files:
        data = open(os.path.join(ROOT, name), 'rb').read()
        for i in range(len(data) - RUN):
            if data[i:i + RUN] in runs:
                print('%s: offset %d has bytes of %s' % (name, i, runs[data[i:i + RUN]]))
                bad += 1
                break
        for t in texts:
            if t in data:
                print('%s: has the text %r' % (name, t.decode()))
                bad += 1
    print('%d files, %d texts, %d runs: %s' % (len(files) + 1, len(texts), len(runs), 'NOT CLEAN' if bad else 'nothing of the original'))
    return bool(bad)


if __name__ == '__main__':
    sys.exit(main())
