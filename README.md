# diamond-mine

A game for the [CHGame](https://github.com/bateske/CHGame) handheld (CH32X035 RISC-V, 128x128 LCD).
It starts from the official `Hello` example.

## How to play

You bought a narrow but very long plot; you can only afford its first metres, and the diamonds lie at its far end.
Drills mine the ore under them (coal, iron, copper, silver, diamonds), belts carry it to a ramp of the loading bay at
the top, and the bay sells everything it gets. Contracts pay a bonus; a smelter turns ore into bars worth more, and
silver must go through a crusher first (each machine tells what an ore is for when the first drill goes on it); a
splitter shares one belt out to its left and right. The shop sells machines, faster belts and the next rows of
land; the mine keeps working while it is open. Selling the first diamond wins.
Rocks block the land under them until late in the game, when the shop sells dynamite: pick it in the hotbar and
press A on a rock to blow it up.

The game starts on a title screen, with a small mine at work behind it. START goes on with the saved game
(*Continue*), or starts a new one if there is none (*Start game*).

| Button | In the game | In the shop / the menu / a message |
|---|---|---|
| D-pad | move the cursor (it stops at the edges; held, it moves on by itself, faster and faster) | pick a row / an option |
| B | build the selected machine (or remove, on the REM slot) | buy / pick in the menu |
| hold B + D-pad | lay a line of belts, each pointing the way you go (on REM: remove along the way) | |
| A | rotate the machine under the cursor | close the shop / close the menu / next |
| SELECT | next machine in the hotbar | |
| START | open the shop (after the first money) | close the shop / the menu |
| hold START (0.5 s) | open the menu: *Save game*, *Alt mode*, *Swap A/B*, *Sound*, *Music*, *New game* | |

The game saves itself in flash (`save::` of CHGame, magic `DMIN`): when the shop closes, and once a minute while
something changes. It keeps the progress and the machines with their directions; items on belts start empty.
There is no limit on machines but the plot itself: every cell without a rock can have one.
*Save game* in the menu saves at once; *New game* (B twice) starts over.

*Swap A/B* (in the menu, kept in the save) turns A and B round everywhere: A builds and buys, B rotates and closes.

*Sound* (in the menu, kept in the save) turns all sound on or off; *Music* only the tune in the background.

*Alt mode* (in the menu, kept in the save) shows what the machines are doing: a green bar along the bottom of a
drill, smelter or crusher for the item in the works, and a red dot in the corner of one whose output is stuck
(a drill, smelter, crusher or splitter with nowhere to put its item).

The game code is in `DiamondMine/src/`: `game/` (money, stock, contracts, story, items, sounds), `map/`, `entities/`
(drill, conveyor, splitter, ramp; smelter and crusher share `EntityProcessor`) and `ui/` (title screen, cursor and hotbar, messages, shop, menu).

## Prerequisites

- Arduino IDE 2.x (its bundled `arduino-cli` is used), or `arduino-cli` on PATH (`brew install arduino-cli` on macOS)
- Python 3, only for `scripts/web.sh --serve` (the local web preview)
- Windows: Git for Windows (Git Bash)
- macOS on Apple Silicon: Rosetta 2. The CHGame RISC-V compiler only ships as an Intel binary for macOS:

  ```bash
  softwareupdate --install-rosetta --agree-to-license
  ```

## Setup (once)

```bash
bash scripts/setup.sh
```

This adds the CHGame board URL, installs the `CHGame:ch32v` core (RISC-V toolchain + CHGame libraries)
and generates the IntelliSense config (see below).

## Build

```bash
bash scripts/build.sh          # compile for Rev1 -> build/DiamondMine.ino.bin (.hex/.elf/.chg)
bash scripts/build.sh rev0     # compile for the legacy Rev0 board
```

VS Code: **Ctrl+Shift+B** (**Cmd+Shift+B** on macOS) builds. The sprite and scene headers the
build uses are written by the CHGame UI Designer extension when you save (see [Sprites](#sprites)).

## VS Code extensions

The workspace recommends these in `.vscode/extensions.json`, so VS Code offers to install them when you open the folder:

| Extension | What for |
|---|---|
| [CHGame Emulator](https://marketplace.visualstudio.com/items?itemName=devchew.chgame-emulator) (`devchew.chgame-emulator`) | runs the game inside VS Code and reloads it after each build ([below](#emulator-vs-code)) |
| [CHGame UI Designer](https://marketplace.visualstudio.com/items?itemName=devchew.chgame-designer) (`devchew.chgame-designer`) | edits the sprites and the UI scenes, and writes their headers ([below](#sprites)) |
| [C/C++](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools) (`ms-vscode.cpptools`) | IntelliSense for the sketch and the CHGame libraries ([below](#intellisense-vs-code)) |

Tasks (*Terminal > Run Task*): *CHGame: Setup*, *CHGame: Build*, *CHGame: Web preview*.

## Sprites

Sprites are `.chgspr` files in `sprites/`, edited in VS Code with the
[CHGame UI Designer](https://marketplace.visualstudio.com/items?itemName=devchew.chgame-designer) extension:
open one and it shows in a pixel editor (pencil, fill, line, rectangles, picker, mirrored drawing, flip, turn,
outline, animation frames with onion skin, `.r4` turns, resizing). Saving a sprite writes the headers in
`DiamondMine/src/sprites/`. They are generated: don't edit them. The settings are in `chgame.ini`, under `[sprites]`.

- **CHGame: New Sprite** (or right-click a folder in `sprites/` > *New Sprite*) makes one.
- Sprites directly in `sprites/` go into `sprites.h`, together with the palette.
- Each folder in `sprites/` gets its own header: `sprites/conveyor/*.chgspr` becomes `conveyor.h`.
  Include only the headers you need. A folder header includes `sprites.h` itself.
- The file name gives the C name: `drill.chgspr` becomes `SPR_DRILL`, with `SPR_DRILL_W` and `SPR_DRILL_H`.
  C names must be unique across all folders (a duplicate shows in *Problems*). Rename a sprite with
  **CHGame: Rename Sprite** (or rename the file): the scenes that use it follow.
- *Kind* in the editor: `single`; `r4`, the four turns of a square sprite (`SPR_CONVEYOR[4]`: as drawn, then 90, 180
  and 270 degrees clockwise; draw only one direction); `frames`, an animation (`SPR_CONVEYOR_R[8]` and
  `SPR_CONVEYOR_R_FRAMES`; pick the frame yourself, for example from `chgame.frameCount`).
- Some directions have no sprite of their own, to save flash: the game draws another one mirrored. Belts to or from the
  left, and the splitter, smelter and crusher facing left, are the ones for the right; the belt and the crusher facing
  down are the ones facing up.
- Draw tiles 16x16, the map grid. Other sizes work too. Index 15 is transparent.
- A PNG from elsewhere: right-click it > **Import PNG as Sprite** (`x.r4.png` and `x.f8.png` give `r4` and 8 frames).
- **CHGame: Regenerate Sprite Headers** writes them all again.

### Palette

The screen shows 16 colours at a time. The palette is `sprites/diamond-mine.hex` (`palette=` in `chgame.ini`),
a Lospec `.hex` file (one `RRGGBB` a line). The sprite editor draws with it:

| # | Colour | Use | # | Colour | Use |
|---|---|---|---|---|---|
| 0 | `000000` | black, outlines | 8 | `cc6633` | rust, iron ore |
| 1 | `ffffff` | white, text | 9 | `ffcc22` | gold, arrows |
| 2 | `222233` | dark slate, shadows | 10 | `dd2233` | red |
| 3 | `444455` | stone | 11 | `44aa44` | green |
| 4 | `777788` | grey | 12 | `66eeff` | diamond |
| 5 | `bbbbcc` | light grey, metal | 13 | `2266dd` | blue |
| 6 | `332211` | dark earth | 14 | `113366` | dark blue |
| 7 | `775533` | earth, wood | 15 | `ff00ff` | **transparent**: don't draw with it |

Every channel is `00`, `11` ... `ff`, so the panel's 12-bit colours (RGB444) show each colour exactly.
Keep index 0 black and index 1 white. If you change the palette, keep 16 colours and RGB444 values;
the headers are written again when the file is saved.

### In the code

The headers hold the bitmaps for `gfx_blit()` (4 bpp, 128 bytes for a 16x16 tile); `sprites.h` also holds
the palette, `SPRITE_PALETTE`. It does not apply the palette: the sketch does that in `setup()`.

```cpp
#include "src/sprites/sprites.h"     // from the sketch folder
#include "src/sprites/conveyor.h"    // sprites/conveyor/*.chgspr

pal::init(SPRITE_PALETTE);                                                    // setup()
gfx_blit(SPR_STONE, x, y, SPR_STONE_W, SPR_STONE_H, -1);                      // opaque tile
gfx_blit(SPR_DRILL, x, y, SPR_DRILL_W, SPR_DRILL_H, SPRITE_TRANSPARENT);      // with see-through pixels
gfx_blit(SPR_CONVEYOR[dir], x, y, SPR_CONVEYOR_W, SPR_CONVEYOR_H, -1);        // a .r4 sprite, dir 0..3
```

## Sound and music

`DiamondMine/src/audio/AtmSynth.cpp` is a port of [ATMlib](https://github.com/Team-ARG-Museum/ATMlib) (BSD-3, `LICENSE.ATMlib`
beside it): a pulse, a square, a triangle and a noise voice, mixed in software, plus a voice for the sound effects.
It takes the buzzer's timer and TIM3, so don't use the library's `audio::sfx()` or `audio::music()` with it.

- The music is written in `scripts/song.py`; `python3 scripts/song.py` turns it into `src/audio/song.h`.
- A song from an ATMlib (version 1) tracker plays too: set `ATM_ALL_COMMANDS` to 1 in `AtmSynth.h` (about 550 B of flash).
- The effects are step lists in `src/game/Sounds.cpp`.

## UI scenes

Screens, menus and overlays are `.chgscr` files in `scenes/`, edited with the same extension. You place sprites,
text and shapes (pixels, lines, rectangles, rounded rectangles, circles, ellipses, dithered areas) on the 128x128
screen, and it writes the drawing function: plain `gfx_*` calls. **CHGame: New Scene** makes one.

- Saving a scene writes `DiamondMine/src/ui/scenes/<name>.h` (`[scenes]` in `chgame.ini`).
- Undo / redo, save and git work as with any file; *Reopen Editor With… > Text Editor* shows the JSON.
- **Selecting**: drag over empty space to select several elements, Shift+click to add or remove one, Ctrl+A for all.
  Move, align, recolour, cut, copy and paste them together.
- **Sprites** are the project's `.chgspr`; ✎ on one opens it in the sprite editor, and the scene follows its changes.
- **Fonts** are the GFXfont fonts of the installed CHGfx library, plus the built-in 5x7.
  The preview draws pixels as CHGfx does, so the screen in the editor matches the device.
- **Background**: an image, such as an emulator screenshot, or another scene to draw under this one. Use it to design
  a bar or a menu over the game screen. The background never goes into the code.
- **Parameters**: set *from param* on a text to make it a `const char *` argument of the function (the text is only the
  preview), or on an animated or `.r4` sprite to pick its frame with an `int` argument. *offset* adds `int ox, int oy`,
  so you can draw the scene anywhere.

```cpp
#include "src/ui/scenes/bottom_bar.h"   // from the sketch folder
drawBar(tileName, entityName);          // in the draw part of loop()
```

The function expects the scene's default font to be set (`setup()` sets `CHGfx_Tiny3x5`). Text in another font
switches the font and then switches back.

## Emulator (VS Code)

The game runs in the [CHGame Emulator](https://marketplace.visualstudio.com/items?itemName=devchew.chgame-emulator)
extension for VS Code (`devchew.chgame-emulator`, recommended by the workspace in `.vscode/extensions.json`).
It is configured in `chgame.ini` (`[emulator]`): it runs `build/DiamondMine.ino.chg` on the Rev1 board and reloads it after
every build, so just press **Ctrl+Shift+B** / **Cmd+Shift+B** and watch it restart.

## IntelliSense (VS Code)

With the C/C++ extension (`ms-vscode.cpptools`), `scripts/setup.sh` generates `.vscode/c_cpp_properties.json`
from the compilation database of arduino-cli: the CHGame core, its libraries, the defines and the RISC-V
compiler, so completion and go-to-definition work in `DiamondMine.ino`. The file holds paths of your machine and
is not committed. Re-run it after updating the core, adding a library or switching boards:

```bash
bash scripts/intellisense.sh       # or rev0
```

## Web version (GitHub Pages)

Every push to `master` builds the game and deploys it with the
[web build of CHGame Emulator](https://github.com/joyrider3774/chgame_emulator) to GitHub Pages
(`.github/workflows/page.yml`). In the repository settings, set *Pages > Source* to *GitHub Actions*.

To preview it locally:

```bash
bash scripts/web.sh --serve    # build, assemble _site/, serve on http://127.0.0.1:8000/
bash scripts/web.sh --no-build # assemble _site/ from the last build
```

To flash a real device, open `DiamondMine/DiamondMine.ino` in Arduino IDE, pick *CHGame Boards > CHGame Rev1*
and press Upload.

## Emulator controls (web version)

| Console | Keyboard |
|---|---|
| D-pad | Arrows / WASD |
| A / B | X or Space / Z |
| START / SELECT | Enter / Right Shift or Backspace |

F2 reset, P pause, hold Tab to fast-forward, F10 screenshot, F11 fullscreen.
