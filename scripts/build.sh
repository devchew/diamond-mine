#!/usr/bin/env bash
# Compile the sketch. Usage: build.sh [rev1|rev0]   (default rev1)
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_cli
require_rosetta

BOARD="${1:-rev1}"
FQBN="$(fqbn_for "$BOARD")"

# Regenerate DiamondMine/src/sprites/*.h from sprites/**/*.png (skipped without Python 3).
if command -v python3 >/dev/null 2>&1 && python3 -c '' >/dev/null 2>&1; then
  python3 "$ROOT/scripts/png2h.py"
else
  echo "== python3 not found: sprites.h not regenerated =="
fi

echo "== Building $SKETCH_NAME for $FQBN =="
"$ARDUINO_CLI" compile --fqbn "$FQBN" --output-dir "$BUILD_DIR" "$SKETCH"
echo "== Output: $BUILD_DIR/$SKETCH_NAME.ino.bin =="
