# Living Grid

(working title)

Ambient music that writes itself, with a grid of 64 squares that live and die to it, a bit like Conway's Game of Life. Leave it running, or bend the sound and picture with the sticks and buttons. For the R36S handheld (Knulli) first, with Android planned.

**State:** version 0.1, a first test. It runs on a PC and on an emulated ARM processor. It has not been tried on a real R36S yet.

## Install on the R36S

1. Download `Living-Grid-R36S.zip` and unzip it.
2. Copy `Living Grid.sh` and the `livinggrid` folder into `roms/ports` on the card.
3. Refresh the games list and open Ports > Living Grid.

The buttons are listed in [pack/README.txt](pack/README.txt). SELECT > SPEED TEST takes one minute and writes its results to `livinggrid/log.txt`.

## What is here

| Path | What it is |
| --- | --- |
| `src/main.c`, `src/shaders.h` | The program: squares, looks, effects, menu, buttons |
| `src/engine/` | GROOVE-36's Ambient engine with small changes. `still.c` adds the Pacific and Tapes moods |
| `pack/` | What goes in the zip besides the program |
| `preview/` | The browser version. Open `preview/index.html` |
| `earlier/`, `preview/earlier-scenes/` | Ideas that were tried and set aside |

## Build

On Linux, with `pip install ziglang` and the SDL2 and GLES2 development packages:

    ./build.sh            # the R36S zip
    ./build.sh pc         # a version for this computer: ./living-grid-pc --window
    ./preview/build.sh    # preview/index.html

## Licence

GPL-3.0-or-later. See [LICENSE](LICENSE) and [CREDITS.md](CREDITS.md).
