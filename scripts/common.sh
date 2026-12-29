# Shared settings for the CHGame scripts. Source this, don't run it.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CORE_LIB="$ROOT/lib/MineCore" # what the games share

# The games: the story and the challenges. sketch_name_for <game>: its sketch, in games/<name>/.
GAMES="story challenges"
sketch_name_for() {
  case "$1" in
    story)      echo "DiamondMine" ;;
    challenges) echo "DiamondMineChallenges" ;;
    *) echo "error: unknown game '$1' (use story or challenges)" >&2; return 1 ;;
  esac
}
BUILD_DIR="$ROOT/build"

CHGAME_BOARD_URL="https://github.com/bateske/CHGame/releases/latest/download/package_chgame_index.json"
CHGAME_CORE="CHGame:ch32v"

EMU_VERSION="v1.3"
EMU_RELEASE="https://github.com/joyrider3774/chgame_emulator/releases/download/$EMU_VERSION"

# Host platform: windows | macos | linux.
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) HOST_OS="windows" ;;
  Darwin)               HOST_OS="macos" ;;
  Linux)                HOST_OS="linux" ;;
  *)                    HOST_OS="unknown" ;;
esac
HOST_ARCH="$(uname -m)"

# Web (WebAssembly) build of CHGame Emulator, for scripts/web.sh and GitHub Pages.
WEB_EMU_DIR="$ROOT/tools/emulator-web"
WEB_EMU_ZIP="CHGame_Emulator-web.zip"
WEB_EMU_SHA256="e5069480c0e9939767156e770cecfff6adfbbcfda306d5fc9156cf67a9d05b69"
WEB_EMU_URL="$EMU_RELEASE/$WEB_EMU_ZIP"
SITE_DIR="$ROOT/_site"

# sha256_check <sha256> <file>: verify a download.
sha256_check() {
  local actual
  if command -v sha256sum >/dev/null 2>&1; then
    actual="$(sha256sum "$2" | cut -d' ' -f1)"
  else
    actual="$(shasum -a 256 "$2" | cut -d' ' -f1)"
  fi
  [ "$actual" = "$1" ] || { echo "error: checksum mismatch for $2 (got $actual)" >&2; return 1; }
}

# sha256_of <file>: print the file's sha256.
sha256_of() {
  if command -v sha256sum >/dev/null 2>&1; then sha256sum "$1" | cut -d' ' -f1
  else shasum -a 256 "$1" | cut -d' ' -f1; fi
}

# unzip_to <zip> <dir>: unzip, or PowerShell where unzip is missing.
unzip_to() {
  if command -v unzip >/dev/null 2>&1; then
    unzip -oq "$1" -d "$2"
  else
    powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath '$(cygpath -w "$1")' -DestinationPath '$(cygpath -w "$2")'"
  fi
}

# arduino-cli: PATH first, then the copy bundled with Arduino IDE 2.x.
ARDUINO_CLI=""
if command -v arduino-cli >/dev/null 2>&1; then
  ARDUINO_CLI="arduino-cli"
else
  for c in \
    "/c/Program Files/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe" \
    "/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli"; do
    if [ -x "$c" ]; then ARDUINO_CLI="$c"; break; fi
  done
fi

require_cli() {
  if [ -z "$ARDUINO_CLI" ]; then
    echo "error: arduino-cli not found. Install Arduino IDE 2.x or put arduino-cli on PATH." >&2
    exit 1
  fi
}

# The CHGame RISC-V toolchain ships only x86_64 builds for macOS: Apple Silicon needs Rosetta 2.
require_rosetta() {
  if [ "$HOST_OS/$HOST_ARCH" = macos/arm64 ] && ! arch -x86_64 /usr/bin/true >/dev/null 2>&1; then
    echo "error: the CHGame compiler is an Intel (x86_64) binary and Rosetta 2 is not installed." >&2
    echo "       Install it once with: softwareupdate --install-rosetta --agree-to-license" >&2
    exit 1
  fi
}

# Board options: smallest code, and USB for uploads only (the game does not use Serial).
FQBN_OPTIONS="usb=uploadonly,opt=oslto"

# fqbn_for <rev1|rev0>
fqbn_for() {
  case "${1:-rev1}" in
    rev1|rev1.5) echo "$CHGAME_CORE:rev1:$FQBN_OPTIONS" ;;
    rev0)        echo "$CHGAME_CORE:rev0:$FQBN_OPTIONS" ;;
    *) echo "error: unknown board '$1' (use rev1 or rev0)" >&2; return 1 ;;
  esac
}

# build_dir_for <game> <rev1|rev0>: where build.sh puts that game's files for that board.
build_dir_for() {
  case "${2:-rev1}" in
    rev1.5) echo "$BUILD_DIR/$1/rev1" ;;
    *)      echo "$BUILD_DIR/$1/${2:-rev1}" ;;
  esac
}
