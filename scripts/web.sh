#!/usr/bin/env bash
# Assemble the web version in _site/: the CHGame web emulator, the games' .bin files and the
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

bin_of() { # <game>
  echo "$(build_dir_for "$1" rev1)/$(sketch_name_for "$1").ino.bin"
}
for GAME in $GAMES; do
  [ -f "$(bin_of "$GAME")" ] || { echo "error: $(bin_of "$GAME") not found. Build first." >&2; exit 1; }
done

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

# The games, each with a cache-buster, so browsers fetch the new .bin after each deploy.
version_of() { # <file>
  sha256_of "$1" | cut -c1-12
}
for GAME in $GAMES; do
  cp "$(bin_of "$GAME")" "$SITE_DIR/$(sketch_name_for "$GAME").bin"
done
STORY_VER="$(version_of "$(bin_of story)")"
CHALLENGES_VER="$(version_of "$(bin_of challenges)")"
cat > "$SITE_DIR/games.json" <<EOF
[{"file": "DiamondMine.bin?v=$STORY_VER", "name": "Diamond Mine", "board": "rev1"},
 {"file": "DiamondMineChallenges.bin?v=$CHALLENGES_VER", "name": "Diamond Mine: Challenges", "board": "rev1"}]
EOF

# The landing page. Its @...@ marks are versions, so browsers fetch what changed.
cp -R "$ROOT/web"/. "$SITE_DIR"/
mkdir -p "$SITE_DIR/screenshots"
grep -oE 'screenshots/[A-Za-z0-9_]+\.(png|mp4)' "$ROOT/web/index.html" | sort -u | while read -r shot; do
  cp "$ROOT/$shot" "$SITE_DIR/$shot"
done
cat "$ROOT/web"/*.css "$ROOT/web"/*.js > "$SITE_DIR/.version"
SITE_VER="$(version_of "$SITE_DIR/.version")"
rm "$SITE_DIR/.version"
sed -e "s/@STORY_VERSION@/$STORY_VER/g" -e "s/@CHALLENGES_VERSION@/$CHALLENGES_VER/g" -e "s/@SITE_VERSION@/$SITE_VER/g" -e "s/@EMU_VERSION@/$EMU_VERSION/g" \
  "$ROOT/web/index.html" > "$SITE_DIR/index.html"

echo "== Site ready: $SITE_DIR =="

if [ "$SERVE" = 1 ]; then
  PY="$(command -v python3 || command -v python || true)"
  [ -n "$PY" ] || { echo "error: python not found, cannot serve" >&2; exit 1; }
  echo "== Serving on http://127.0.0.1:8000/ (Ctrl+C to stop) =="
  cd "$SITE_DIR" && "$PY" -m http.server 8000 --bind 127.0.0.1
fi
