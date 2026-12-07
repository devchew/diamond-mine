#!/usr/bin/env bash
# One-time setup: installs the CHGame Arduino core and downloads the emulator.
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_cli

echo "== CHGame Arduino core =="
if ! "$ARDUINO_CLI" config dump | grep -qF "$CHGAME_BOARD_URL"; then
  "$ARDUINO_CLI" config add board_manager.additional_urls "$CHGAME_BOARD_URL"
fi
"$ARDUINO_CLI" core update-index
"$ARDUINO_CLI" core install "$CHGAME_CORE"

echo "== CHGame emulator $EMU_VERSION =="
if [ -n "$(find_emulator)" ]; then
  echo "already installed: $(find_emulator)"
else
  mkdir -p "$EMU_DIR"
  curl -fL -o "$EMU_DIR/$EMU_ZIP" "$EMU_URL"
  (cd "$EMU_DIR" && echo "$EMU_SHA256  $EMU_ZIP" | sha256sum -c -)
  if command -v unzip >/dev/null 2>&1; then
    unzip -oq "$EMU_DIR/$EMU_ZIP" -d "$EMU_DIR"
  else
    powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath '$(cygpath -w "$EMU_DIR/$EMU_ZIP")' -DestinationPath '$(cygpath -w "$EMU_DIR")'"
  fi
  rm -f "$EMU_DIR/$EMU_ZIP"
  EMU="$(find_emulator)"
  [ -n "$EMU" ] || { echo "error: CHGame_Emulator.exe not found after unzip" >&2; exit 1; }
  echo "installed: $EMU"
fi

echo "== done. Next: bash scripts/run.sh =="
