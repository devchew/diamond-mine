#!/usr/bin/env bash
# Assemble the web version in _site/: the CHGame web emulator, the game's .bin and an
# index.html that starts it. GitHub Pages serves this folder (.github/workflows/page.yml).
# Usage: web.sh [--no-build] [--serve]
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

BUILD=1
SERVE=0
for arg in "$@"; do
  case "$arg" in
    --no-build) BUILD=0 ;;
    --serve) SERVE=1 ;;
    *) echo "usage: web.sh [--no-build] [--serve]" >&2; exit 2 ;;
  esac
done

[ "$BUILD" = 1 ] && bash "$ROOT/scripts/build.sh" rev1

BIN="$BUILD_DIR/$SKETCH_NAME.ino.bin"
[ -f "$BIN" ] || { echo "error: $BIN not found. Build first." >&2; exit 1; }

find_web_emulator() {
  find "$WEB_EMU_DIR" -name 'CHGame_Emulator.html' -print -quit 2>/dev/null
}

echo "== CHGame web emulator $EMU_VERSION =="
if [ -z "$(find_web_emulator)" ]; then
  mkdir -p "$WEB_EMU_DIR"
  curl -fL -o "$WEB_EMU_DIR/$WEB_EMU_ZIP" "$WEB_EMU_URL"
  (cd "$WEB_EMU_DIR" && echo "$WEB_EMU_SHA256  $WEB_EMU_ZIP" | sha256sum -c -)
  unzip_to "$WEB_EMU_DIR/$WEB_EMU_ZIP" "$WEB_EMU_DIR"
  rm -f "$WEB_EMU_DIR/$WEB_EMU_ZIP"
fi
EMU_HTML="$(find_web_emulator)"
[ -n "$EMU_HTML" ] || { echo "error: CHGame_Emulator.html not found in $WEB_EMU_DIR" >&2; exit 1; }

echo "== Assembling $SITE_DIR =="
rm -rf "$SITE_DIR"
mkdir -p "$SITE_DIR"
cp -R "$(dirname "$EMU_HTML")"/. "$SITE_DIR"/
cp "$BIN" "$SITE_DIR/$SKETCH_NAME.bin"

# Cache-buster, so browsers fetch the new .bin after each deploy.
VER="$(sha256sum "$BIN" | cut -c1-12)"
ROM="$SKETCH_NAME.bin?v=$VER"
PLAY="CHGame_Emulator.html?board=rev1&rom=$SKETCH_NAME.bin%3Fv%3D$VER"
PLAY_HTML="CHGame_Emulator.html?board=rev1&amp;rom=$SKETCH_NAME.bin%3Fv%3D$VER"

cat > "$SITE_DIR/games.json" <<EOF
[{"file": "$ROM", "name": "Diamond Mine", "board": "rev1"}]
EOF

cat > "$SITE_DIR/index.html" <<EOF
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>Diamond Mine</title>
<meta http-equiv="refresh" content="0; url=$PLAY_HTML">
<script>location.replace("$PLAY" + location.hash);</script>
</head>
<body>
<p><a href="$PLAY_HTML">Play Diamond Mine in the CHGame emulator</a></p>
</body>
</html>
EOF

echo "== Site ready: $SITE_DIR =="

if [ "$SERVE" = 1 ]; then
  PY="$(command -v python3 || command -v python || true)"
  [ -n "$PY" ] || { echo "error: python not found, cannot serve" >&2; exit 1; }
  echo "== Serving on http://127.0.0.1:8000/ (Ctrl+C to stop) =="
  cd "$SITE_DIR" && "$PY" -m http.server 8000 --bind 127.0.0.1
fi
