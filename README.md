# diamond-mine

A game for the [CHGame](https://github.com/bateske/CHGame) handheld (CH32X035 RISC-V, 128x128 LCD).
It starts from the official `Hello` example.

## Prerequisites (Windows)

- Git for Windows (Git Bash)
- Arduino IDE 2.x (its bundled `arduino-cli` is used), or `arduino-cli` on PATH

## Setup (once)

```bash
bash scripts/setup.sh
```

This adds the CHGame board URL, installs the `CHGame:ch32v` core (RISC-V toolchain + CHGame libraries),
and downloads [CHGame Emulator](https://github.com/joyrider3774/chgame_emulator) v1.3 into `tools/emulator/`.

## Build and run

```bash
bash scripts/build.sh          # compile for Rev1 -> build/DiamondMine.ino.bin (.hex/.elf/.chg)
bash scripts/build.sh rev0     # compile for the legacy Rev0 board
bash scripts/run.sh            # build, then open in the emulator
bash scripts/run.sh --no-build # open the last build
```

VS Code: **Ctrl+Shift+B** builds. Use *Terminal > Run Task > CHGame: Run in emulator* to preview.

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

## Emulator controls

| Console | Keyboard |
|---|---|
| D-pad | Arrows / WASD |
| A / B | X or Space / Z |
| START / SELECT | Enter / Right Shift or Backspace |

F2 reset, P pause, hold Tab to fast-forward, F10 screenshot, F11 fullscreen.
