#!/usr/bin/env bash
# Play every challenge on this computer (tests/challenges.cpp) to check that it can be done and its stars earned.
# Usage: test.sh [-v]   -v: also print the mines it found. Needs a C++ compiler (CXX, or c++).
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

OUT_DIR="$BUILD_DIR/tests"
SRC="$SKETCH/src"
mkdir -p "$OUT_DIR"
"${CXX:-c++}" -std=gnu++17 -O2 -Wall -Wno-format-extra-args -I "$ROOT/tests/stub" -o "$OUT_DIR/challenges" \
  "$ROOT/tests/challenges.cpp" "$SRC"/entities/*.cpp "$SRC/map/Map.cpp" \
  "$SRC/game/Game.cpp" "$SRC/game/Items.cpp" "$SRC/game/Challenges.cpp"
"$OUT_DIR/challenges" "$@"
