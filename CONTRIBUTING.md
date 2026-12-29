# Contributing to Diamond Mine

How to build, change and deploy the games. What they are and how to play them: [README.md](README.md).

It is written for the [CHGame](https://github.com/bateske/CHGame) handheld (CH32X035 RISC-V, 128x128 LCD) and
starts from the official `Hello` example.

## Code

| Folder | What is in it |
|---|---|
| `lib/MineCore/` | what the games share: `entities/` (drill, conveyor, splitter, ramp; smelter and crusher share `EntityProcessor`), `map/`, `audio/`, `sprites/`, `game/` (items, sounds, the machines in a save) and `ui/` (title screen, cursor and hotbar, messages, menu) |
| `games/DiamondMine/` | the story: money, stock, contracts, land, dynamite, the shop |
| `games/DiamondMineChallenges/` | the challenges: the plots, the design and the run, stars and records; `src/card/` is the SD card |

A game includes the shared code as `<mine/map/Map.h>`. What the shared code needs from the game is declared in
`mine/Hooks.h`, and each game defines it: `gameDeliver`, `beltSpeed`, `gameBuild` and `gameDemolish`. It also defines its
menu (`MENU`, see `mine/ui/Menu.h`).

**A change in `lib/MineCore/` changes both games:** build and try both. Their saves depend on it, too: the numbers of the
machines (`ENTITY_*`) and `SavedMachines` must stay as they are.

Each game saves itself in flash (`save::` of CHGame), without the items on belts. The story (magic `DMIN`) keeps the progress,
the settings and the machines. The challenges (magic `DMCH`) keep the settings, the records and the machines of the
challenge opened last. A console has room for two records in all, shared by every game on it, so playing one for long
can push out the save of the other.

## Challenges

They are in `games/DiamondMineChallenges/src/game/Challenges.cpp`: a name, what to deliver and how much, the plot, and the cost and the time
that earn the stars. The plot is drawn in characters, 8 a row, up to 22 rows; its size follows from the drawing.

- Add new ones at the **end** of `CHALLENGES`, up to `MAX_CHALLENGES`: the records are saved by number. To reorder or remove
  some, bump `SAVE_VERSION` in `SaveGame.cpp`, which drops everybody's records.
- `bash scripts/test.sh` plays all of them on your computer with the game's own code. It fails if one cannot be done or a
  star cannot be earned, and tells the cheapest and the fastest mine it found; `-v` draws them. The fast one comes from a
  random search, so a good player may beat it.
- Never change the plot of a challenge that has been released: mines on SD cards are kept without the plot they stand on.

### Mines on the SD card

Each finished mine is a file `DMINE/WW-NNNNN.TXT`: the number of the challenge, then of the mine. It is text, one block of
the card at most (512 bytes), written and read by `src/game/MineFile.cpp`:

```
DMINE 1
02 Coal rush
cost 31
time 2022
. . . . . b^. . 
. . . . . b^. . 
. . . . . D^. . 
```

The first line is the version of the format, the time is in tenths of a second. Then comes the plot, two characters a cell:
the machine (`b` conveyor, `D` drill, `S` smelter, `C` crusher, `Y` splitter) and where it faces (`^ > v <`); `. ` is an
empty cell. Somebody may have edited the file, so all of it is checked when it is read, and the cost is counted anew.

- `src/card/` is a changed copy of CHSd, the read-only library of the CHGame package (MIT, see its `NOTICE`), with writing
  added. What is new is written first and gets its name last, so a card pulled out half way costs at most two free clusters.
- The card shares its bus with the screen: use it only from `updateCard()`, between `gfx_wait()` and the next flush.
- `bash scripts/test.sh` saves mines to pretend cards in several formats, pulls them out after every block, and checks the
  file system each time (also with `fsck_msdos` or `fsck.fat`, if there is one). It does not cover `SdSpi.cpp`: after a
  change there, try it in the emulator and on a console, with a card that has nothing of value on it.
- Keep the program under 50,432 bytes, or only one of the two save pages is left.

## Prerequisites

- Arduino IDE 2.x (its bundled `arduino-cli` is used), or `arduino-cli` on PATH (`brew install arduino-cli` on macOS)
- Python 3, only for `scripts/web.sh --serve` (the local web preview) and `scripts/web_sprites.py`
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
bash scripts/build.sh                  # both games for both boards -> build/<game>/<board>/, .bin (.hex/.elf/.chg)
bash scripts/build.sh story rev1       # one game, one board: story or challenges, rev1 or rev0
bash scripts/test.sh                   # play every challenge and test the SD card code on this computer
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
`lib/MineCore/src/mine/sprites/`. They are generated: don't edit them. The settings are in `chgame.ini`, under `[sprites]`.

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
#include <mine/sprites/sprites.h>
#include <mine/sprites/conveyor.h>   // sprites/conveyor/*.chgspr

pal::init(SPRITE_PALETTE);                                                    // setup()
gfx_blit(SPR_STONE, x, y, SPR_STONE_W, SPR_STONE_H, -1);                      // opaque tile
gfx_blit(SPR_DRILL, x, y, SPR_DRILL_W, SPR_DRILL_H, SPRITE_TRANSPARENT);      // with see-through pixels
gfx_blit(SPR_CONVEYOR[dir], x, y, SPR_CONVEYOR_W, SPR_CONVEYOR_H, -1);        // a .r4 sprite, dir 0..3
```

## Sound and music

`lib/MineCore/src/mine/audio/AtmSynth.cpp` is a port of [ATMlib](https://github.com/Team-ARG-Museum/ATMlib) (BSD-3, `LICENSE.ATMlib`
beside it): a pulse, a square, a triangle and a noise voice, mixed in software, plus a voice for the sound effects.
It takes the buzzer's timer and TIM3, so don't use the library's `audio::sfx()` or `audio::music()` with it.

- The music is written in `scripts/song.py`; `python3 scripts/song.py` turns it into `mine/audio/song.h`.
- A song from an ATMlib (version 1) tracker plays too: set `ATM_ALL_COMMANDS` to 1 in `AtmSynth.h` (about 550 B of flash).
- The effects are step lists in `mine/game/Sounds.cpp`.

## UI scenes

Screens, menus and overlays are `.chgscr` files in `scenes/`, edited with the same extension. You place sprites,
text and shapes (pixels, lines, rectangles, rounded rectangles, circles, ellipses, dithered areas) on the 128x128
screen, and it writes the drawing function: plain `gfx_*` calls. **CHGame: New Scene** makes one.

- Saving a scene writes `lib/MineCore/src/mine/ui/scenes/<name>.h` (`[scenes]` in `chgame.ini`).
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
#include <mine/ui/scenes/bottom_bar.h>
drawBar(tileName, entityName);          // in the draw part of loop()
```

The function expects the scene's default font to be set (`setup()` sets `CHGfx_Tiny3x5`). Text in another font
switches the font and then switches back.

## Emulator (VS Code)

The game runs in the [CHGame Emulator](https://marketplace.visualstudio.com/items?itemName=devchew.chgame-emulator)
extension for VS Code (`devchew.chgame-emulator`, recommended by the workspace in `.vscode/extensions.json`).
It is configured in `chgame.ini` (`[emulator]`): it runs the story, `build/story/rev1/DiamondMine.ino.chg`, on the Rev1 board (change `rom_path` for the challenges) and reloads it after
every build, so just press **Ctrl+Shift+B** / **Cmd+Shift+B** and watch it restart.

## IntelliSense (VS Code)

With the C/C++ extension (`ms-vscode.cpptools`), `scripts/setup.sh` generates `.vscode/c_cpp_properties.json`
from the compilation database of arduino-cli: the CHGame core, its libraries, the defines and the RISC-V
compiler, so completion and go-to-definition work in the sketches. The file holds paths of your machine and
is not committed. Re-run it after updating the core, adding a library or switching boards:

```bash
bash scripts/intellisense.sh       # or: rev0, rev1 challenges
```

## Web version (GitHub Pages)

Every push to `master` builds both games and deploys them with the
[web build of CHGame Emulator](https://github.com/joyrider3774/chgame_emulator) to GitHub Pages
(`.github/workflows/page.yml`). In the repository settings, set *Pages > Source* to *GitHub Actions*.

To preview it locally:

```bash
bash scripts/web.sh --serve    # build, assemble _site/, serve on http://127.0.0.1:8000/
bash scripts/web.sh --no-build # assemble _site/ from the last build
```

The page is in `web/`, plain HTML, CSS and JavaScript:

- `index.html` and `style.css`: the landing page and the look of the player. It shows the story, or the challenges with
  `?game=challenges`; `data-only="story"` or `"challenges"` marks what belongs to one of them. `scripts/web.sh` replaces the `@...@` marks
  with versions and copies the `screenshots/` the page uses.
- `player.js`: starts the emulator after a click on *Play* and turns the on-screen buttons into its keys. On a touch
  screen the game opens over the whole window.
- `stats.js`: sends page and game events to Umami, only from `devchew.github.io`. It reads the progress (shop, contracts,
  land, win) from the save of the story: after changing its `SAVE_VERSION` or `GameState`, update the offsets there. The
  challenges report no progress yet.
- `img/`: sprites of the game as PNGs. After changing one of them, run `python3 scripts/web_sprites.py`.

The plain emulator page is still there, at `CHGame_Emulator.html?board=rev1&rom=DiamondMine.bin` (or `DiamondMineChallenges.bin`).

## Releases

Each game has [releases](https://github.com/devchew/diamond-mine/releases) of its own, published by a push to `master` that
changes it: its folder in `games/`. A change in `lib/MineCore/` or `scripts/build.sh` releases both. A release holds the game
built for Rev0 and Rev1: `.chg`, `.bin` and `.hex` for each.

| Game | Workflow | Version |
|---|---|---|
| The story | `.github/workflows/release.yml` | `v1.0.<run number>`, always the "latest" release |
| Challenges | `.github/workflows/release-challenges.yml` | `challenges-v1.0.<run number>` |

Both call `release-game.yml`. For a bigger version change `tag` in the game's workflow. To publish one without such a change,
for example after changing the board options in `scripts/common.sh`, run its workflow by hand from the *Actions* tab, on
`master`.

## Flashing a device

The easiest way is a file from a release, or from `build/<game>/<board>/` after `scripts/build.sh`.

To flash from Arduino IDE, it must find the shared code first: copy or link `lib/MineCore` into the `libraries` folder of
your sketchbook (on macOS: `ln -s "$PWD/lib/MineCore" ~/Documents/Arduino/libraries/MineCore`). Then open
`games/DiamondMine/DiamondMine.ino` or `games/DiamondMineChallenges/DiamondMineChallenges.ino`, pick *CHGame Boards > CHGame Rev1*
and press Upload.
