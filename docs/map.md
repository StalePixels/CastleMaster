# Map of the original

The original is one side of a +3 disk, in an extended DSK image of 194816 bytes. `tools/map/map.json` has the place of each item in the file and its address in the original's memory. `tools/map/check.py` decodes all of them. This page says what the items are and how the game behaves.

Addresses are those of the original while it runs. A room is what the original's engine, Freescape, calls an area.

## The disk

40 tracks of 9 sectors, 512 bytes each, in the CP/M data format with blocks of 1K. The directory is in the first two blocks. Each file starts with a +3DOS header of 128 bytes.

| File | Length | Address | What it is |
|---|---|---|---|
| `DISK` | 50 | BASIC | the loader in BASIC |
| `CML` | 181 | 0x6720 | the loader in machine code |
| `CMLSC` | 6912 | 0x4000 | the loading screen |
| `CMCODE` | 36309 | 0x6800 | the program and all its data |
| `CMCON` | 6912 | 0x4000 | the screen with the border and the panel |

Nothing is packed and nothing is changed in place. The loader ends with a `RET` to 0x6800.

`check.py` lists the parts of the file that are in no item: the image's header, the directory, the track headers, the fill at the end of each disk file, and the tracks after block 0x35. No file of the directory uses those tracks, and no code reads them.

## The machine's memory

| Address | What is there |
|---|---|
| 0x5CBC | the picture of the view, 24 bytes a row, 112 rows, from the top |
| 0x5E4C to 0x6754 | matrices, points and polygons of one picture |
| 0x6754 | the drawing list: a polygon list and a box for each object |
| 0x6AAD | the state, 104 bytes. A saved game has these, then the flags of each object |
| 0x6CBC to 0x82CF | texts, tables, pictures and sprites |
| 0xD29B | the database of the rooms, 8848 bytes |

## Coordinates

A room is a cube of 127 units. x and z are the floor and y goes up. The data has whole units. The player has 1/64 of a unit, 16 bits with a sign. The player's y is that of the eyes: `feet + (height - 1) * 64 + 32`.

Angles are in steps of 5 degrees, 72 for a full turn. Yaw 0 looks along z, and yaw 18 along x. Pitch grows downwards: 0 is level, 18 is straight down, 54 is straight up. The table at 0x7299 has the sine and the cosine of each step, 64 for 1.

## The database

| Offset | What it is |
|---|---|
| 0 | how many rooms |
| 1 | its size, 2 bytes |
| 3, 4 | the room and the place where the game starts |
| 5 | the strength at the start |
| 6 | 15 patterns of 4 bytes, a byte for each of 4 rows. Colour c has pattern c - 1 |
| 0x44 | offset of the scripts that run in every room |
| 0x46 | how far a step goes: crawl, walk, run |
| 0x49 | how many spirits there are |
| 0x4A | the safe fall, for each unit of scale |
| 0x4B | the step that the player climbs, the same |
| 0x4C | how far a turn goes, in steps of 5 degrees |
| 0x4D, 0x4E | the delay and the repeat of the keys, in interrupts |
| 0x4F | an offset for each room |

A room starts with 8 bytes:

| Byte | What it is |
|---|---|
| 0 | high 4 bits: colour of the ground, low: of the sky. 0 inside |
| 1 | how many objects |
| 2 | its number |
| 3, 4 | offset of its scripts |
| 5 | scale: the size of the player's unit in this room |
| 6 | the attribute of the view |
| 7 | the number of its name |

Then the objects, one after the other, and the scripts. Room 255 has the common objects, such as walls, floors and furniture.

### Objects

| Byte | What it is |
|---|---|
| 0 | bits 0 to 3 the type, 4 just appeared, 5 destroyed, 6 hidden, 7 hidden at the start of a game |
| 1 to 3 | x, y, z |
| 4 to 6 | size on x, y, z |
| 7 | its number |
| 8 | its size in bytes, with colours and script |

After the colours, whose length the table at 0x6B1D has for each type, comes the script.

| Type | Shape | After byte 8 |
|---|---|---|
| 0 | a place: where the player can arrive. Size x and y are pitch and yaw. 255 in a coordinate leaves it as it is | |
| 1 | box | 3 bytes: a colour in 4 bits for each face, low x, high x, low y, high y, low z, high z |
| 2 | spirit: it has no shape | |
| 3 | rectangle, with one size 0 | 1 byte: the colour from the low side, and from the high side |
| 4, 6, 8 | a base at the low end of x, y or z, and a smaller top at the high end | 3 bytes of colours, then 4 ends of the top |
| 7, 9 | the same with the base at the high end of y or z | the same |
| 10 | line | 1 byte of colours, 2 points |
| 11 to 13 | flat polygon of 3 to 5 points, anywhere | 1 byte of colours, then the points |

Colour 0 is not drawn. The 4 ends of a top are low u, low v, high u, high v from the object's corner, where u is the first and v the second of the two other axes. The tables at 0x6B5E give the corners of each face. The colours of a shape with a base go round the four sides and then have the base and the top.

Object 255 of a room is a list: bytes 1 to 6, and those after byte 8, are the numbers of the common objects that the room shows.

## The scripts

A list of scripts is a count, then a length and the commands of each. A command is a byte and its arguments. The table at 0x6B2D has the lengths. The high 2 bits of the byte say what the command reacts to:

| Bits | Reacts to |
|---|---|
| 00 | a step or a turn |
| 01 | time, once in ten seconds |
| 10 | a rock that hits |
| 11 | the use key |

The scripts run in this order after each pass: that of the object that the player touched, the common ones, those of the room. When the object has no script and the player walked into it, sound 3 plays.

| Command | Arguments | What it does |
|---|---|---|
| 1 | 3 bytes | adds to the score |
| 3, 4, 5 | object | swaps, shows, hides it |
| 6, 7, 8 | room, object | the same in another room |
| 9, 10 | variable | adds 1, takes 1 |
| 11, 46, 47 | variable, value | goes on when it is equal, more, less |
| 12, 13, 29 | flag | sets, clears, swaps it |
| 14 | flag, value | goes on when it has the value |
| 15, 28 | sound | plays it now, or with the next picture |
| 16, 17 | object; room, object | hides it for good |
| 18 | room, place | goes there |
| 19 | value | adds to the strength. From 128 on it takes |
| 20 | variable, value | sets it |
| 26 | | draws the picture |
| 27 | interrupts | waits |
| 30, 31 | object | goes on when it shows, when it is hidden |
| 32, 33 | room, object | the same in another room |
| 34 | text | shows it. From 128 on it is a riddle |
| 35 | value | 0: the next picture does not melt in |
| 44, 45 | | else, end of the condition |
| 48 | object | goes on with that object's script |

When a condition fails, the commands up to 44 or 45 do nothing. An object that is not there makes the condition fail, except in another room.

### Variables

There are 32, from 0x6ADF. The scripts use some that the engine has too:

| Variable | What it is |
|---|---|
| 1 to 4 | the flags 1 to 32. 1 to 10 are the keys, 29 and 30 say that the player drank a potion, 31 that the game is won, 32 that the player is the princess |
| 5 to 9 | a bit for each room that the player has seen |
| 10 to 12 | the score |
| 20, 21 | which passage, which part of the catacombs |
| 22 to 25 | treasures taken, hits on the dragon, turns of the slow recovery, a potion |
| 28 | spirits destroyed |
| 29 | strength |
| 30 | speed: 0, 1, 2 |
| 31 | how many keys |
| 32 | the key that a script gives |

## A pass

The original has no clock for its main loop. A pass is: read the keys, do each command, run the scripts, draw. Drawing takes from 120 to 470 ms by the room, about 300 ms over all rooms. The new game has a pass of 16 fiftieths of a second.

### Commands

| Key | Command | With the pointer |
|---|---|---|
| 7, O, joystick | forward | pointer up |
| 6, K, joystick | back | pointer down |
| 5, Z, joystick | turn left | pointer left |
| 8, X, joystick | turn right | pointer right |
| P, L | look up, look down | |
| F | level the head | |
| U | turn round | |
| C, W, R | crawl, walk, run | |
| 0, fire | throw a rock | |
| A | use | |
| SPACE | pointer on and off | |
| B | cross in the middle on and off | |
| I | status page | |

The table is at 0x7565. The controls page changes its first 4 groups. With CAPS SHIFT a turn is 90 degrees.

### Steps

A step is speed × scale × sine / 64. Backwards, running is walking. The player is a box of 10/64 to each side, and as high as height × scale, where height is 1 for a crawl and 2 otherwise.

The path stops 1/64 before the first face in the way. Of two faces at the same distance, a flat object goes before a box, and of two of a kind the higher one. When the top of what stops the player is at most one step up, and nothing is over it, the player goes on top.

First, the path follows the tops of things under the player. At an edge the player falls to what is below. A fall of more than the safe number of units costs 5 strength. The numbers are bytes with a sign, so a fall of more than 128 units over the limit is safe.

Outside of the 127 units of a room nothing stops the player.

After a change of objects or of the room, the next pass has no command. It lets the player fall to what is below.

An object that appears where the player is ends the game.

### Speed and strength

The strength is 0 to 24. Under 3 the player can only crawl, and under 5 not run. Each 5 seconds with a spirit in the room take 1. At 0 the game ends.

To stand up needs free space of one scale.

### Rocks and use

The object under the pointer is the nearest polygon there. A rock reaches everything in view. The flag 30 lets the player go through a door that the rock hits, but not in rooms 16 and 21.

To use an object, each of its sizes is at most 5 × scale. The sum of the distances to its middle on the 3 axes, divided by the scale, is under 300.

### Spirits

The power of the spirits starts at 32 and grows by 1 in 2 minutes. The panel shows it × spirits left / all spirits. At 64 the game ends.

### Score

| For | Points |
|---|---|
| a room for the first time | 17500 |
| a key | 125000 |

The scripts give the others.

## The view

The view is 192 × 112. A point is at `96 + 120 x / z` and `56 - 112 y / z`. The original cuts polygons at the 4 edges of the view and at no near plane.

It puts the objects in order by pairs of neighbours, up to as many times as there are objects. When two boxes are apart on an axis, the one on the player's side is nearer.

Outside, the sky has the rows from the top to `53 - 11 × pitch`, and the ground the others. The new game has the horizon in the middle, at 56, where far things stand. In room 1 a picture of mountains, 128 × 18, moves 16 pixels for a step of yaw. Lightning comes at random after 10 to 73 seconds.

## The panel

| What | Place on the screen |
|---|---|
| name of the room, texts | x 88, y 176: 15 characters, 9 pixels each |
| keys | x 32, y 173, a key each 3 pixels from x 66 to the left |
| strength | x 32, y 151: a bar with a weight at both ends for each 4 |
| spirits | x 112, y 152: the marker is at the power and 1 |
| the eye | x 200, y 158: a picture for each command |
| flag | x 232, y 5: 4 pictures, one in 8 interrupts |

A picture has 5 bytes before it: width in bytes, rows, the mask of its last byte, and the size of one image.

A text has a byte before its characters. 1 moves it by half a character, and it then has one less.

## Riddles

The 9 pointers at 0x6CAA lead to a count and then the lines. A line has the distance from the last one on x and y, its length, and a text. A length of 255 is a row of stars.

## Sound

The list at 0x74A0 has 4 bytes for each sound: its steps, a start value of 2 bytes, and how many times. All sounds go through a copy of the ROM's beeper routine, at 0xC85C: a number n gives a half period of 4n + 120 T-states.

The steps are at 0x74DC, 4 bytes for each number. When the first byte is under 128, it is a count of groups. A group has a count, a change of the value v, and a length l. A tone has n = 7v - 30 and 208 l / v + 2 cycles. When the first byte is 0x81, there is one group: a count of 2 bytes, the cycles less 1, and the change of n itself.

A change of the speaker starts each tone after the time that the original takes to work it out: about 3300 T-states with groups, and 376 for 0x81.

| Sound | When |
|---|---|
| 1 | a spirit goes |
| 2 | water |
| 3 | a switch, a bump, a key on a menu |
| 4 | food, a drink |
| 5 | a throw |
| 6 | a fall |
| 7 | the way to another room |
| 8 | lightning, something breaks |
| 9 | the gate is down |
| 10 | a key |
| 11 | a lock opens |
| 12 | a step up or down |
| 13 | treasure, the end |
| 14 | a machine |

The scripts choose most of them. Sound 15 is in the list and nothing plays it.

## Faults of the original

- At a few corners the walk along the tops of things never ends, and the game stops. The new game has a limit there.
- The code at 0xBA23 looks at a byte of the ROM to decide whether a picture melts in after an object comes or goes. It wanted a flag. The new game always melts.
- A line at the lowest edge of the view is drawn one row under the picture.
