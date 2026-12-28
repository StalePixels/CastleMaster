# Tests

`test/run.sh` runs on a computer and needs no emulator. It runs the original's own code with a Z80 core, gives it and the new code the same input, and compares. It needs a C compiler, `original/Castle Master.dsk`, and the variable `Z80_CORE`: a folder with `z80.c` and `z80.h` of [superzazu/z80](https://github.com/superzazu/z80).

| Part | What is compared |
|---|---|
| `rules/` | after each pass with random commands in random rooms: place, angles, all variables with score, strength and keys, and the flags of every object |
| `view/` | the polygons of each object from random places: colour and edges. Thin slivers can differ, because the original loses bits when it cuts them |
| `sound/` | how often the speaker changes in each sound, and how long the sound is |

When there is a NEX in `build/`, the script also takes the rules and the view out of it, as they are compiled, and runs them in the Z80 core. The rules must do the same as the original. The view must draw the same pixels as the C code, to a pixel or two at the edges. The line of the view has its time at 28 MHz, with no waits of the memory.

`test/run.sh 200` compares more passes. A difference shows the seed, and `build/test/rules "original/Castle Master.dsk" 1 60 SEED v` shows each pass of it.

`next/` runs the NEX on an emulated Next, with a harness for MAME and these variables:

| Variable | |
|---|---|
| `CM_HARNESS` | the folder of the harness, with `run.py` |
| `CM_BUILD` | `release`, the default, or `debug` |

`next/run.py NAME` runs one scenario. Each has a `.scn` with the keys and a `.lua` that reads the program's variables by their names in the link map and says what is wrong.

| Scenario | |
|---|---|
| `play` | the menus, each kind of command, and the end of a game |
| `save` | a saved game comes back as it was |
| `win` | from the Magister's door to the end |
| `rooms PART=0` to `3` | the picture rate in each room |
| `profile ROOM=14 PLACE=215` | where the time of a view goes |
| `missing` | the start-up with no original on the card: the download, at real speed |
| `shots` | the pictures for `docs/screenshots` |

`test/leaks.py` looks for texts and bytes of the original in the NEX and in the files that git takes.
