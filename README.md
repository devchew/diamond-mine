# diamond-mine

A game for the [CHGame](https://github.com/bateske/CHGame) handheld (CH32X035 RISC-V, 128x128 LCD).
It starts from the official `Hello` example.

## Prerequisites

- Arduino IDE 2.x (its bundled `arduino-cli` is used), or `arduino-cli` on PATH (`brew install arduino-cli` on macOS)
- Python 3, to convert the sprites (standard library only; preinstalled on macOS and Linux)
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

VS Code: **Ctrl+Shift+B** (**Cmd+Shift+B** on macOS) builds. Each build first regenerates
the headers in `DiamondMine/src/sprites/` from the PNGs in `sprites/` (see [Sprites](#sprites)).

## VS Code extensions

The workspace recommends these in `.vscode/extensions.json`, so VS Code offers to install them when you open the folder:

| Extension | What for |
|---|---|
| [CHGame Emulator](https://marketplace.visualstudio.com/items?itemName=devchew.chgame-emulator) (`devchew.chgame-emulator`) | runs the game inside VS Code and reloads it after each build ([below](#emulator-vs-code)) |
| [C/C++](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools) (`ms-vscode.cpptools`) | IntelliSense for the sketch and the CHGame libraries ([below](#intellisense-vs-code)) |
| [Rok Sprite Lite](https://marketplace.visualstudio.com/items?itemName=RokRage.rok-sprite-lite) (`RokRage.rok-sprite-lite`) | pixel-art editor for the PNGs in `sprites/` ([below](#sprites)) |

Tasks (*Terminal > Run Task*): *CHGame: Setup*, *CHGame: Build*, *CHGame: Convert sprites*, *CHGame: UI Designer*, *CHGame: Web preview*.

## Sprites

Sprites are PNG files in `sprites/`. `scripts/png2h.py` converts them into headers in
`DiamondMine/src/sprites/`. The headers are generated: don't edit them. Edit the PNGs instead.

- PNGs directly in `sprites/` go into `sprites.h`, together with the palette.
- Each folder in `sprites/` gets its own header: `sprites/conveyor/*.png` becomes `conveyor.h`.
  Include only the headers you need. A folder header includes `sprites.h` itself.
- C names come from the file name alone, so they must be unique across all folders.
- Delete a folder and the next run deletes its header.

### Palette

The screen shows 16 colours at a time. The palette is `sprites/diamond-mine.hex`, a Lospec `.hex` file
(one `RRGGBB` a line). Import it in the sprite editor. In the Rok Sprite Lite extension, use the Lospec `.hex`
palette import. Then draw only with these colours:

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
Keep index 0 black and index 1 white. If you change the palette, keep 16 colours and RGB444 values.
Then re-run the converter.

### Drawing rules

- Draw tiles 16x16, the map grid. Other sizes work too.
- Leave a pixel transparent (alpha 0) to see through it. It becomes index 15.
- A colour that is not in the palette stops the conversion with an error that names the file and the pixel.
  To map such colours to the nearest palette colour instead, run `python3 scripts/png2h.py --nearest`.
- The file name gives the C name: `drill.png` becomes `SPR_DRILL`, with `SPR_DRILL_W` and `SPR_DRILL_H`.
- Add `.r4` before `.png` to get the four turns of a square sprite.
  For example, `conveyor.r4.png` becomes `SPR_CONVEYOR[4]`: as drawn, then 90, 180 and 270 degrees clockwise.
  Draw only one direction.
- Add `.fN` before `.png` for an animation of N frames, drawn side by side in one strip.
  For example, `conveyor_r.f8.png` (128x16) becomes `SPR_CONVEYOR_R[8]`, 16x16 frames, and `SPR_CONVEYOR_R_FRAMES` is 8.
  Pick the frame yourself, for example from `chgame.frameCount`.

### Converting

```bash
python3 scripts/png2h.py           # sprites/**/*.png -> DiamondMine/src/sprites/*.h
```

Builds run it too (`scripts/build.sh`, when `python3` is installed). In VS Code, you can also run
*Terminal > Run Task > CHGame: Convert sprites*. The script needs only Python 3, with no packages.
It rewrites a header only when something changed.

The headers hold the bitmaps for `gfx_blit()` (4 bpp, 128 bytes for a 16x16 tile); `sprites.h` also holds
the palette, `SPRITE_PALETTE`. It does not apply the palette: the sketch does that in `setup()`.

```cpp
#include "src/sprites/sprites.h"     // from the sketch folder
#include "src/sprites/conveyor.h"    // sprites/conveyor/*.png

pal::init(SPRITE_PALETTE);                                                    // setup()
gfx_blit(SPR_STONE, x, y, SPR_STONE_W, SPR_STONE_H, -1);                      // opaque tile
gfx_blit(SPR_DRILL, x, y, SPR_DRILL_W, SPR_DRILL_H, SPRITE_TRANSPARENT);      // with see-through pixels
gfx_blit(SPR_CONVEYOR[dir], x, y, SPR_CONVEYOR_W, SPR_CONVEYOR_H, -1);        // a .r4 sprite, dir 0..3
```

## UI Designer

A small web editor for screens, menus and overlays. You place sprites, text and shapes (pixels, lines, rectangles,
rounded rectangles, circles, ellipses, dithered areas) on the 128x128 screen, and it writes the drawing function:
plain `gfx_*` calls.

```bash
python3 ui-designer/server.py      # opens http://127.0.0.1:8001/ (--port N, --no-browser)
```

Or *Terminal > Run Task > CHGame: UI Designer*. It needs only Python 3 and a browser.

- **Scenes** are saved as you edit, to `scenes/<name>.json`. Commit them to keep them.
- **Selecting**: drag over empty space to select several elements, Shift+click to add or remove one, Ctrl+A for all.
  Move, align, recolour, cut (Ctrl+X), copy (Ctrl+C) and paste (Ctrl+V) them together. Pasting into another scene
  keeps the positions.
- **Sprites** come from `sprites/` (the same PNGs and palette as `png2h.py`). After you edit a PNG, press *Reload sprites*.
- **Sprite editor**: *+ New* in the sprite list draws a new sprite, ✎ on a sprite (or *Edit sprite…* on a placed one)
  edits it. Pencil, eraser, fill, line, rectangles, picker, move with wrap-around, mirrored drawing, flip, turn, outline,
  animation frames with onion skin and a preview, `.r4` turns, resizing, and *Import image…* (colours go to the nearest
  palette colour). *Save* writes the PNG to `sprites/` (palette colours, index 15 as transparent) and rebuilds the
  headers in `DiamondMine/src/sprites/` at once. A sprite you rename is renamed in the scenes too.
- **Fonts** are the GFXfont fonts of the installed CHGfx library, plus the built-in 5x7.
  The preview draws pixels as CHGfx does, so the screen in the editor matches the device.
- **Background**: load, paste (Ctrl+V) or drop an image, such as an emulator screenshot (F10), or pick another scene to draw
  under this one. Use it to design a bar or a menu over the game screen. The background never goes into the code.
- **Parameters**: set *from param* on a text to make it a `const char *` argument of the function (the text is only the
  preview), or on an animated or `.r4` sprite to pick its frame with an `int` argument. *offset* adds `int ox, int oy`,
  so you can draw the scene anywhere.
- **Code** tab: copy the function, or export it to `DiamondMine/src/ui/scenes/<name>.h` and include that file:

```cpp
#include "src/ui/scenes/bottom_bar.h"   // from the sketch folder
drawBar(tileName, entityName);          // in the draw part of loop()
```

The function expects the scene's default font to be set (`setup()` sets `CHGfx_Tiny3x5`). Text in another font
switches the font and then switches back.

## Emulator (VS Code)

The game runs in the [CHGame Emulator](https://marketplace.visualstudio.com/items?itemName=devchew.chgame-emulator)
extension for VS Code (`devchew.chgame-emulator`, recommended by the workspace in `.vscode/extensions.json`).
It is configured in `chgame.ini`: it runs `build/DiamondMine.ino.chg` on the Rev1 board and reloads it after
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
