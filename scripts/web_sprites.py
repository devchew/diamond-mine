#!/usr/bin/env python3
"""Draw the game's sprites as PNGs for the web page: sprites/**/*.chgspr -> web/img/*.png.
Run it after changing a sprite the page shows. Frames go side by side (the belt's one under
the other, so it can repeat), one screen pixel is one PNG pixel
(CSS scales them up). Usage: python3 scripts/web_sprites.py"""
import json
import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "web" / "img"
SPRITES = [  # sprite, PNG name, zoom
    ("diamond-icon", "diamond", 1),
    ("diamond-icon", "icon", 12),
    ("map/empty", "ground", 1),
    ("conveyor/conveyor_r", "belt", 1),
    ("drill/drill_r", "drill", 1),
    ("smelter/smelter_r", "smelter", 1),
    ("crusher/crusher_r", "crusher", 1),
    ("splitter/splitter_r", "splitter", 1),
    ("icons/dynamite", "dynamite", 1),
    ("items/coal", "item-coal", 1),
    ("items/iron_ore", "item-iron-ore", 1),
    ("items/iron_bar", "item-iron-bar", 1),
    ("items/silver_bar", "item-silver-bar", 1),
    ("items/diamond", "item-diamond", 1),
]
TRANSPARENT = 15


def png(width, height, rows, palette):
    """An indexed PNG, 8 bits a pixel, with the last colour transparent."""
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 3, 0, 0, 0))
            + chunk(b"PLTE", b"".join(palette))
            + chunk(b"tRNS", bytes([255] * TRANSPARENT + [0]))
            + chunk(b"IDAT", zlib.compress(b"".join(b"\0" + bytes(r) for r in rows), 9))
            + chunk(b"IEND", b""))


def main():
    palette = [bytes.fromhex(c) for c in (ROOT / "sprites/diamond-mine.hex").read_text().split()]
    OUT.mkdir(parents=True, exist_ok=True)
    for sprite, name, zoom in SPRITES:
        data = json.loads((ROOT / "sprites" / (sprite + ".chgspr")).read_text())
        rows = []
        frames = data["frames"]
        if name == "belt":
            frames = [[line for frame in frames for line in frame]]
        for y in range(len(frames[0])):
            row = [int(p, 16) for frame in frames for p in frame[y] for _ in range(zoom)]
            rows += [row] * zoom
        (OUT / (name + ".png")).write_bytes(png(len(rows[0]), len(rows), rows, palette))
        print(f"{name}.png {len(rows[0])}x{len(rows)}")


main()
