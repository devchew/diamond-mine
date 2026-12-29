#!/usr/bin/env bash
# Compile the games for the boards. Each one gets its own folder: build/<game>/<board>/.
# Usage: build.sh [story|challenges]... [rev0|rev1]...   (default: both games, both boards)
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_cli
require_rosetta

# Sort the arguments, rejecting a wrong name before compiling anything.
BUILD_GAMES=()
BUILD_BOARDS=()
for ARG in "$@"; do
  case "$ARG" in
    rev*) fqbn_for "$ARG" >/dev/null; BUILD_BOARDS+=("$ARG") ;;
    *)    sketch_name_for "$ARG" >/dev/null; BUILD_GAMES+=("$ARG") ;;
  esac
done
[ ${#BUILD_GAMES[@]} -gt 0 ] || read -ra BUILD_GAMES <<<"$GAMES"
[ ${#BUILD_BOARDS[@]} -gt 0 ] || BUILD_BOARDS=(rev0 rev1)

for GAME in "${BUILD_GAMES[@]}"; do
  NAME="$(sketch_name_for "$GAME")"
  for BOARD in "${BUILD_BOARDS[@]}"; do
    FQBN="$(fqbn_for "$BOARD")"
    OUT_DIR="$(build_dir_for "$GAME" "$BOARD")"
    echo "== Building $NAME for $FQBN =="
    "$ARDUINO_CLI" compile --fqbn "$FQBN" --library "$CORE_LIB" --output-dir "$OUT_DIR" "$ROOT/games/$NAME"
    echo "== Output: $OUT_DIR/$NAME.ino.bin =="
  done
done
