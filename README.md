# Living Grid

(working title)

Ambient music that writes itself, with a grid of 64 squares that live and die to it, a bit like Conway's Game of Life. Leave it running, or bend the sound and picture with the sticks and buttons. For Android phones, tablets and TVs, and for the R36S handheld (Knulli).

**State:** version 0.8, an early test. It has been tried on a PC, on an emulated phone and TV, and on an emulated ARM processor, but not yet on a real phone, TV or R36S.

**Download:** the [Releases page](https://github.com/Znidz/living-grid/releases) has the Android app and the R36S zip.


## On the web

`docs/index.html` is the whole of Living Grid as one page, for a phone, a computer or a television's browser: every look and mood, touch, mouse, keyboard and controller. It uses the same engine and the same picture code as the app. To rebuild it, run `preview/build.sh`, then `web/build.sh` (the page round it is `web/page.html`). With GitHub Pages set to the `docs` folder it is a website that can be added to the home screen and opens without a connection. The lettering is the app's, made into a web font by `web/font.py`.

## Install on Android

Download `Living-Grid-Android.apk` on the device and open it. Android asks once to allow installs from your browser. It needs Android 7 or later. The grid fits itself to the screen, whether that is an upright phone, a sideways phone or a big TV.

| | Phone or tablet | TV remote |
| --- | --- | --- |
| Play a square | Touch it | Arrows, then OK |
| Tone and activity | Drag one finger | Left stick of a game controller |
| Speed and space | Drag two fingers | Right stick of a game controller |
| Menu | Touch, then MENU | Back |

To leave, use Home, or QUIT in the menu. UPDATE in the menu looks for a newer version on GitHub when you choose it, and choosing it again installs it. The app uses the internet for nothing else.

## Install on the R36S

1. Download `Living-Grid-R36S.zip` and unzip it.
2. Copy `Living Grid.sh` and the `livinggrid` folder into `roms/ports` on the card.
3. Refresh the games list and open Ports > Living Grid.

The buttons are listed in [pack/README.txt](pack/README.txt). SELECT > SPEED TEST takes 2 minutes and writes its results to `livinggrid/log.txt`.

## What is here

| Path | What it is |
| --- | --- |
| `src/main.c`, `src/shaders.h`, `src/looks.h` | The program: squares, looks, effects, menu, buttons |
| `src/engine/` | GROOVE-36's Ambient engine with small changes. `still.c`, `more.h` and `studio.h` add thirteen moods, from Pacific to Dawn Cassette. How each looks is in `src/moods.h` |
| `android/` | The Android app: a thin layer round the same program. GitHub builds it and tries it in an emulated phone and TV |
| `pack/` | What goes in the zip besides the program |
| `preview/` | The browser version. Open `preview/index.html` |
| `earlier/`, `preview/earlier-scenes/` | Ideas that were tried and set aside |

## Build

On Linux, with `pip install ziglang` and the SDL2 and GLES2 development packages:

    ./build.sh            # the R36S zip
    ./build.sh pc         # a version for this computer: ./living-grid-pc --window
    ./preview/build.sh    # preview/index.html
    android/build.sh      # the Android app; needs the Android SDK and NDK
    PLAY=1 android/build.sh   # the same for Google Play: no UPDATE, no internet, and an .aab

## Licence

GPL-3.0-or-later. See [LICENSE](LICENSE) and [CREDITS.md](CREDITS.md).

## Publishing

The version number on `main` is the published one. When a new number in `src/main.c` reaches `main`, GitHub builds and tests everything and then makes the release. Before that, run `./build.sh` for the R36S zip and say what is new in `docs/release-notes.md`. Try things on a `claude/` branch: those are built and tested, never published.
