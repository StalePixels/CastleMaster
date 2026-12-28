# Castle Master Enhancer

A mod of the Incentive Spectrum game Castle Master for the ZX Spectrum Next. It is a new 3D engine that plays the original's rooms, puzzles and rules from your own copy of the +3 disk, in 256 colours and with smooth movement. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/castle.png" width="256" height="192" alt="The castle at night, with its moat"> <img src="docs/screenshots/dragon.png" width="256" height="192" alt="The dragon in its lair"> <img src="docs/screenshots/great-hall.png" width="256" height="192" alt="A ghost in the great hall">

Your brother or sister is a prisoner in Castle Eternity. Find the ten keys, destroy the spirits, and get past the Magister.

## Get the original

The program needs the disk image `Castle Master.dsk`, 194816 bytes, in the folder of the NEX. When it is not there, the first run downloads it through the Next's WiFi and saves it. Later runs need no network. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card.

## Play

Copy `CastleMaster.nex` to a folder on the SD card and open it in the NextZXOS Browser. Choose the prince or the princess with 1 or 2 and press ENTER. Then choose the controls with 1 to 4 and press ENTER.

| Key | |
|---|---|
| O, 7 | forward |
| K, 6 | back |
| Z, 5 | turn left |
| X, 8 | turn right |
| CAPS SHIFT with a turn | a quarter turn |
| U | turn round |
| P, L | look up, look down |
| F | look straight ahead |
| C, W, R | crawl, walk, run |
| SPACE | the pointer: the four directions now move it |
| 0 | throw a rock at the pointer |
| A | use what is under the pointer |
| B | the cross in the middle, on and off |
| I | the status page |

A joystick does the four directions, and its button throws. 2 on the controls page is a Sinclair joystick, 3 a Kempston, and 4 the cursor keys.

On the status page, S saves the game, L loads one, K goes through the keys that you have, and Q ends the game. Any other key goes back. A saved game is a file with the name that you type, in the folder of the NEX. SYMBOL SHIFT and M types a full stop.

## What is different

- The view has colours, and 14 to 32 pictures a second while you move, by the room. The original drew 2 to 8. You move and turn as fast as in the original.
- Sounds play while the game goes on.
- A held key does not switch the pointer or the cross on and off again and again.
- Saved games are files of their own, not those of the +3 version.

## Build

You need Docker, with the image `z88dk/z88dk:latest`, git, GNU make and Python 3.9 or later. After a clone:

```
git submodule update --init
make release
```

The result is `build/release/CastleMaster.nex`. The build does not need the original.

`docs/map.md` describes the original, and `test/README.md` the tests. The pictures over the original's are in `gfx/` as masks: they show nothing without it. `tools/art/pictures.py` paints them, and `tools/art/paint.py` has the colours of the rooms.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
