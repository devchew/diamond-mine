#!/usr/bin/env python3
"""UI Designer: a local web editor for CHGame screens, menus and overlays.

Usage:
    python3 ui-designer/server.py [--port 8001] [--no-browser]

It serves the editor on http://127.0.0.1:8001/ and gives it:
    - the palette and every sprite in sprites/ (decoded with scripts/png2h.py, so
      the editor shows exactly the pixels gfx_blit() will draw),
    - the GFXfont fonts of the installed CHGfx library, plus the built-in 5x7,
    - the scenes in scenes/*.json: listed, read, written and deleted from the editor,
    - export of a scene's drawing function to DiamondMine/src/ui/scenes/<name>.h.

Python 3.6+, standard library only. Listens on 127.0.0.1 only.
"""
import argparse
import json
import struct
import zlib
import os
import re
import sys
import threading
import webbrowser
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from urllib.parse import unquote, urlparse

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(ROOT / "scripts"))
import png2h  # noqa: E402  (scripts/png2h.py: PNG decoding, palette, C names)

SPRITES_DIR = ROOT / "sprites"
SPRITES_OUT = ROOT / "DiamondMine" / "src" / "sprites"
SCENES_DIR = ROOT / "scenes"
EXPORT_DIR = ROOT / "DiamondMine" / "src" / "ui" / "scenes"
SCENE_NAME = re.compile(r"^[A-Za-z0-9_-]{1,64}$")
STATIC = {"/": "index.html", "/index.html": "index.html", "/app.js": "app.js",
          "/render.js": "render.js", "/codegen.js": "codegen.js", "/style.css": "style.css",
          "/sprite-editor.js": "sprite-editor.js"}
TYPES = {".html": "text/html; charset=utf-8", ".js": "text/javascript; charset=utf-8",
         ".css": "text/css; charset=utf-8"}


# --------------------------------------------------------------------------
# Sprites
# --------------------------------------------------------------------------
def load_palette():
    found = sorted(SPRITES_DIR.glob("*.hex"))
    if len(found) != 1:
        raise png2h.SpriteError(f"expected one .hex palette in sprites/, found {len(found)}")
    return png2h.read_palette(found[0])


def load_sprites(palette, errors):
    """Every sprites/**/*.png as {name, header, w, h, kind, frames: [hex digits]}."""
    groups = [("sprites.h", sorted(SPRITES_DIR.glob("*.png")))]
    for d in sorted(p for p in SPRITES_DIR.iterdir() if p.is_dir() and not p.name.startswith(".")):
        pngs = sorted(d.glob("*.png"))
        if pngs:
            header = re.sub(r"[^0-9A-Za-z]+", "_", d.name).strip("_").lower() + ".h"
            groups.append((header, pngs))

    out = []
    for header, pngs in groups:
        for png in pngs:
            try:
                out.append(load_sprite(png, header, palette, errors))
            except (png2h.SpriteError, OSError, ValueError) as e:
                errors.append(f"{png.relative_to(ROOT).as_posix()}: {e}")
    return out


def load_sprite(png, header, palette, errors):
    stem = png.name[:-4]
    kind, count = "single", 1
    m = re.fullmatch(r"(.+)\.r4", stem, re.IGNORECASE)
    if m:
        stem, kind, count = m.group(1), "r4", 4
    m = re.fullmatch(r"(.+)\.f([0-9]+)", stem, re.IGNORECASE)
    if m:
        stem, kind, count = m.group(1), "frames", max(1, int(m.group(2)))

    w, h, rows = png2h.read_png(png)
    where = png.relative_to(ROOT).as_posix()
    try:
        pixels = png2h.to_indices(where, rows, palette, False)
    except png2h.SpriteError as e:
        errors.append(f"{e} - shown with the nearest colours")
        pixels = png2h.to_indices(where, rows, palette, True)

    frames = []
    if kind == "frames":
        if w % count:
            raise png2h.SpriteError(f"{w} px wide does not split into {count} frames")
        fw = w // count
        for f in range(count):
            frames.append([row[f * fw:(f + 1) * fw] for row in pixels])
        w = fw
    elif kind == "r4":
        if w != h:
            raise png2h.SpriteError(f".r4 needs a square sprite, this one is {w}x{h}")
        for _ in range(4):
            frames.append(pixels)
            pixels = png2h.rotate_cw(pixels)
    else:
        frames.append(pixels)

    return {
        "name": png2h.c_name(stem),
        "file": where,
        "header": header,
        "w": w,
        "h": h,
        "kind": kind,
        "frames": ["".join(f"{v:x}" for row in fr for v in row) for fr in frames],
    }


# --------------------------------------------------------------------------
# Fonts
# --------------------------------------------------------------------------
def arduino_data_dirs():
    home = Path.home()
    dirs = [home / "Library" / "Arduino15", home / ".arduino15"]
    if os.environ.get("LOCALAPPDATA"):
        dirs.append(Path(os.environ["LOCALAPPDATA"]) / "Arduino15")
    return [d for d in dirs if d.is_dir()]


def chgfx_src_dir():
    def version_key(p):
        v = p.parts[-4]  # .../ch32v/<version>/libraries/CHGfx/src -> parts[-4] is <version>
        return [int(x) if x.isdigit() else 0 for x in re.split(r"[.-]", v)]

    found = []
    for d in arduino_data_dirs():
        found += [p for p in d.glob("packages/CHGame/hardware/ch32v/*/libraries/CHGfx/src") if p.is_dir()]
    return max(found, key=version_key) if found else None


def _numbers(text):
    return [int(n, 0) for n in re.findall(r"-?(?:0[xX][0-9a-fA-F]+|\d+)", text)]


def _strip_comments(text):
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)


def parse_gfxfont(path):
    """A header with one Adafruit GFXfont: {name, bitmap, glyphs, first, last, yAdvance}."""
    text = _strip_comments(path.read_text(errors="replace"))
    m = re.search(r"GFXfont\s+(\w+)\s*(?:PROGMEM\s*)?=\s*\{(.*?)\}\s*;", text, re.S)
    if not m:
        return None
    name, body = m.group(1), m.group(2)
    tail = _numbers(re.sub(r"\([^)]*\)\s*\w+", "", body))  # drop the two pointer casts
    if len(tail) < 3:
        return None
    first, last, y_adv = tail[-3:]
    bm = re.search(r"uint8_t\s+\w+\s*\[\s*\]\s*(?:PROGMEM\s*)?=\s*\{(.*?)\}\s*;", text, re.S)
    gl = re.search(r"GFXglyph\s+\w+\s*\[\s*\]\s*(?:PROGMEM\s*)?=\s*\{(.*)\}\s*;", text[:m.start()], re.S)
    if not bm or not gl:
        return None
    glyphs = [_numbers(g) for g in re.findall(r"\{([^{}]*)\}", gl.group(1))]
    return {"name": name, "bitmap": _numbers(bm.group(1)), "glyphs": glyphs,
            "first": first, "last": last, "yAdvance": y_adv}


def load_fonts(errors):
    fonts = []
    src = chgfx_src_dir()
    if src is None:
        errors.append("CHGfx library not found (run scripts/setup.sh): only fonts in the project are listed")
    else:
        builtin = src / "CHGfx_font.h"
        if builtin.exists():
            m = re.search(r"chgfx_font5x7\s*\[[^\]]*\]\s*=\s*\{(.*?)\}\s*;",
                          _strip_comments(builtin.read_text()), re.S)
            if m:
                fonts.append({"name": None, "label": "built-in 5x7", "include": None,
                              "columns": _numbers(m.group(1))})
        for path in sorted((src / "fonts").glob("*.h")):
            f = parse_gfxfont(path)
            if f:
                f["label"] = f["name"]
                f["include"] = f"<fonts/{path.name}>"
                fonts.append(f)
    # Fonts of the sketch itself, e.g. DiamondMine/src/fonts/*.h
    for path in sorted((ROOT / "DiamondMine").rglob("*.h")):
        if SPRITES_OUT in path.parents or EXPORT_DIR in path.parents:
            continue
        try:
            head = path.read_text(errors="replace")
        except OSError:
            continue
        if "GFXfont" not in head or "GFXglyph" not in head:
            continue
        f = parse_gfxfont(path)
        if f:
            f["label"] = f["name"] + " (project)"
            f["include"] = '"' + path.relative_to(ROOT / "DiamondMine").as_posix() + '"'
            f["projectPath"] = path.relative_to(ROOT).as_posix()
            fonts.append(f)
    return fonts


def project_info():
    errors = []
    try:
        palette = load_palette()
        sprites = load_sprites(palette, errors)
    except (png2h.SpriteError, OSError) as e:
        errors.append(str(e))
        palette, sprites = [(i * 17, i * 17, i * 17) for i in range(16)], []
    return {
        "screen": {"w": 128, "h": 128},
        "palette": ["%02x%02x%02x" % c for c in palette],
        "transparent": png2h.TRANSPARENT,
        "sprites": sprites,
        "fonts": load_fonts(errors),
        "exportDir": EXPORT_DIR.relative_to(ROOT).as_posix(),
        "spritesInclude": os.path.relpath(SPRITES_OUT, EXPORT_DIR).replace(os.sep, "/") + "/",
        "folders": sprite_folders(),
        "errors": errors,
    }


# --------------------------------------------------------------------------
# Sprite editor: writing PNGs
# --------------------------------------------------------------------------
SPRITE_FILE = re.compile(r"^(?:([A-Za-z0-9_-]+)/)?([A-Za-z][A-Za-z0-9_-]{0,47})(\.r4|\.f[0-9]{1,2})?\.png$")


def sprite_folders():
    return sorted(d.name for d in SPRITES_DIR.iterdir() if d.is_dir() and not d.name.startswith("."))


def sprite_path(rel):
    """sprites/<folder>/<name>[.r4|.fN].png -> (Path, C name), or raise ValueError."""
    if not rel.startswith("sprites/"):
        raise ValueError("a sprite lives in sprites/")
    m = SPRITE_FILE.match(rel[len("sprites/"):])
    if not m:
        raise ValueError("sprite file names hold letters, digits, _ and -, start with a letter, "
                         "and sit in sprites/ or one folder below it")
    folder = m.group(1)
    if folder and png2h.c_name(folder) == png2h.c_name("sprites"):
        raise ValueError("a folder can't be called 'sprites'")
    return SPRITES_DIR / rel[len("sprites/"):], png2h.c_name(m.group(2))


def write_png(path, w, h, indices, palette):
    """An RGBA PNG; index 15 (TRANSPARENT) becomes alpha 0."""
    rows = []
    for y in range(h):
        row = bytearray(b"\x00")
        for x in range(w):
            i = indices[y * w + x]
            row += b"\x00\x00\x00\x00" if i == png2h.TRANSPARENT else bytes(palette[i]) + b"\xff"
        rows.append(bytes(row))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    png = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
           + chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b""))
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_name(path.name + ".tmp")
    tmp.write_bytes(png)
    tmp.replace(path)


def regenerate_headers():
    """What scripts/png2h.py does: rewrite the headers that changed. Returns (messages, error)."""
    found = sorted(SPRITES_DIR.glob("*.hex"))
    try:
        headers = png2h.build_headers(SPRITES_DIR, found[0], False)
    except (png2h.SpriteError, OSError, IndexError, zlib.error) as e:
        return [], str(e)
    out, msgs = SPRITES_OUT, []
    out.mkdir(parents=True, exist_ok=True)
    for file, (text, count) in headers.items():
        target = out / file
        if not target.exists() or target.read_text() != text:
            target.write_text(text)
            msgs.append(f"wrote {target.relative_to(ROOT).as_posix()} ({count} sprites)")
    for target in sorted(out.glob("*.h")):
        if target.name not in headers and png2h.GENERATED in target.read_text().split("\n", 1)[0]:
            target.unlink()
            msgs.append(f"removed {target.relative_to(ROOT).as_posix()}")
    return msgs, None


def rename_in_scenes(old, new):
    """Points sprite elements of every scene at the new C name. Returns the scenes changed."""
    changed = []
    for file in sorted(SCENES_DIR.glob("*.json")):
        try:
            scene = json.loads(file.read_text())
        except ValueError:
            continue
        n = 0
        for el in scene.get("elements", []):
            if el.get("type") == "sprite" and el.get("sprite") == old:
                el["sprite"] = new
                n += 1
        if n:
            file.write_text(json.dumps(scene, indent=2) + "\n")
            changed.append(file.stem)
    return changed


def save_sprite(req):
    palette = load_palette()
    path, cname = sprite_path(req["path"])
    w, h = int(req["w"]), int(req["h"])
    pixels = req["pixels"]
    if not (1 <= w <= 1024 and 1 <= h <= 256) or len(pixels) != w * h:
        raise ValueError("bad size")
    indices = [int(c, 16) for c in pixels]
    old = req.get("oldPath")
    old_path, old_cname = sprite_path(old) if old else (None, None)

    # C names must stay unique across all folders (png2h refuses duplicates)
    errors = []
    for s in load_sprites(palette, errors):
        if s["name"] == cname and (ROOT / s["file"]) not in (path, old_path):
            raise ValueError(f"{s['file']} already makes {cname}: pick another name")
    if path.exists() and path != old_path and not req.get("overwrite"):
        raise FileExistsError(f"{req['path']} exists")

    write_png(path, w, h, indices, palette)
    if old_path and old_path != path and old_path.exists():
        old_path.unlink()
    renamed = rename_in_scenes(old_cname, cname) if old_cname and old_cname != cname else []
    msgs, err = regenerate_headers()
    return {"ok": True, "path": req["path"], "name": cname, "renamedIn": renamed, "headers": msgs, "headerError": err}


# --------------------------------------------------------------------------
# HTTP
# --------------------------------------------------------------------------
class Handler(BaseHTTPRequestHandler):
    server_version = "UIDesigner/1"

    def log_message(self, fmt, *args):
        if self.command != "GET" or not self.path.startswith("/api/"):
            sys.stderr.write("ui-designer: %s %s\n" % (self.command, self.path))

    def send(self, code, body, ctype="application/json; charset=utf-8"):
        data = body if isinstance(body, bytes) else json.dumps(body).encode()
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)

    def body(self):
        n = int(self.headers.get("Content-Length") or 0)
        return self.rfile.read(n) if n else b""

    def scene_path(self, name):
        if not SCENE_NAME.match(name):
            self.send(400, {"error": "a scene name may hold only letters, digits, _ and -"})
            return None
        return SCENES_DIR / f"{name}.json"

    def same_origin(self):
        # Writes come only from the editor itself, not from another site in the browser.
        origin = self.headers.get("Origin")
        host = self.headers.get("Host", "")
        if host.rsplit(":", 1)[0] not in ("127.0.0.1", "localhost"):
            self.send(403, {"error": "use http://127.0.0.1:%d/" % self.server.server_port})
            return False
        if origin and urlparse(origin).netloc != host:
            self.send(403, {"error": "cross-origin request refused"})
            return False
        return True

    def do_GET(self):
        path = unquote(urlparse(self.path).path)
        if path in STATIC:
            file = HERE / STATIC[path]
            return self.send(200, file.read_bytes(), TYPES[file.suffix])
        if path == "/api/project":
            return self.send(200, project_info())
        if path == "/api/scenes":
            SCENES_DIR.mkdir(exist_ok=True)
            items = sorted((p.stat().st_mtime, p.stem) for p in SCENES_DIR.glob("*.json"))
            return self.send(200, [{"name": n, "mtime": t} for t, n in sorted(items, key=lambda i: i[1])])
        if path.startswith("/api/scenes/"):
            file = self.scene_path(path[len("/api/scenes/"):])
            if file is None:
                return
            if not file.exists():
                return self.send(404, {"error": "no such scene"})
            return self.send(200, file.read_bytes())
        self.send(404, {"error": "not found"})

    def do_PUT(self):
        if not self.same_origin():
            return
        path = unquote(urlparse(self.path).path)
        if path.startswith("/api/scenes/"):
            file = self.scene_path(path[len("/api/scenes/"):])
            if file is None:
                return
            try:
                scene = json.loads(self.body())
            except ValueError:
                return self.send(400, {"error": "not JSON"})
            SCENES_DIR.mkdir(exist_ok=True)
            tmp = file.with_suffix(".json.tmp")
            tmp.write_text(json.dumps(scene, indent=2) + "\n")
            tmp.replace(file)
            return self.send(200, {"ok": True})
        if path == "/api/sprite":
            try:
                return self.send(200, save_sprite(json.loads(self.body())))
            except FileExistsError as e:
                return self.send(409, {"error": str(e)})
            except (ValueError, KeyError, TypeError, png2h.SpriteError, OSError) as e:
                return self.send(400, {"error": str(e)})
        if path.startswith("/api/export/"):
            name = path[len("/api/export/"):]
            if not SCENE_NAME.match(name):
                return self.send(400, {"error": "bad name"})
            EXPORT_DIR.mkdir(parents=True, exist_ok=True)
            out = EXPORT_DIR / f"{name}.h"
            out.write_bytes(self.body())
            return self.send(200, {"ok": True, "path": out.relative_to(ROOT).as_posix()})
        self.send(404, {"error": "not found"})

    def do_POST(self):
        if not self.same_origin():
            return
        path = unquote(urlparse(self.path).path)
        m = re.fullmatch(r"/api/scenes/([^/]+)/rename/([^/]+)", path)
        if m:
            src, dst = self.scene_path(m.group(1)), self.scene_path(m.group(2))
            if src is None or dst is None:
                return
            if not src.exists():
                return self.send(404, {"error": "no such scene"})
            if dst.exists():
                return self.send(409, {"error": "a scene with that name exists"})
            src.rename(dst)
            return self.send(200, {"ok": True})
        self.send(404, {"error": "not found"})

    def do_DELETE(self):
        if not self.same_origin():
            return
        path = unquote(urlparse(self.path).path)
        if path == "/api/sprite":
            try:
                file, _ = sprite_path(json.loads(self.body())["path"])
            except (ValueError, KeyError, TypeError) as e:
                return self.send(400, {"error": str(e)})
            if file.exists():
                file.unlink()
            msgs, err = regenerate_headers()
            return self.send(200, {"ok": True, "headers": msgs, "headerError": err})
        if path.startswith("/api/scenes/"):
            file = self.scene_path(path[len("/api/scenes/"):])
            if file is None:
                return
            if file.exists():
                file.unlink()
            return self.send(200, {"ok": True})
        self.send(404, {"error": "not found"})


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--port", type=int, default=8001)
    ap.add_argument("--no-browser", action="store_true", help="don't open the browser")
    args = ap.parse_args()

    httpd = HTTPServer(("127.0.0.1", args.port), Handler)
    url = f"http://127.0.0.1:{args.port}/"
    print(f"ui-designer: {url}  (scenes in {SCENES_DIR.relative_to(ROOT)}/, Ctrl+C to stop)")
    if not args.no_browser:
        threading.Timer(0.3, lambda: webbrowser.open(url)).start()
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        print()
    return 0


if __name__ == "__main__":
    sys.exit(main())
