#!/usr/bin/env bash
# Compile the sketch for both boards, or only the given ones. Each board gets its own folder:
# build/rev0/ and build/rev1/. Usage: build.sh [rev0|rev1]...   (default: both)
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_cli
require_rosetta

[ $# -gt 0 ] || set -- rev0 rev1

# Reject a wrong name before compiling anything.
for BOARD in "$@"; do fqbn_for "$BOARD" >/dev/null; done

for BOARD in "$@"; do
  FQBN="$(fqbn_for "$BOARD")"
  OUT_DIR="$(build_dir_for "$BOARD")"
  echo "== Building $SKETCH_NAME for $FQBN =="
  "$ARDUINO_CLI" compile --fqbn "$FQBN" --output-dir "$OUT_DIR" "$SKETCH"
  echo "== Output: $OUT_DIR/$SKETCH_NAME.ino.bin =="
done
