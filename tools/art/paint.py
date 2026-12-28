#!/usr/bin/env python3
"""The colours of the rooms: what each object is made of, and the palettes.

    tools/art/paint.py          writes src/view/material.h and src/view/colours.c

A material has 8 shades in a row in the palette, from dark to light, so the
colour of a face is material * 8 + shade. The first 3 materials are the walls,
the floor and the ceiling: each theme of rooms gives them its own colours.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

NAMES = ['WALL', 'FLOOR', 'CEILING', 'WOOD', 'OAK', 'STEEL', 'GOLD', 'RED',
         'GREEN', 'WATER', 'LINEN', 'FIRE', 'FOOD', 'GHOST', 'CLAY', 'VOID']
M = {n: i for i, n in enumerate(NAMES)}

# 8 shades from dark to light, red, green and blue from 0 to 7. With so few levels
# a formula gives stone that jumps from pink to green, so they are by hand.
RAMPS = {
    'WOOD': '100 210 310 321 421 531 642 753', 'OAK': '100 110 210 211 321 421 431 532',
    'STEEL': '111 112 223 334 445 556 667 777', 'GOLD': '210 320 430 540 650 760 762 774',
    'RED': '200 300 400 411 511 611 722 743', 'GREEN': '010 020 130 141 251 362 472 574',
    'WATER': '012 013 024 135 146 257 467 677', 'LINEN': '222 333 443 554 665 775 776 777',
    'FIRE': '410 510 620 730 740 750 761 773', 'FOOD': '210 311 421 531 532 642 753 764',
    'GHOST': '233 344 355 466 576 677 777 776', 'CLAY': '211 321 431 542 653 654 764 775',
    'VOID': '000 001 011 111 112 113 223 224',
}
GREY, BROWN = '111 222 223 334 444 445 556 667', '100 110 210 211 321 421 432 542'
# walls, floor, ceiling
THEMES = [
    ('hall', GREY, '110 111 211 221 332 432 443 554', BROWN),
    ('outside', '111 222 332 333 443 554 665 776', '010 110 120 220 231 331 442 552', GREY),
    ('sandstone', '110 211 321 432 542 653 764 775', '100 211 211 311 422 432 533 644', BROWN),
    ('cavern', '011 121 122 232 233 344 454 565', '110 111 211 221 321 332 432 543', '000 001 011 012 112 122 123 233'),
    ('bath', '122 133 244 355 466 577 677 777', '112 122 223 233 334 344 455 566', '111 122 222 233 334 344 455 566'),
    ('plaster', '211 321 432 542 653 764 775 776', '100 110 210 211 321 421 432 542', BROWN),
    ('royal', '112 212 223 324 435 546 657 767', '100 200 201 301 411 511 622 733', '110 210 220 321 431 542 653 764'),
    ('passage', '001 111 112 222 223 333 334 445', '000 001 111 112 222 223 333 444', '000 001 001 011 111 112 122 223'),
]
ROOM_THEME = {1: 1, 2: 1, 3: 5, 4: 2, 5: 5, 6: 0, 7: 0, 8: 6, 9: 7, 10: 2, 11: 0, 12: 0, 13: 7, 14: 5, 15: 0,
              16: 6, 17: 2, 18: 6, 19: 4, 20: 0, 21: 3, 22: 3, 23: 0, 24: 5, 25: 5, 26: 2, 27: 0, 28: 2, 29: 5,
              30: 3, 31: 3, 32: 3, 33: 3}

# The numbers are those of the objects in the original's rooms. Room 0 is the
# common objects. What is not here is a wall in room 0 and wood in the others.
THINGS = {
    0: {'FLOOR': [128], 'CEILING': [129, 141, 194, 246], 'OAK': [146, 147, 159, 160, 162, 163, 150, 154],
        'WOOD': [135, 148, 152, 153, 155, 156, 157, 158, 161, 167, 169, 171, 176, 178, 179, 180, 182, 184, 186,
                 187, 189, 190, 192, 193],
        'LINEN': [177, 181, 183, 185, 188, 191], 'STEEL': [207, 209], 'FIRE': [206, 208], 'VOID': [140],
        'GHOST': [142, 143, 144, 145, 165, 166, 170, 172, 173]},
    1: {'WALL': [4, 5, 7, 8, 9, 10, 11, 12, 23], 'VOID': [13, 14, 15, 17, 2, 54, 35], 'WATER': [3], 'STEEL': [21, 22],
        'RED': [20], 'GOLD': [28, 6], 'CLAY': [38, 39, 51, 53]},
    2: {'WALL': [2, 3, 4, 5, 6, 8, 9, 10], 'VOID': [16, 21, 26, 33, 34, 46, 1], 'CLAY': [20, 27], 'RED': [24, 25, 30],
        'STEEL': [28], 'GOLD': [13, 14, 31, 32, 22], 'GHOST': [49]},
    3: {'VOID': [2, 18], 'OAK': [4, 5, 6, 7], 'STEEL': [12, 38], 'RED': [13], 'FIRE': [46, 47], 'FOOD': [1]},
    4: {'VOID': [1, 20], 'RED': [7, 13], 'OAK': [10, 18, 11, 12], 'GOLD': [9, 19, 14], 'FOOD': [3]},
    5: {'VOID': [3], 'FOOD': [4, 5, 6, 10, 11, 12, 13, 14, 17], 'GOLD': [18]},
    6: {'VOID': [5, 7, 1, 9, 24], 'WALL': [20, 21, 22, 23], 'OAK': [10], 'LINEN': [25, 28], 'RED': [26, 27],
        'GOLD': [29], 'CLAY': [2, 4, 6], 'FOOD': [3]},
    7: {'VOID': [3], 'STEEL': [4, 5, 6, 7, 10, 11, 18], 'WATER': [9], 'FIRE': [12, 13], 'FOOD': [1], 'GOLD': [2]},
    8: {'VOID': [1, 2, 27, 28], 'LINEN': [3, 4, 5, 6, 13, 7, 8, 9, 10, 11, 12], 'FOOD': [15]},
    9: {'VOID': [2, 5]},
    10: {'VOID': [2, 3], 'CLAY': [5], 'RED': [30], 'WATER': [33], 'GREEN': [1]},
    11: {'VOID': [16, 17, 20, 39, 40, 41, 43], 'FLOOR': [42, 2], 'CEILING': [9], 'GOLD': [15],
         'WALL': [4, 5, 6, 7, 8, 25, 32, 48, 49, 50, 11, 12, 26, 27, 28, 29, 30, 44, 45, 46]},
    12: {'VOID': [2], 'RED': [3], 'GOLD': [4, 6], 'WALL': [9], 'LINEN': [10]},
    13: {'VOID': [1, 2, 3, 4, 5, 6, 7, 8], 'CLAY': [11, 12]},
    14: {'LINEN': [27], 'RED': [28, 29], 'VOID': [31], 'CLAY': [2]},
    15: {'VOID': [3, 5, 6], 'CLAY': [2]},
    16: {'VOID': [1, 3, 4, 5], 'GOLD': [7, 8, 11]},
    17: {'VOID': [2, 6, 30], 'WALL': [3, 4], 'STEEL': [9, 12, 13, 14, 15, 16, 17], 'OAK': [5, 7, 8], 'FOOD': [23, 24]},
    18: {'VOID': [2], 'RED': [23, 1], 'LINEN': [3]},
    19: {'VOID': [2, 19, 23], 'WALL': [5, 6, 7, 8, 12, 13, 14, 15], 'FLOOR': [16], 'STEEL': [9, 10, 11, 20, 25],
         'WATER': [17, 22]},
    20: {'VOID': [2, 3, 4], 'CLAY': [1], 'GOLD': [5, 6, 7]},
    21: {'VOID': [1, 2, 3], 'WALL': [4, 5], 'GREEN': [6, 9, 14, 15, 16, 20, 23], 'FIRE': [17, 18],
         'LINEN': [10, 11, 12, 13]},
    22: {'VOID': [4], 'GOLD': [2], 'GREEN': [1]},
    23: {'VOID': [2, 3, 5]},
    24: {'WALL': [3], 'FOOD': [13, 17, 18, 20], 'VOID': [1]},
    25: {'VOID': [2, 3], 'CLAY': [1], 'GREEN': [4], 'GOLD': [6]},
    26: {'VOID': [2], 'CLAY': [1], 'FOOD': [3]},
    27: {'VOID': [2, 4], 'GREEN': [1]},
    28: {'VOID': [2], 'OAK': [1, 3]},
    29: {'VOID': [2, 3], 'GOLD': [1]},
    30: {'VOID': [1], 'GOLD': [3]},
    31: {'VOID': [1], 'GOLD': [2]},
    32: {'VOID': [1], 'GOLD': [2], 'FOOD': [3], 'CLAY': [4, 5]},
    33: {'VOID': [1], 'GOLD': [2]},
}


def ramp(text):
    return [tuple(int(c) for c in shade) for shade in text.split()]


def theme(n):
    colours = []
    for r in THEMES[n][1:]:
        colours += ramp(r)
    return colours


def common():
    colours = []
    for name in NAMES[3:]:
        colours += ramp(RAMPS[name])
    return colours


def entry(c):
    """The two bytes of a palette entry: RRRGGGBB and the low bit of blue."""
    r, g, b = c
    return r << 5 | g << 2 | b >> 1, b & 1


def rows(colours):
    b = [x for c in colours for x in entry(c)]
    return ''.join('    ' + ', '.join('0x%02X' % x for x in b[i:i + 16]) + ',\n' for i in range(0, len(b), 16))


def main():
    head = '/* Made by tools/art/paint.py. Do not edit. */\n'
    with open(os.path.join(ROOT, 'src/view/material.h'), 'w') as f:
        f.write(head + '#ifndef MATERIAL_H\n#define MATERIAL_H\n\n')
        for n in NAMES:
            f.write('#define MAT_%-8s %d\n' % (n, M[n]))
        f.write('#define THEMES       %d\n\n#endif\n' % len(THEMES))
    lists, starts, at = [], [], 0
    for room in range(34):
        starts.append(at)
        for name, ids in THINGS.get(room, {}).items():
            for i in range(0, len(ids), 15):
                part = ids[i:i + 15]
                lists.append((M[name] | len(part) << 4, part))
                at += 1 + len(part)
        lists.append((0, []))
        at += 1
    with open(os.path.join(ROOT, 'src/view/colours.c'), 'w') as f:
        f.write(head + '#include "view.h"\n#include "material.h"\n\n')
        f.write('/* For each room: how many objects * 16 + material, then their numbers. 0 ends it. */\n')
        f.write('const uint8_t room_things[] = {\n')
        for h, ids in lists:
            f.write('    ' + ' '.join('%d,' % x for x in [h] + ids) + '\n')
        f.write('};\n\nconst uint16_t room_things_at[34] = {\n    ' + ', '.join(map(str, starts)) + '\n};\n\n')
        f.write('const uint8_t room_theme[34] = {\n    ' + ', '.join(str(ROOM_THEME.get(r, 0)) for r in range(34)) + '\n};\n\n')
        f.write('/* Palette entries, 2 bytes each: indexes 24 to 127, then 0 to 23 of each theme. */\n')
        f.write('const uint8_t colours_common[] = {\n' + rows(common()) + '};\n\n')
        f.write('const uint8_t colours_theme[THEMES][48] = {\n')
        for n in range(len(THEMES)):
            f.write('    {   /* %s */\n' % THEMES[n][0] + rows(theme(n)) + '    },\n')
        f.write('};\n')


if __name__ == '__main__':
    main()
