# Elite Enhancer

A mod for the ZX Spectrum Next of Elite for the 128K Spectrum, by David Braben and Ian Bell, published by Firebird. The ships are solid and shaded instead of wire frames, space moves smoothly, and the panel and all screens have colours. The game plays as the original does. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/pirates.png" width="256" height="192" alt="Six pirates in front of a planet"> <img src="docs/screenshots/docking.png" width="256" height="192" alt="The slot of the station, on the way in"> <img src="docs/screenshots/chart.png" width="256" height="192" alt="The chart of the near systems">

## Get the game

The game is on SPUN, the Next's package manager: [Elite Enhancer](https://spun.nextbestnetwork.com/catalogue/ej03n6). On a Next with SPUN:

```
.spun get ej03n6
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/ej03n6/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/elite](https://www.stalepixels.com/dev/spooge/elite/).

## Start it

Open `Elite.nex` in the NextZXOS Browser. The first run downloads the original tape file through the Next's WiFi and saves it as `ELITE128.TAP`, beside the NEX. Later runs need no network. You can also put the file there yourself: 47911 bytes, CRC32 `E3EE9E8E`. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card.

On the title, press Y to load a commander, or any other key to go on. Then press SPACE to fly with the keys, or use the joystick you want to fly with:

- Kempston, in port 1: left, or the button.
- Sinclair: left, which is the key 6.
- Cursor: left, which is the key 5.

## Keys

| In flight | |
|---|---|
| N, M | roll |
| S, X | pitch |
| SPACE, SYMBOL SHIFT | faster, slower |
| A | fire the laser |
| T, F, U | arm, launch and disarm a missile |
| E | E.C.M. |
| W | energy bomb |
| Q | escape pod |
| C | docking computer, near the station |
| J | in-system jump |
| H | hyperspace to the system you chose on a chart |
| G and H together | galactic hyperspace |
| 1, 2, 3, 4 | front, rear, left and right view |
| CAPS SHIFT | pause |

| In the station | |
|---|---|
| 1 | launch |
| 2, 3, 4 | buy cargo, sell cargo, equip ship |
| SYMBOL SHIFT | load or save a commander |

| At any time | |
|---|---|
| I, O | galactic and short-range chart |
| P | data on the chosen system |
| K | market prices |
| L | status |
| ENTER | inventory |

On a chart, N, M, S and X move the cursor. D goes to the nearest system and shows its distance, B goes back to your own system, and R finds a system by name.

In the pause, these keys change how the game works. S and Q turn the sound on and off. D is for the ship that levels out by itself, and R for the opposite key that stops a turn at once: both are on at the start. Y swaps up and down, B swaps all directions, and K changes between the keys and the joystick. SPACE goes on, and 1 ends the game.

## How to begin

You start at Lave with 100 credits, a pulse laser and a full tank. Buy food or textiles, choose an industrial system within 7 light years on the short-range chart, launch, and press H. To dock, fly to the front of the station, the side with the slot, and go in slowly with the slot in the middle of your view. A bad approach destroys the ship.

A commander is saved as a file with the ending `.ELI`, in the folder of the NEX.

## Build

You need Docker, with the image `z88dk/z88dk:latest`, git and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

`make` builds `build/debug/Elite.nex` and `make release` builds `build/release/Elite.nex`. The build does not need the original tape file. The tools for the pictures do, in `original/`, and they need Pillow.

`AGENTS.md` and `docs/engine.md` explain the engine, `docs/map.md` the original, and `test/README.md` the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
