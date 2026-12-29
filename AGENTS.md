# Elite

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
- `make` builds `build/debug/Elite.nex`. `make release` builds `build/release/Elite.nex`,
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

## How this game works

Read `docs/engine.md` for the engine and `docs/map.md` for the original: its
file, state, rules, screens, sounds and faults. `src/game/state.h` is the state
that all parts share, `src/game/pages.h` has every page above 23, and
`src/game/parts.h` is what each part gives to the loop.

- **The rules are the original's.** A pass of `src/flight/` does exactly what a
  pass of the original's main loop does, faults too. A change there must keep
  `test/flight/lockstep.py` without a difference.
- **Rules and pictures are apart.** The rules run once in `pass_length` steps
  of 1/50 s. The view and the scanner show everything moved on into the next pass.
  They read the state and never change it.
- **Only main memory calls a bank.** `src/game/loop.c` calls every part. A bank
  never calls another one, and a public name is the only one in the whole game.
- **The interrupt** does the clock, the keys and turn rates, and the sound. It
  uses no memory below 0x8000 but a window in slot 3 that it puts back, never the
  DMA, and never the SD card. The view has Layer 2 in slots 0 to 3 while it
  draws, and its fill keeps interrupts off for less than 1 ms at a time, because
  the copper's samples need the interrupt on time.
- **`src/view/view.lst` has an order.** `tables.asm` is first, because its tables
  start at multiples of 256 and the linker does not keep an ALIGN in a bank.
- **Who draws in rows 0 to 127** of Layer 2 calls `view_reset` before the next
  picture of space. The view only takes away what it drew itself.
- **No text of the original in the source.** A text has a number, and the printer
  in `src/screens/text.c` reads it from the player's file.
- `tools/art/palette.py` makes the palette `game`. Its tables say which part has
  which indexes. `tools/art/loading.py` and `tools/art/panel.py` paint the
  loading screen and the panel over the original's pixels.
- **Frame rate.** Most scenes have a picture on every frame. A planet that stands
  still stays in the buffers (`world_hurt` in `src/view/sky.c`); one that moves,
  or that a ship was in front of, is drawn again and takes about 18 ms. The rules
  bring no new ships near a planet, so many ships before a large one are rare.
- **The speed of the rules** is `pass_length`, which `length_find` in
  `src/flight/pass.c` finds for each pass. It is the original's own time for the
  same scene, so a fight with many ships goes slower than empty space. This is
  meant. The pictures have a rate of their own.
- `tools/map/check.py` decodes the whole original through `tools/map/map.json`.
- `test/README.md` has the tests and what each needs.
