#!/usr/bin/env bash
# Build, then preview in the CHGame emulator.
# Usage: run.sh [rev1|rev0] [--no-build]
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

BOARD="rev1"
BUILD=1
for arg in "$@"; do
  case "$arg" in
    --no-build) BUILD=0 ;;
    rev1|rev1.5|rev0) BOARD="$arg" ;;
    *) echo "usage: run.sh [rev1|rev0] [--no-build]" >&2; exit 2 ;;
  esac
done

EMU="$(find_emulator)"
if [ -z "$EMU" ]; then
  echo "error: emulator not installed. Run: bash scripts/setup.sh" >&2
  exit 1
fi

[ "$BUILD" = 1 ] && bash "$ROOT/scripts/build.sh" "$BOARD"

BIN="$BUILD_DIR/$SKETCH_NAME.ino.bin"
[ -f "$BIN" ] || { echo "error: $BIN not found. Build first." >&2; exit 1; }

echo "== Launching emulator ($BOARD) =="
"$EMU" "$(native_path "$BIN")" --board "$BOARD" --scale 4
