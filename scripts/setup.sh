#!/usr/bin/env bash
# One-time setup: installs the CHGame Arduino core and generates the IntelliSense config.
# Usage: setup.sh [--core-only]   (--core-only skips IntelliSense, e.g. in CI)
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_cli

CORE_ONLY=0
for arg in "$@"; do
  case "$arg" in
    --core-only) CORE_ONLY=1 ;;
    *) echo "usage: setup.sh [--core-only]" >&2; exit 2 ;;
  esac
done

echo "== CHGame Arduino core =="
if ! "$ARDUINO_CLI" config dump | grep -qF "$CHGAME_BOARD_URL"; then
  "$ARDUINO_CLI" config add board_manager.additional_urls "$CHGAME_BOARD_URL"
fi
"$ARDUINO_CLI" core update-index
"$ARDUINO_CLI" core install "$CHGAME_CORE"
(require_rosetta) || echo "warning: building will fail until Rosetta 2 is installed" >&2

if [ "$CORE_ONLY" = 0 ] && (require_rosetta) 2>/dev/null; then
  echo "== VS Code IntelliSense =="
  bash "$ROOT/scripts/intellisense.sh" || echo "warning: IntelliSense config not generated" >&2
fi

echo "== done. Next: bash scripts/build.sh =="
