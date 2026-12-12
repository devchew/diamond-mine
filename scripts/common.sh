# Shared settings for the CHGame scripts. Source this, don't run it.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SKETCH="$ROOT/DiamondMine"
SKETCH_NAME="DiamondMine"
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

# Desktop emulator build for this host (empty EMU_ZIP = no prebuilt build available).
case "$HOST_OS/$HOST_ARCH" in
  windows/*)
    EMU_ZIP="CHGame_Emulator-windows-latest_x86_64.zip"
    EMU_SHA256="a219cd9b07f06fc268e2c829904b0c443ac05f9345e59f7b28263cdfe06cda78" ;;
  macos/arm64)
    EMU_ZIP="CHGame_Emulator-macos-26_arm64.zip"
    EMU_SHA256="3e6416e56bd57b85832a261bf265deaa0dd5c125191cdaaa3a2de8edbf4d7ea7" ;;
  macos/x86_64)
    EMU_ZIP="CHGame_Emulator-macos-26-intel_intel.zip"
    EMU_SHA256="7ba2ccf3fe9f911998b002d78de90edb1841d8229858d0c64214de392228093f" ;;
  linux/x86_64)
    EMU_ZIP="CHGame_Emulator-ubuntu-24.04_x64.zip"
    EMU_SHA256="ea927b135cbdc0ed8b674f495492f4ae711d09f9b3bb8e575d2a7b061d4d81ec" ;;
  *) EMU_ZIP=""; EMU_SHA256="" ;;
esac
EMU_URL="$EMU_RELEASE/$EMU_ZIP"
# One folder per platform, so builds for different hosts don't mix.
EMU_DIR="$ROOT/tools/emulator/$HOST_OS-$HOST_ARCH"

# Web (WebAssembly) build of the same emulator, for scripts/web.sh and GitHub Pages.
WEB_EMU_DIR="$ROOT/tools/emulator-web"
WEB_EMU_ZIP="CHGame_Emulator-web.zip"
WEB_EMU_SHA256="e5069480c0e9939767156e770cecfff6adfbbcfda306d5fc9156cf67a9d05b69"
WEB_EMU_URL="$EMU_RELEASE/$WEB_EMU_ZIP"
SITE_DIR="$ROOT/_site"

# native_path <path>: the path in the form native programs expect (C:\... on Windows).
native_path() {
  if [ "$HOST_OS" = windows ]; then cygpath -w "$1"; else printf '%s\n' "$1"; fi
}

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

# fqbn_for <rev1|rev0>
fqbn_for() {
  case "${1:-rev1}" in
    rev1|rev1.5) echo "CHGame:ch32v:rev1" ;;
    rev0)        echo "CHGame:ch32v:rev0" ;;
    *) echo "error: unknown board '$1' (use rev1 or rev0)" >&2; return 1 ;;
  esac
}

# find_emulator: the desktop emulator's executable for this host, if installed.
find_emulator() {
  case "$HOST_OS" in
    windows) find "$EMU_DIR" -iname 'CHGame_Emulator.exe' -print -quit 2>/dev/null ;;
    macos)   find "$EMU_DIR" -path '*CHGame_Emulator.app/Contents/MacOS/CHGame_Emulator' -type f -print -quit 2>/dev/null ;;
    *)       find "$EMU_DIR" -name 'CHGame_Emulator' -type f -perm -u+x -print -quit 2>/dev/null ;;
  esac
}
