#!/usr/bin/env bash
# Play every challenge on this computer (tests/challenges.cpp) to check that it can be done and its stars earned, and
# save mines to pretend SD cards (tests/card.cpp).
# Usage: test.sh [-v]   -v: also print the mines it found. Needs a C++ compiler (CXX, or c++).
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

OUT_DIR="$BUILD_DIR/tests"
CORE="$CORE_LIB/src"
GAME="$ROOT/games/$(sketch_name_for challenges)/src"
SHARED=("$CORE"/mine/entities/*.cpp "$CORE/mine/map/Map.cpp" "$CORE/mine/game/Items.cpp" "$CORE/mine/Settings.cpp"
  "$GAME/game/Game.cpp" "$GAME/game/Challenges.cpp")
mkdir -p "$OUT_DIR"

compile() { # <test> <sources>...
  local test="$1"
  shift
  "${CXX:-c++}" -std=gnu++17 -O2 -Wall -Wno-format-extra-args -Wno-unknown-pragmas -I "$ROOT/tests/stub" -I "$CORE" \
    -o "$OUT_DIR/$test" "$ROOT/tests/$test.cpp" "$@" "${SHARED[@]}"
}

card() {
  compile card "$GAME/game/MineFile.cpp" "$GAME/game/MineCard.cpp" "$GAME/card/Fat.cpp" && "$OUT_DIR/card"
}

# Both at once: they have nothing to do with each other.
card >"$OUT_DIR/card.log" 2>&1 &
CARD=$!
FAILED=0
{ compile challenges && "$OUT_DIR/challenges" "$@"; } || FAILED=1
wait "$CARD" || FAILED=1
cat "$OUT_DIR/card.log"
exit "$FAILED"
