#!/usr/bin/env bash
# Compile the sketch. Usage: build.sh [rev1|rev0]   (default rev1)
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_cli
require_rosetta

BOARD="${1:-rev1}"
FQBN="$(fqbn_for "$BOARD")"

echo "== Building $SKETCH_NAME for $FQBN =="
"$ARDUINO_CLI" compile --fqbn "$FQBN" --output-dir "$BUILD_DIR" "$SKETCH"
echo "== Output: $BUILD_DIR/$SKETCH_NAME.ino.bin =="
