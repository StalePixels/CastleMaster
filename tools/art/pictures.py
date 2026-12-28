#!/usr/bin/env python3
"""Paints the pictures of the panel, the font and the two screens.

    tools/art/pictures.py       then: tools/masks.py palette panel art/panel/key.png
                                      tools/masks.py palette loading art/loading/screen.png
                                      tools/masks.py make

It reads the shapes and the attributes from original/, so it has none of them.
The original draws grey as a pattern of dots. Here a dot's shade comes from the
dots around it, on a ramp of the colour that its attribute has. Needs Pillow.
"""
import json
import os

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DISK = open(os.path.join(ROOT, 'original', 'Castle Master.dsk'), 'rb').read()
ITEMS = {i['id']: i for i in json.load(open(os.path.join(ROOT, 'tools', 'map', 'map.json')))}
CLEAR = 227


def data(name):
    return b''.join(DISK[p['offset']:p['offset'] + p['length']] for p in ITEMS[name]['pieces'])


def rgb(text):
    return tuple(int(c) for c in text)


def blend(stops, n):
    """n colours along a row of stops, as levels from 0 to 7."""
    stops = [rgb(s) for s in stops.split()]
    out = []
    for i in range(n):
        t = i * (len(stops) - 1) / (n - 1)
        k = min(int(t), len(stops) - 2)
        out.append(tuple(round(a + (b - a) * (t - k)) for a, b in zip(stops[k], stops[k + 1])))
    return out


# The panel set: 8 ramps of 12 at 128 to 223.
PANEL = ['001 112 223 334 445 556 667 777',        # 0 stone
         '100 210 320 431 540 650 761 775',        # 1 gold
         '010 020 030 141 251 362 473 575',        # 2 green
         '001 012 013 024 035 146 357 577',        # 3 blue
         '100 200 300 411 511 621 732 764',        # 4 red
         '012 023 034 145 256 367 477 777',        # 5 text
         '000 001 012 113 224 335 456 677',        # 6 night: sky, moon and snow
         '000 100 210 311 421 532 643 754']        # 7 wood
STEPS = 12
INK = {7: 0, 6: 1, 4: 2, 1: 3, 2: 4, 5: 5, 3: 4, 0: 0}


def palette_of(ramps, first, steps):
    p = [(0, 0, 0)] * 256
    p[255] = (7, 7, 7)
    for r, stops in enumerate(ramps):
        for i, c in enumerate(blend(stops, steps)):
            p[first + r * steps + i] = c
    p[CLEAR] = (7, 0, 6)
    return p


def save(name, w, h, pixels, palette):
    im = Image.new('P', (w, h))
    # A palette entry is on the grid of the 8-bit values that the tools read back.
    im.putpalette([round(v * 255 / 7) for c in palette for v in c])
    im.putdata(pixels)
    path = os.path.join(ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def screen(name):
    b = data(name)
    dots = [[b[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1 for x in range(256)] for y in range(192)]
    attrs = [[b[6144 + (y >> 3) * 32 + (x >> 3)] for x in range(256)] for y in range(192)]
    return dots, attrs


def plain(name):
    it = ITEMS[name]
    b, w = data(name), it['width_bytes']
    return [[b[y * w + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(w * 8)] for y in range(len(b) // w)]


def shade(dots, x, y, own=.45):
    """How light the picture is here, 0 to 1."""
    h, w = len(dots), len(dots[0])
    total = weight = 0
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            if 0 <= y + dy < h and 0 <= x + dx < w:
                k = 4 >> (abs(dx) + abs(dy))
                total += k * dots[y + dy][x + dx]
                weight += k
    return own * dots[y][x] + (1 - own) * total / weight


def panel_index(ramp, t):
    return 128 + ramp * STEPS + max(0, min(STEPS - 1, round(t * (STEPS - 1))))


def frame(pal):
    dots, attrs = screen('frame/screen')
    out = []
    for y in range(192):
        for x in range(256):
            t, ramp = shade(dots, x, y), INK[attrs[y][x] & 7]
            tower = (x < 32 or x >= 224) and y >= 16
            if ramp == 0:
                if y < 24 and (x < 24 or x >= 232):
                    ramp = 6                                    # moon and night sky
                elif tower:
                    t = t * .86 + .02 - .10 * abs((x % 224) - 12) / 20
                else:
                    t = t * .8 + .05
            elif ramp == 2 and y < 32:
                ramp, t = (2, .3 + .6 * t) if dots[y][x] else (6, 0)
            elif ramp == 1 and y < 32:
                t = t * (1.0 - .35 * y / 30)                    # the title: light from above
            elif ramp == 5:
                t = t * (1.05 - .5 * (y % 8) / 8)
            if x >= 200 and x < 224 and 148 <= y < 170:
                ramp = 3                                        # the eye
            if x >= 232 and 5 <= y < 14:
                t, ramp = 0, 6                                  # the flag is a sprite
            if 32 <= x < 224 and 32 <= y < 144:
                t, ramp = 0, 6
            out.append(panel_index(ramp, t))
    save('frame/screen', 256, 192, out, pal)


def picture(name, ramp, pal, tone=lambda x, y, t: t, clear=None):
    dots = plain(name)
    h, w = len(dots), len(dots[0])
    out = []
    for y in range(h):
        for x in range(w):
            if clear and clear(dots, x, y):
                out.append(CLEAR)
            else:
                r = ramp(dots, x, y) if callable(ramp) else ramp
                out.append(panel_index(r, tone(x, y, shade(dots, x, y))))
    save(name, w, h, out, pal)


LOADING = [('000 001 012 013 124 135 246 467', 40),     # 0 night sky
           ('000 100 210 320 430 541 652 764 776', 40),  # 1 the title
           ('000 100 200 310 420 531 642', 40),          # 2 the red hills
           ('000 101 201 212 323 434 545', 40),          # 3 the near rocks
           ('000 111 112 223 334 445 556 667', 60)]      # 4 the castle


def loading():
    dots, attrs = screen('loading/screen')
    pal, first, at = [(0, 0, 0)] * 256, [], 1
    for stops, n in LOADING:
        first.append(at)
        for c in blend(stops, n):
            if at == CLEAR:
                at += 1
            pal[at] = c
            at += 1
    pal[CLEAR] = (7, 0, 6)
    out = []
    for y in range(192):
        for x in range(256):
            ink = attrs[y][x] & 7
            t = shade(dots, x, y, .35)
            if ink == 6 and y < 48:
                k, t = 1, t * (1.0 - .4 * max(0, y - 8) / 34)
            elif ink == 6:
                k, t = 1, t * .6
            elif ink == 2:
                k, t = 2, t * (.45 + .55 * (y - 90) / 80)
            elif ink == 3:
                k, t = 3, t
            else:                                               # blue: the sky or the castle
                edge = 100 - (y - 62) * 74 / 130
                castle = y >= 62 and edge - 4 < x < 160 + (y - 62) * 68 / 130
                k = 4 if castle else 0
                if castle:
                    t *= .95 - .55 * abs(x - 118) / 90 - .15 * (y - 62) / 130
                else:
                    t *= .55 + .45 * min(1, y / 100)
            stops, n = LOADING[k]
            i = first[k] + max(0, min(n - 1, round(t * (n - 1))))
            out.append(i + (first[k] < CLEAR <= i))
    save('loading/screen', 256, 192, out, pal)


def main():
    pal = palette_of(PANEL, 128, STEPS)
    frame(pal)
    loading()
    lit = lambda x, y, t: min(1, t * 1.15)
    picture('font/main', 5, pal, lambda x, y, t: .95 - .55 * (y % 8) / 7, lambda d, x, y: not d[y][x])
    picture('panel/keys_back', 4, pal, lambda x, y, t: t * .8)
    picture('panel/key', 1, pal, lit)
    picture('panel/spirits_back', 2, pal, lambda x, y, t: t * (.55 + .3 * (3.5 - abs(y - 3.5)) / 3.5))
    picture('panel/spirits_marker', 1, pal, lambda x, y, t: .15 + t * .8, lambda d, x, y: d[y][x] and (x < 3 - (2 <= y < 6) * 2 or x > 13 + (2 <= y < 6)))
    picture('panel/eye', 3, pal, lambda x, y, t: .1 + t * .9)
    picture('panel/strength_back', 1, pal, lambda x, y, t: t * .8)
    picture('panel/bar', 1, pal, lambda x, y, t: (0, 1, .5)[y] if 3 < x < 68 else t * .8)
    picture('panel/weights', 1, pal, lambda x, y, t: t * (1.1 - .5 * (x % 4) / 3))
    picture('panel/flag', 2, pal, lambda x, y, t: .25 + .6 * t + .12 * ((x + y) % 6 < 3), lambda d, x, y: not d[y][x])
    picture('scene/mountains', 6, pal, lambda x, y, t: .12 + t * (.75 - .3 * y / 18))
    picture('scene/bolt', 6, pal, lambda x, y, t: 1, lambda d, x, y: not d[y][x])


if __name__ == '__main__':
    main()
