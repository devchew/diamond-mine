# Shared settings for the CHGame scripts. Source this, don't run it.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SKETCH="$ROOT/DiamondMine"
SKETCH_NAME="DiamondMine"
BUILD_DIR="$ROOT/build"
EMU_DIR="$ROOT/tools/emulator"

CHGAME_BOARD_URL="https://github.com/bateske/CHGame/releases/latest/download/package_chgame_index.json"
CHGAME_CORE="CHGame:ch32v"

EMU_VERSION="v1.3"
EMU_ZIP="CHGame_Emulator-windows-latest_x86_64.zip"
EMU_SHA256="a219cd9b07f06fc268e2c829904b0c443ac05f9345e59f7b28263cdfe06cda78"
EMU_URL="https://github.com/joyrider3774/chgame_emulator/releases/download/$EMU_VERSION/$EMU_ZIP"

# Web (WebAssembly) build of the same emulator, for scripts/web.sh and GitHub Pages.
WEB_EMU_DIR="$ROOT/tools/emulator-web"
WEB_EMU_ZIP="CHGame_Emulator-web.zip"
WEB_EMU_SHA256="e5069480c0e9939767156e770cecfff6adfbbcfda306d5fc9156cf67a9d05b69"
WEB_EMU_URL="https://github.com/joyrider3774/chgame_emulator/releases/download/$EMU_VERSION/$WEB_EMU_ZIP"
SITE_DIR="$ROOT/_site"

# unzip_to <zip> <dir>: unzip, or PowerShell where unzip is missing.
unzip_to() {
  if command -v unzip >/dev/null 2>&1; then
    unzip -oq "$1" -d "$2"
  else
    powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath '$(cygpath -w "$1")' -DestinationPath '$(cygpath -w "$2")'"
  fi
}

# arduino-cli: PATH first, then the copy bundled with Arduino IDE 2.x.
if command -v arduino-cli >/dev/null 2>&1; then
  ARDUINO_CLI="arduino-cli"
elif [ -x "/c/Program Files/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe" ]; then
  ARDUINO_CLI="/c/Program Files/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe"
else
  ARDUINO_CLI=""
fi

require_cli() {
  if [ -z "$ARDUINO_CLI" ]; then
    echo "error: arduino-cli not found. Install Arduino IDE 2.x or put arduino-cli on PATH." >&2
    exit 1
  fi
}

# fqbn_for <rev1|rev0>
fqbn_for() {
  case "${1:-rev1}" in
    rev1|rev1.5) echo "CHGame:ch32v:rev1" ;;
    rev0)        echo "CHGame:ch32v:rev0" ;;
    *) echo "error: unknown board '$1' (use rev1 or rev0)" >&2; return 1 ;;
  esac
}

find_emulator() {
  find "$EMU_DIR" -iname 'CHGame_Emulator.exe' -print -quit 2>/dev/null
}
