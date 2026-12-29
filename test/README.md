# Tests

Most tests run the original's own code, from the player's tape file, beside the game and compare the two. They need the file in `original/`, Python 3.11 or later with the modules `z80` and `Pillow`, and clang. Those that run on the Next also need an emulator with its harness: MAME's `tbblue` driver, NextZXOS on an SD card image, and `run.py` of pinesy-harness. The first lines of each script name the variables that it needs, and a script says which one is missing.

## On this computer

| Test | What it does |
|---|---|
| `flight/run.sh [seed] [flights] [passes]` | random flights with the same keys and random numbers in both programs. The whole state is the same after every pass: fights, missiles, docking, jumps, missions |
| `screens/run.sh [group]` | all systems of all galaxies, markets, trade, texts and screens, character by character |
| `../tools/map/check.py` | decodes the whole original through `tools/map/map.json` |

## On the Next, one part at a time

`part.sh NAME` builds `flight`, `view`, `panel`, `screens` or `sound` alone, with `next/NAME_main.c` as its `main.c`, in `build/parts/NAME`.

| Test | What it does |
|---|---|
| `flight/next.sh` | the rules in the NEX against the same C code on this computer, and the time of a pass |
| `view/test_shapes.py` | all types of ships against exact maths |
| `view/test_motion.py` | the motion between two passes joins with the original's own movement |
| `view/test_scenes.py`, `view/test_random.py` | nothing is left behind in the buffers, nothing is drawn outside the view, and the time of a picture |
| `view/sheet.py` | pictures of all ships, to look at |
| `panel/run.sh` | dials, scanner, compass and sights |
| `next/screens.sh` | the tilemap of each screen, and commanders on the SD card |
| `sound/run.sh` | each sound against the original's speaker, at 50 and 60 Hz. It writes WAV files of both |

## The whole game

`boot/boot.scn` and `boot/download.scn` are scenarios for `run.py`: the loading screen, and the first download, which needs the network and real speed. `ELITE` is the full path of the project.

`next/game.py SCRIPT` plays the game by a script of keys, takes pictures, logs variables, and counts the pictures in each second. The scripts are in `plays/`, and the first line of each says what it shows. `GAME_60=1` runs one at 60 Hz.

## After a change

| Changed | Run |
|---|---|
| `src/flight/` | `flight/run.sh`, then `flight/next.sh` |
| `src/view/`, `src/motion/`, `src/shapes/` | the tests in `view/` |
| `src/screens/`, `src/title/` | `screens/run.sh` with the group, then `next/screens.sh` |
| `src/panel/` | `panel/run.sh` with the name |
| `src/sound/` | `sound/run.sh` |
| `src/game/` | the plays that use it |
