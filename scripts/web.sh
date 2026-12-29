#!/usr/bin/env bash
# Assemble the web version in _site/: the CHGame web emulator, the game's .bin and the
# landing page from web/ that starts it. GitHub Pages serves this folder (.github/workflows/page.yml).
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

BIN="$(build_dir_for rev1)/$SKETCH_NAME.ino.bin"
[ -f "$BIN" ] || { echo "error: $BIN not found. Build first." >&2; exit 1; }

find_web_emulator() {
  find "$WEB_EMU_DIR" -name 'CHGame_Emulator.html' -print -quit 2>/dev/null
}

echo "== CHGame web emulator $EMU_VERSION =="
if [ -z "$(find_web_emulator)" ]; then
  mkdir -p "$WEB_EMU_DIR"
  curl -fL -o "$WEB_EMU_DIR/$WEB_EMU_ZIP" "$WEB_EMU_URL"
  sha256_check "$WEB_EMU_SHA256" "$WEB_EMU_DIR/$WEB_EMU_ZIP"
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
VER="$(sha256_of "$BIN" | cut -c1-12)"
ROM="$SKETCH_NAME.bin?v=$VER"
cat > "$SITE_DIR/games.json" <<EOF
[{"file": "$ROM", "name": "Diamond Mine", "board": "rev1"}]
EOF

# The landing page. Its @...@ marks are versions, so browsers fetch what changed.
cp -R "$ROOT/web"/. "$SITE_DIR"/
mkdir -p "$SITE_DIR/screenshots"
grep -oE 'screenshots/[A-Za-z0-9_]+\.(png|mp4)' "$ROOT/web/index.html" | sort -u | while read -r shot; do
  cp "$ROOT/$shot" "$SITE_DIR/$shot"
done
cat "$ROOT/web/style.css" "$ROOT/web/player.js" > "$SITE_DIR/.version"
SITE_VER="$(sha256_of "$SITE_DIR/.version" | cut -c1-12)"
rm "$SITE_DIR/.version"
sed -e "s/@ROM_VERSION@/$VER/g" -e "s/@SITE_VERSION@/$SITE_VER/g" -e "s/@EMU_VERSION@/$EMU_VERSION/g" \
  "$ROOT/web/index.html" > "$SITE_DIR/index.html"

echo "== Site ready: $SITE_DIR =="

if [ "$SERVE" = 1 ]; then
  PY="$(command -v python3 || command -v python || true)"
  [ -n "$PY" ] || { echo "error: python not found, cannot serve" >&2; exit 1; }
  echo "== Serving on http://127.0.0.1:8000/ (Ctrl+C to stop) =="
  cd "$SITE_DIR" && "$PY" -m http.server 8000 --bind 127.0.0.1
fi
