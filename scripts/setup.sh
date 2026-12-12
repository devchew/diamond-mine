#!/usr/bin/env bash
# One-time setup: installs the CHGame Arduino core and downloads the emulator.
# Usage: setup.sh [--core-only]   (--core-only skips the desktop emulator, e.g. in CI)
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

if [ "$CORE_ONLY" = 1 ]; then
  echo "== done (core only) =="
  exit 0
fi

echo "== CHGame emulator $EMU_VERSION =="
if [ -n "$(find_emulator)" ]; then
  echo "already installed: $(find_emulator)"
elif [ -z "$EMU_ZIP" ]; then
  echo "warning: no prebuilt emulator for $HOST_OS/$HOST_ARCH; use the web preview (bash scripts/web.sh --serve)" >&2
else
  mkdir -p "$EMU_DIR"
  curl -fL -o "$EMU_DIR/$EMU_ZIP" "$EMU_URL"
  sha256_check "$EMU_SHA256" "$EMU_DIR/$EMU_ZIP"
  unzip_to "$EMU_DIR/$EMU_ZIP" "$EMU_DIR"
  rm -f "$EMU_DIR/$EMU_ZIP"
  # Downloaded on macOS: drop the quarantine flag so Gatekeeper doesn't block the app.
  [ "$HOST_OS" = macos ] && xattr -dr com.apple.quarantine "$EMU_DIR" 2>/dev/null || true
  EMU="$(find_emulator)"
  [ -n "$EMU" ] || { echo "error: emulator executable not found after unzip" >&2; exit 1; }
  echo "installed: $EMU"
fi

echo "== done. Next: bash scripts/run.sh =="
