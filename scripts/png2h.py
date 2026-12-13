#!/usr/bin/env python3
"""Convert the PNG sprites in sprites/ into C headers in DiamondMine/src/sprites/.

Usage:
    python3 scripts/png2h.py [--nearest] [--sprites DIR] [--palette FILE] [--out DIR]

sprites/*.png go into sprites.h, which also holds the palette. Each folder,
sprites/<folder>/*.png, gets its own header, <folder>.h, which includes sprites.h:
    sprites/drill.png               -> src/sprites/sprites.h
    sprites/conveyor/conveyor_u.png -> src/sprites/conveyor.h
C names come from the file name alone, so they must be unique across all folders.

Every sprites/*.png becomes a 4 bpp bitmap for gfx_blit() (2 px a byte, the even
x in the low nibble, each row padded to a whole byte), named after the file:
    drill.png        -> SPR_DRILL, SPR_DRILL_W, SPR_DRILL_H
    conveyor.r4.png  -> SPR_CONVEYOR[4]: as drawn, then turned 90, 180 and 270
                        degrees clockwise (square sprites only)
    belt.f8.png      -> SPR_BELT[8], SPR_BELT_FRAMES 8: an animation strip, cut
                        left to right into 8 frames of (width / 8) x height

Colours: each pixel must be exactly one of the palette colours (sprites/*.hex,
the Lospec format: one RRGGBB a line). A pixel with alpha below 128 becomes
index 15, the transparent index (pass SPRITE_TRANSPARENT to gfx_blit()). Any
other colour is an error that names the file and the pixel; --nearest maps it
to the closest palette colour with a warning instead.

The header also carries the palette as RGB444 (SPRITE_PALETTE), but does not
apply it: call pal::init(SPRITE_PALETTE) in setup().

Python 3.6+, standard library only. The header is rewritten only if it changes.
"""
import argparse
import re
import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TRANSPARENT = 15


class SpriteError(Exception):
    pass


# --------------------------------------------------------------------------
# PNG decoding (non-interlaced; any colour type, bit depth 1..16)
# --------------------------------------------------------------------------
def _paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    return b if pb <= pc else c


def read_png(path):
    """Return (width, height, rows); rows[y][x] = (r, g, b, a), 8 bits each."""
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise SpriteError(f"{path.name}: not a PNG file")
    pos, idat, plte, trns, hdr = 8, b"", None, None, None
    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos:pos + 8])
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            hdr = struct.unpack(">IIBBBBB", chunk)
        elif kind == b"PLTE":
            plte = chunk
        elif kind == b"tRNS":
            trns = chunk
        elif kind == b"IDAT":
            idat += chunk
        elif kind == b"IEND":
            break
    if hdr is None:
        raise SpriteError(f"{path.name}: no IHDR chunk")
    w, h, depth, ctype, _, _, interlace = hdr
    if interlace:
        raise SpriteError(f"{path.name}: interlaced PNG, save it without interlacing")
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}.get(ctype)
    if channels is None:
        raise SpriteError(f"{path.name}: unknown PNG colour type {ctype}")
    if ctype == 3 and plte is None:
        raise SpriteError(f"{path.name}: indexed PNG without a palette")

    bits_px = channels * depth
    stride = (w * bits_px + 7) // 8
    bpp = max(1, bits_px // 8)  # filter distance in bytes
    raw = zlib.decompress(idat)
    rows, prev = [], bytearray(stride)
    for y in range(h):
        start = y * (stride + 1)
        ftype, line = raw[start], bytearray(raw[start + 1:start + 1 + stride])
        for i in range(stride):
            a = line[i - bpp] if i >= bpp else 0
            b = prev[i]
            c = prev[i - bpp] if i >= bpp else 0
            if ftype == 1:
                line[i] = (line[i] + a) & 0xFF
            elif ftype == 2:
                line[i] = (line[i] + b) & 0xFF
            elif ftype == 3:
                line[i] = (line[i] + ((a + b) >> 1)) & 0xFF
            elif ftype == 4:
                line[i] = (line[i] + _paeth(a, b, c)) & 0xFF
            elif ftype != 0:
                raise SpriteError(f"{path.name}: bad PNG filter {ftype}")
        prev = line

        # Unpack samples (16-bit samples keep their high byte).
        if depth == 8:
            samples = list(line)
        elif depth == 16:
            samples = list(line[0::2])
        else:
            per_byte, mask = 8 // depth, (1 << depth) - 1
            samples = [(byte >> (8 - depth * (k + 1))) & mask
                       for byte in line for k in range(per_byte)]
        row = []
        for x in range(w):
            s = samples[x * channels:(x + 1) * channels]
            if ctype == 3:
                i = s[0]
                r, g, b = plte[i * 3:i * 3 + 3]
                a = trns[i] if trns is not None and i < len(trns) else 255
            elif ctype in (0, 4):
                v = s[0] * 255 // ((1 << depth) - 1) if depth < 8 else s[0]
                r = g = b = v
                a = s[1] if ctype == 4 else 255
            else:
                r, g, b = s[0], s[1], s[2]
                a = s[3] if ctype == 6 else 255
            row.append((r, g, b, a))
        rows.append(row)
    return w, h, rows


# --------------------------------------------------------------------------
# Palette and conversion
# --------------------------------------------------------------------------
def read_palette(path):
    colours = []
    for n, line in enumerate(path.read_text().splitlines(), 1):
        line = line.strip().lstrip("#")
        if not line or line.startswith(";"):
            continue
        if not re.fullmatch(r"[0-9a-fA-F]{6}", line):
            raise SpriteError(f"{path.name}:{n}: expected RRGGBB, got {line!r}")
        rgb = tuple(int(line[i:i + 2], 16) for i in (0, 2, 4))
        if any(v % 17 for v in rgb):
            raise SpriteError(f"{path.name}:{n}: {line} is not an RGB444 colour "
                              "(every channel must be 00, 11, 22 ... ff)")
        colours.append(rgb)
    if len(colours) != 16:
        raise SpriteError(f"{path.name}: needs 16 colours, has {len(colours)}")
    return colours


def to_indices(name, rows, palette, nearest):
    lookup = {rgb: i for i, rgb in enumerate(palette)}
    out, bad = [], {}
    for y, row in enumerate(rows):
        line = []
        for x, (r, g, b, a) in enumerate(row):
            if a < 128:
                line.append(TRANSPARENT)
                continue
            idx = lookup.get((r, g, b))
            if idx is None:
                idx = min(range(16), key=lambda i: sum((p - q) ** 2 for p, q in
                                                       zip(palette[i], (r, g, b))))
                bad.setdefault((r, g, b), []).append((x, y, idx))
            line.append(idx)
        out.append(line)
    for (r, g, b), where in bad.items():
        x, y, idx = where[0]
        pr, pg, pb = palette[idx]
        msg = (f"{name}: colour #{r:02x}{g:02x}{b:02x} is not in the palette "
               f"({len(where)} px, first at x={x} y={y}); "
               f"nearest is index {idx} #{pr:02x}{pg:02x}{pb:02x}")
        if not nearest:
            raise SpriteError(msg + " (use --nearest to accept it)")
        print("warning: " + msg, file=sys.stderr)
    return out


def rotate_cw(pixels):
    h = len(pixels)
    return [[pixels[h - 1 - x][y] for x in range(h)] for y in range(len(pixels[0]))]


def pack(pixels):
    data = []
    for row in pixels:
        padded = row + [TRANSPARENT] * (len(row) % 2)
        data += [padded[x] | (padded[x + 1] << 4) for x in range(0, len(padded), 2)]
    return data


def emit_bitmap(lines, pixels, indent):
    w = len(pixels[0])
    per_row = (w + 1) // 2
    data = pack(pixels)
    for y, row in enumerate(pixels):
        hexes = ", ".join(f"0x{v:02X}" for v in data[y * per_row:(y + 1) * per_row])
        art = "".join("." if v == TRANSPARENT else f"{v:X}" for v in row)
        lines.append(f"{indent}{hexes},  // {art}")


def c_name(stem):
    name = re.sub(r"[^0-9A-Za-z]+", "_", stem).strip("_").upper()
    if not name or name[0].isdigit():
        name = "_" + name
    return "SPR_" + name


# --------------------------------------------------------------------------
GENERATED = "GENERATED by scripts/png2h.py"


def emit_sprites(lines, pngs, palette, nearest, names):
    for png in pngs:
        stem = png.name[:-4]
        rotations, frames = 1, 1
        m = re.fullmatch(r"(.+)\.r4", stem, re.IGNORECASE)
        if m:
            stem, rotations = m.group(1), 4
        m = re.fullmatch(r"(.+)\.f([0-9]+)", stem, re.IGNORECASE)
        if m:
            stem, frames = m.group(1), int(m.group(2))
            if frames < 1:
                raise SpriteError(f"{_rel(png)}: .f needs at least 1 frame")
        if rotations > 1 and frames > 1:
            raise SpriteError(f"{_rel(png)}: use .r4 or .fN, not both")
        name = c_name(stem)
        where = _rel(png)
        if name in names:
            raise SpriteError(f"{where} and {names[name]} both make {name}")
        names[name] = where

        w, h, rows = read_png(png)
        pixels = to_indices(where, rows, palette, nearest)
        if rotations == 4 and w != h:
            raise SpriteError(f"{where}: .r4 needs a square sprite, this one is {w}x{h}")
        if w % frames:
            raise SpriteError(f"{where}: {w} px wide does not split into {frames} frames")
        fw = w // frames
        size = (fw + 1) // 2 * h

        if frames > 1:
            note = f": {frames} frames, left to right"
        elif rotations == 4:
            note = ": as drawn, then 90, 180, 270 degrees clockwise"
        else:
            note = ""
        lines.append(f"// {png.name}, {fw}x{h}{note}")
        lines.append(f"#define {name}_W {fw}")
        lines.append(f"#define {name}_H {h}")
        if frames > 1:
            lines.append(f"#define {name}_FRAMES {frames}")
            lines.append(f"static const uint8_t {name}[{frames}][{size}] = {{")
            for f in range(frames):
                lines.append(f"    {{  // frame {f}")
                emit_bitmap(lines, [row[f * fw:(f + 1) * fw] for row in pixels], "        ")
                lines.append("    },")
        elif rotations == 1:
            lines.append(f"static const uint8_t {name}[{size}] = {{")
            emit_bitmap(lines, pixels, "    ")
        else:
            lines.append(f"static const uint8_t {name}[4][{size}] = {{")
            for turn in range(4):
                lines.append(f"    {{  // {turn * 90} degrees")
                emit_bitmap(lines, pixels, "        ")
                lines.append("    },")
                pixels = rotate_cw(pixels)
        lines += ["};", ""]


def build_headers(sprite_dir, palette_path, nearest):
    """Return {header file name: text}: sprites.h from sprite_dir/*.png (with the
    palette), and <folder>.h from each sprite_dir/<folder>/*.png."""
    palette = read_palette(palette_path)
    folders = sorted(d for d in sprite_dir.iterdir()
                     if d.is_dir() and not d.name.startswith(".") and any(d.glob("*.png")))
    for d in folders:
        if c_name(d.name) == c_name("sprites"):
            raise SpriteError(f"{_rel(d)}: a folder can't be called 'sprites', "
                              "its header would replace sprites.h")
    root_pngs = sorted(sprite_dir.glob("*.png"))
    if not root_pngs and not folders:
        raise SpriteError(f"no PNG files in {sprite_dir}")

    names, headers = {}, {}
    lines = [
        f"// sprites.h - {GENERATED} from "
        f"{_rel(sprite_dir)}/*.png. Do not edit: edit the PNGs and run",
        "//     python3 scripts/png2h.py",
        "//",
        "// Bitmaps for gfx_blit(): 4 bpp, 2 px a byte (the even x in the low nibble),",
        "// each row padded to a whole byte. The comments show the palette index of each",
        "// pixel in hex, '.' = transparent (index 15).",
        "//",
        "//   gfx_blit(SPR_DRILL, x, y, SPR_DRILL_W, SPR_DRILL_H, SPRITE_TRANSPARENT);",
        "//   gfx_blit(SPR_CONVEYOR[dir], x, y, SPR_CONVEYOR_W, SPR_CONVEYOR_H, -1);",
        "//",
        "// Sprites in a folder, sprites/<folder>/*.png, are in their own header, <folder>.h,",
        "// next to this one.",
        "#pragma once",
        "#include <stdint.h>",
        "",
        "#define SPRITE_TRANSPARENT 15   // palette index skipped by gfx_blit() and gfx_sprite4()",
        "",
        f"// The palette, RGB444, from {_rel(palette_path)}. Not applied here:",
        "// call pal::init(SPRITE_PALETTE) in setup().",
        "static const uint16_t SPRITE_PALETTE[16] = {",
    ]
    for i, (r, g, b) in enumerate(palette):
        note = "  (transparent)" if i == TRANSPARENT else ""
        lines.append(f"    0x{r >> 4:X}{g >> 4:X}{b >> 4:X},  // {i:2d} #{r:02x}{g:02x}{b:02x}{note}")
    lines += ["};", ""]
    emit_sprites(lines, root_pngs, palette, nearest, names)
    headers["sprites.h"] = ("\n".join(lines), len(root_pngs))

    for d in folders:
        pngs = sorted(d.glob("*.png"))
        file = re.sub(r"[^0-9A-Za-z]+", "_", d.name).strip("_").lower() + ".h"
        lines = [
            f"// {file} - {GENERATED} from "
            f"{_rel(d)}/*.png. Do not edit: edit the PNGs and run",
            "//     python3 scripts/png2h.py",
            "//",
            "// Same format as sprites.h, which holds the palette and SPRITE_TRANSPARENT.",
            "#pragma once",
            '#include "sprites.h"',
            "",
        ]
        emit_sprites(lines, pngs, palette, nearest, names)
        headers[file] = ("\n".join(lines), len(pngs))
    return headers


def _rel(path):
    try:
        return path.resolve().relative_to(ROOT).as_posix()
    except ValueError:
        return str(path)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--sprites", type=Path, default=ROOT / "sprites", help="folder of PNGs")
    ap.add_argument("--palette", type=Path, help="Lospec .hex palette (default: the only *.hex in --sprites)")
    ap.add_argument("--out", type=Path, default=ROOT / "DiamondMine" / "src" / "sprites",
                    help="folder for the headers")
    ap.add_argument("--nearest", action="store_true", help="map colours outside the palette to the nearest one")
    args = ap.parse_args()

    try:
        palette = args.palette
        if palette is None:
            found = sorted(args.sprites.glob("*.hex"))
            if len(found) != 1:
                raise SpriteError(f"expected one .hex palette in {args.sprites}, found {len(found)}; "
                                  "pass --palette")
            palette = found[0]
        headers = build_headers(args.sprites, palette, args.nearest)
        args.out.mkdir(parents=True, exist_ok=True)
    except (SpriteError, OSError, zlib.error) as e:
        print(f"png2h: error: {e}", file=sys.stderr)
        return 1

    for file, (text, count) in headers.items():
        out = args.out / file
        old = out.read_text() if out.exists() else None
        if old == text:
            print(f"png2h: {_rel(out)} is up to date ({count} sprites)")
        else:
            out.write_text(text)
            print(f"png2h: wrote {_rel(out)} ({count} sprites)")
    # A header this script wrote for a folder that is gone.
    for out in sorted(args.out.glob("*.h")):
        if out.name not in headers and GENERATED in out.read_text().split("\n", 1)[0]:
            out.unlink()
            print(f"png2h: removed {_rel(out)} (no sprites/{out.stem}/ any more)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
