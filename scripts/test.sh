#!/usr/bin/env bash
# Play every challenge on this computer (tests/challenges.cpp) to check that it can be done and its stars earned.
# Usage: test.sh [-v]   -v: also print the mines it found. Needs a C++ compiler (CXX, or c++).
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

OUT_DIR="$BUILD_DIR/tests"
CORE="$CORE_LIB/src"
GAME="$ROOT/games/$(sketch_name_for challenges)/src"
mkdir -p "$OUT_DIR"
"${CXX:-c++}" -std=gnu++17 -O2 -Wall -Wno-format-extra-args -I "$ROOT/tests/stub" -I "$CORE" -o "$OUT_DIR/challenges" \
  "$ROOT/tests/challenges.cpp" "$CORE"/mine/entities/*.cpp "$CORE/mine/map/Map.cpp" "$CORE/mine/game/Items.cpp" \
  "$CORE/mine/Settings.cpp" "$GAME/game/Game.cpp" "$GAME/game/Challenges.cpp"
"$OUT_DIR/challenges" "$@"
