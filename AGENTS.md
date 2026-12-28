# CastleMaster

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/CastleMaster.nex`. `make release` builds `build/release/CastleMaster.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## This game

Castle Master is a Freescape game: 33 rooms made of boxes and flat shapes, with scripts on the objects. `docs/map.md` describes the original, its data and its rules. Read it before you change a rule.

| Part | Files | Where |
|---|---|---|
| the loop, the camera, what the rules ask for | `src/play.c` | main memory |
| clock, pages, keys, sprites | `src/system.c` | main memory |
| sounds | `src/sound/sound.c` | main memory |
| rules | `src/rules/` | bank 16. `state.c` in main memory |
| view | `src/view/` | bank 17 |
| border, panel, menus, status page, saved games | `src/panel/` | bank 18 |

`src/game.h` has the pages, the calls between banks and the shared variables. `src/rules/rules.h` has the state, and what the rules can ask for (`do_*`).

### Rules and picture

The rules change the state and never the screen. They set bits in `show`, and `picture_now` in `play.c` does what the bits say. The files in `src/rules` also build on a computer with `HOST`, and `test/run.sh` compares them there with the original's own code. Run it after each change of a rule.

A pass is one read of the keys, its commands and the scripts. A step into a wall draws nothing and lasts `BLOCKED` steps. It lasts `PASS` steps of 1/50 s, at 50 and at 60 Hz. The camera goes from the old place to the new one during these steps, and each picture shows where it is at that moment.

### Pages in the game

Slots 0 and 1 have the first 64 rows of the hidden Layer 2 buffer while the view draws, and other things at other times: a function that needs them maps them. Slots 2 and 3 have pages 51 and 52, the rooms' data, at address - 0x8800. `poly_fill` and `sky_fill` put the lower rows of the buffer there and then the data back. The view's six tables are behind the data, at 0x7000. Main memory ends under 0xB900, and has the edge tables and the interrupt vectors above it.

`map_files` before a call that reads the card, `map_game` after it.

A `static` variable in a bank has no start value: write `static uint8_t x;` and set it in code. `static const` data is fine.

### The view

1. `order_make` puts the objects in order, from the farthest. It works only when the camera passed a plane of an object. `view_changed` prepares it after objects came or went.
2. `point` makes a point of an object with the tables, and says past which edges of the view it is.
3. `poly_put` puts the points of a face on the screen. When the face crosses an edge of the view, `clip` cuts it first.
4. `paint` gives the colour: material × 8 + shade.
5. `poly_fill` fills it.

The routines of `fast.c` are in assembly. `view.c` and `test/view/compare.c` have each in C.

### Colours

`tools/art/paint.py` has the material of each object, by room and number, and the palettes. It writes `src/view/colours.c` and `material.h`. Indexes 0 to 23 are walls, floor and ceiling and change with the room, 24 to 127 the other materials, 128 to 223 the set `panel`, 228 to 251 sky and ground.

`tools/map/tables.py` writes `gfx/pictures.json` from `tools/map/map.json`. Do not edit the first by hand.

### Sound

`sound_make` turns the original's table into a list of half periods. An interrupt of channel 0 of the CTC changes the speaker at the end of each. A new sound stops the last one, as in the original.
