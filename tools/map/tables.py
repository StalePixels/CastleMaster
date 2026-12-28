#!/usr/bin/env python3
"""Writes gfx/pictures.json from tools/map/map.json.

It stops when a region and the map do not agree about the bytes of an item.
"""
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CODE, FRAME = 0x6800, 0x4000


def join(items):
    """The pieces of items that follow each other in memory."""
    out = []
    for it in items:
        for p in it['pieces']:
            if out and out[-1]['offset'] + out[-1]['length'] == p['offset']:
                out[-1]['length'] += p['length']
            else:
                out.append(dict(p))
    return out


def main():
    items = json.load(open(os.path.join(ROOT, 'tools', 'map', 'map.json')))
    addr = lambda it: int(it['address'], 16)
    frame = [it for it in items if it['id'] == 'frame/screen']
    code = sorted((it for it in items if 'address' in it and addr(it) >= CODE), key=addr)
    at = CODE
    for it in code:
        if addr(it) != at:
            sys.exit('tables.py: nothing in the map at 0x%04X' % at)
        at += sum(p['length'] for p in it['pieces'])
    pictures = []
    for it in items:
        if it['kind'] not in ('bitmap', 'font') and it['id'] != 'frame/screen':
            continue
        p = {'id': it['id'], 'region': 'frame' if it in frame else 'code', 'address': it['address'], 'kind': it['kind'],
             'width_bytes': it['width_bytes'], 'height': it['height'], 'sets': ['panel']}
        if 'count' in it:
            p['count'] = it['count']
        pictures.append(p)
    names = {'text/start': 'text_start', 'tables/object_sizes': 'object_sizes', 'tables/command_sizes': 'command_sizes',
             'riddles/pointers': 'riddles', 'text/messages': 'messages', 'text/strength': 'text_strength', 'text/stars': 'text_stars',
             'tables/sines': 'sines', 'text/disc_errors': 'text_disc', 'sound/list': 'sound_list', 'sound/steps': 'sound_steps',
             'tables/keys': 'keys', 'text/info': 'text_info', 'tables/key_codes': 'key_codes', 'text/key_names': 'key_names',
             'text/controls': 'controls', 'gate/rows': 'gate', 'sprites/pointer': 'pointer', 'sprites/rock1': 'rocks'}
    data = [{'id': n, 'region': 'code', 'address': it['address'], 'length': sum(p['length'] for p in it['pieces'])}
            for it in items for n in [names.get(it['id'])] if n]
    out = {
        'regions': [{'name': 'code', 'page': 48, 'first': '0x%04X' % CODE, 'pieces': join(code)},
                    {'name': 'frame', 'page': 53, 'first': '0x%04X' % FRAME, 'pieces': join(frame)}],
        'groups': [{'name': 'frame', 'region': 'frame', 'page': 62, 'pages': 6, 'pictures': ['frame']},
                   {'name': 'panel', 'region': 'code', 'page': 68, 'pages': 3, 'pictures': ['panel', 'font', 'scene']}],
        'sets': [{'name': 'panel', 'first': 128, 'count': 96}],
        'pictures': pictures, 'data': data}
    text = json.dumps(out, indent=1)
    with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
        f.write(text + '\n')


if __name__ == '__main__':
    main()
