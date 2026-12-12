# diamond-mine

A game for the [CHGame](https://github.com/bateske/CHGame) handheld (CH32X035 RISC-V, 128x128 LCD).
It starts from the official `Hello` example.

## Prerequisites

- Arduino IDE 2.x (its bundled `arduino-cli` is used), or `arduino-cli` on PATH (`brew install arduino-cli` on macOS)
- Windows: Git for Windows (Git Bash)
- macOS on Apple Silicon: Rosetta 2. The CHGame RISC-V compiler only ships as an Intel binary for macOS:

  ```bash
  softwareupdate --install-rosetta --agree-to-license
  ```

## Setup (once)

```bash
bash scripts/setup.sh
```

This adds the CHGame board URL, installs the `CHGame:ch32v` core (RISC-V toolchain + CHGame libraries),
and downloads [CHGame Emulator](https://github.com/joyrider3774/chgame_emulator) v1.3 for your OS
(Windows, macOS arm64/Intel, Linux x64) into `tools/emulator/<os>-<arch>/`.

## Build and run

```bash
bash scripts/build.sh          # compile for Rev1 -> build/DiamondMine.ino.bin (.hex/.elf/.chg)
bash scripts/build.sh rev0     # compile for the legacy Rev0 board
bash scripts/run.sh            # build, then open in the emulator
bash scripts/run.sh --no-build # open the last build
```

VS Code: **Ctrl+Shift+B** (**Cmd+Shift+B** on macOS) builds. Use *Terminal > Run Task > CHGame: Run in emulator* to preview.

## IntelliSense (VS Code)

With the C/C++ extension (`ms-vscode.cpptools`), `scripts/setup.sh` generates `.vscode/c_cpp_properties.json`
from the compilation database of arduino-cli: the CHGame core, its libraries, the defines and the RISC-V
compiler, so completion and go-to-definition work in `DiamondMine.ino`. The file holds paths of your machine and
is not committed. Re-run it after updating the core, adding a library or switching boards:

```bash
bash scripts/intellisense.sh       # or rev0; VS Code: Run Task > CHGame: Update IntelliSense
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

## Emulator controls

| Console | Keyboard |
|---|---|
| D-pad | Arrows / WASD |
| A / B | X or Space / Z |
| START / SELECT | Enter / Right Shift or Backspace |

F2 reset, P pause, hold Tab to fast-forward, F10 screenshot, F11 fullscreen.
