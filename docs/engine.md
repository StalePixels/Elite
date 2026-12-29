# The engine

How the parts fit. `docs/map.md` says what the original does. `src/game/state.h` is the state that all parts share, and `src/game/pages.h` has all pages.

## Parts

| Folder | Bank | What it does |
|---|---|---|
| `src/game/` | main memory | the loop, the state, the interrupt, `orig.c` to read the original's data, and what changes MMU slots |
| `src/flight/` | 17 | the rules in flight. Changes the state, never the screen |
| `src/view/` | 16 | the picture of space, in rows 0 to 127 of the hidden Layer 2 buffer. Reads the state, never changes it |
| `src/shapes/` | page 43 | makes the view's form of each ship from the original's data, once |
| `src/motion/` | page 24 | where each thing is at this moment, between two passes, for the view |
| `src/panel/` | 19 | the panel in rows 128 to 191: dials, scanner, compass, and all sprites. Reads the state |
| `src/screens/` | 18 | text printer, trade, shop, charts, status, data, galaxy, market, missions |
| `src/title/` | 22 | title, save and load, pause |
| `src/sound/` | main memory | the sound. The start makes samples from the original's code in pages 65 to 69. Every interrupt calls `sound_video`, which puts the next frame of them in the copper's list, and every step calls `sound_frame`, which starts what `sounds` asks for. The copper is the sound's alone |

Code calls into a bank only from main memory, with `sp_far16`. The loop in `src/game/loop.c` calls each part. A bank never calls another bank: it calls a stub in main memory.

## Time

The interrupt runs 50 steps a second, also at 60 Hz. Every `pass_length` steps the loop runs one pass of the rules, exactly as the original's pass. The original has no clock: it draws, then runs the next pass, so a fight goes slower than empty space. `length_find` in `src/flight/pass.c` gives each pass the time that the original takes for the same scene, and `docs/map.md` has these times. Between passes the view shows each thing moved on by `pass_step / pass_length` of its next pass, worked out from the turn rates of this moment. The rules can come to a slightly different state than this guess. The next pass then starts from the guess, not from the state, so nothing jumps. So motion and controls are smooth. `src/motion/` does this once for each picture and leaves the list `moved_t` in page 63. When a picture takes too long, steps are never lost: the loop runs passes until it has caught up, 3 at most.

`rnd()` is the original's random number, with the carry as a part of the state. A test gives the original the same numbers.

## The screen

- Layer 2 is in 256x192 mode with two buffers. Rows 0 to 127 are the view, rows 128 to 191 the panel, drawn once in both buffers.
- While the view is drawn, the four pages of rows 0 to 127 are in MMU 0 to 3. A pixel is at `y * 256 + x`. The interrupt then finds no RAM below 0x8000, so it uses none.
- The view fills with the DMA, so the interrupt must not use the DMA. While it fills the rows of a polygon the stack pointer is in a table and interrupts are off, for 0.7 ms at most.
- The view does not clear its buffer. Each buffer has a list of what was drawn in it, and the next picture takes only those things away. Sun and planet are drawn over the old ones, with a black ring for what sticks out. Whoever else draws in rows 0 to 127 calls `view_reset` after that.
- The tilemap, 40x32, lies over Layer 2 and has all texts. Its font is the original's, from the player's file. Column 4 is x 0 of Layer 2, row 4 is y 0. Map at 0x4000 and patterns at 0x6000 of bank 5. To write to it, main memory maps pages 10 and 11 in MMU 2 and 3.
- Hardware sprites are the sights, the points and sticks of the scanner, the compass, and the cursors of the charts. In flight they are sprites 0 to 28, with 4 bits a pixel, patterns 0 to 26 of that size (0 to 13 of 256 bytes) and entries 0 to 111 of the first sprite palette. `panel_setup` loads those once, so other sprites use what is above them. A sprite of 4 bytes in slots 0 to 28 would move the bytes of those after it: hide with bit 6 of attribute 3 set.

## Colours of Layer 2, set `game`

| Index | Use |
|---|---|
| 0 | space, black |
| 1 to 15 | stars, lasers, sun, planet, fire, rings, marks |
| 16 to 127 | hulls: material m has 4 shades from 16 + 4 * m, dark to light |
| 128 to 191 | the panel |
| 192 to 223 | charts and screens |
| 227 | transparent |

The loading screen has its own set of 256.

## Filled ships

At the start `shapes_make` turns each ship of the original into a list of faces: normal, distance of the face, material, and its corners in order, clockwise from outside. In flight, a face shows when its normal points at us. The faces of these ships do not hide each other, because the ships are convex, so their order is free. An edge with a loose end is a spike, a barrel or a fin: it is drawn before the hull when both faces beside it are hidden, else after it. Ships are drawn from the farthest to the nearest. Light comes from above, left and behind us, and gives a face one of 4 shades.

A corner is worked out when a face that shows first needs it. A face across the edge of the view is cut in space, before the projection, so a corner behind us or far outside is never projected. `src/view/geom.asm` has the format of a ship and `src/shapes/shapes.c` the material of each face.

## Texts and screens

`src/screens/text.c` prints every text of the original by its number, with the original's codes. `say()` of `src/screens/say.h` is the printer for the other banks. A colour is a `TINT_` of `tint.h`: a character has one, and Layer 2 shows behind it.

A screen draws its ground in the hidden buffer, shows it, and then writes its texts. What trade does to the state is in `trade.c` and draws nothing. Buy, sell and equip keep the program until the player leaves them. All others return, and `screen_step` moves the cursor of the charts.

The cursor is sprite 127, with the 4-bit patterns 120 and 121 and the colours from 240 on. The panel has other ones.

## Files of a commander

A save is `NAME.ELI` in the folder of the NEX: `ELI` and 1, the 0x66 bytes of the original's commander, and a check value of 2 bytes. A name of 9 or 10 characters goes on in the extension, after a `C`. The file is written as `ELITE.TMP` first and then takes the place of an older one. A load with no name takes the first `.ELI` in the folder. What is loaded or saved is also what the next new game starts with, at 0xA910.
