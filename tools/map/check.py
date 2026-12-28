#!/usr/bin/env python3
"""Decodes the original disk image through tools/map/map.json.

    tools/map/check.py [original/NAME]

It writes pictures, texts and the scripts of the rooms to build/map/out, and
stops at the first thing that is not as the map says. At the end it lists the
bytes of the file that are in no item. Python only, no library.
"""
import json
import os
import struct
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map', 'out')
COMMANDS = {0: 'nothing', 1: 'score', 3: 'swap', 4: 'show', 5: 'hide', 6: 'swap-in', 7: 'show-in', 8: 'hide-in', 9: 'add-1',
            10: 'take-1', 11: 'if-equal', 12: 'set-flag', 13: 'clear-flag', 14: 'if-flag', 15: 'sound', 16: 'destroy',
            17: 'destroy-in', 18: 'go-to', 19: 'strength', 20: 'set', 26: 'picture', 27: 'wait', 28: 'sound-later',
            29: 'swap-flag', 30: 'if-seen', 31: 'if-hidden', 32: 'if-seen-in', 33: 'if-hidden-in', 34: 'text', 35: 'effect',
            44: 'else', 45: 'end-if', 46: 'if-more', 47: 'if-less', 48: 'script-of'}


def fail(text):
    sys.exit('check.py: ' + text)


def png(path, w, rows):
    raw = b''.join(b'\0' + bytes(r) for r in rows)
    def part(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', w, len(rows), 8, 0, 0, 0, 0)) +
                part(b'IDAT', zlib.compress(raw)) + part(b'IEND', b''))


def bits(row):
    return [255 if b >> (7 - i) & 1 else 0 for b in row for i in range(8)]


def main():
    disk = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'original', 'Castle Master.dsk')
    data = open(disk, 'rb').read()
    items = json.load(open(os.path.join(ROOT, 'tools', 'map', 'map.json')))
    used = bytearray(len(data))
    mem, got = {}, {}
    for it in items:
        b = b''
        for p in it['pieces']:
            o, n = p['offset'], p['length']
            if o + n > len(data):
                fail('%s is outside the file' % it['id'])
            if any(used[o:o + n]):
                fail('%s shares bytes with another item' % it['id'])
            used[o:o + n] = b'\1' * n
            b += data[o:o + n]
        got[it['id']] = b
        if 'address' in it and not it['id'].startswith(('loading/', 'frame/', 'boot/')):
            a = int(it['address'], 16)
            for i, v in enumerate(b):
                mem[a + i] = v
    word = lambda a: mem[a] | mem[a + 1] << 8
    sizes, lengths = got['tables/object_sizes'], got['tables/command_sizes']
    texts = []

    def script(a, n):
        end, out = a + n, []
        while a < end:
            op = mem[a] & 63
            if op not in COMMANDS:
                fail('unknown command %d at 0x%04X' % (op, a))
            k = lengths[op]
            out.append(('', 'time:', 'thrown:', 'used:')[mem[a] >> 6] + COMMANDS[op] + ''.join(' %d' % mem[a + i] for i in range(1, k)))
            a += k
        if a != end:
            fail('a script does not end at 0x%04X' % end)
        return '; '.join(out)

    def lists(a, out):
        n = mem[a]
        a += 1
        for _ in range(n):
            out.append('    ' + script(a + 1, mem[a]))
            a += 1 + mem[a]
        return a

    for it in items:
        k, b, where = it['kind'], got[it['id']], os.path.join(OUT, it['id'])
        if k in ('bitmap', 'font'):
            w, h, n = it['width_bytes'], it['height'], it.get('count', 1)
            if len(b) != w * h * n:
                fail('%s has another size' % it['id'])
            png(where + '.png', w * 8, [bits(b[y * w:y * w + w]) for y in range(h * n)])
        elif k == 'screen':
            png(where + '.png', 256, [bits(b[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2:][:32]) for y in range(192)])
        elif k == 'pointers':
            to = {int(i['address'], 16) for i in items if i['id'].startswith(it['to'] + '/')}
            a = int(it['address'], 16)
            for i in range(it['count']):
                if word(a + 2 * i) not in to:
                    fail('%s: pointer %d leads to no item' % (it['id'], i))
        elif k == 'text':
            texts.append(it['id'] + '\n' + ''.join(chr(c) if 32 <= c < 127 else '|' for c in b))
        elif k == 'riddle':
            a = 1
            for _ in range(b[0]):
                a += 2
                a += 1 if b[a] == 255 else b[a] + 2
            if a != len(b):
                fail('%s does not end where the next one starts' % it['id'])
        elif k == 'scripts':
            out = []
            a = int(it['address'], 16)
            if lists(a, out) != a + len(b):
                fail('%s does not end where the rooms start' % it['id'])
            texts.append(it['id'] + '\n' + '\n'.join(out))
        elif k == 'room':
            a = int(it['address'], 16)
            q, out = a + 8, [it['id'] + ' scale %d' % mem[a + 5]]
            for _ in range(mem[a + 1]):
                t, size = mem[q] & 15, mem[q + 8]
                body = 9 if t == 2 else sizes[t]     # a spirit has no colours
                if t > 13 or size < body:
                    fail('%s: a wrong object at 0x%04X' % (it['id'], q))
                line = '  %d type %d at %s size %s' % (mem[q + 7], t, [mem[q + i] for i in (1, 2, 3)], [mem[q + i] for i in (4, 5, 6)])
                if mem[q + 7] != 255:
                    line += ' | ' + script(q + body, size - body)
                out.append(line)
                q += size
            if q != a + word(a + 3):
                fail('%s: the objects do not end at the scripts' % it['id'])
            if lists(q, out) != a + len(b):
                fail('%s does not end where the next one starts' % it['id'])
            texts.append('\n'.join(out))
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, 'texts.txt'), 'w') as f:
        f.write('\n\n'.join(texts) + '\n')
    print('%d items, no error' % len(items))
    a = 0
    while a < len(data):
        if used[a]:
            a += 1
            continue
        b = a
        while b < len(data) and not used[b]:
            b += 1
        fill = {data[i] for i in range(a, b)}
        print('in no item: %d to %d (%d bytes)%s' % (a, b - 1, b - a, ', all 0x%02X' % fill.pop() if len(fill) == 1 else ''))
        a = b


if __name__ == '__main__':
    main()
