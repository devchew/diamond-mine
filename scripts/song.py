#!/usr/bin/env python3
"""The game's music: writes lib/MineCore/src/mine/audio/song.h, a song in ATMlib's (version 1) format.

    python3 scripts/song.py

Slow and sparse, for a factory at work: A minor, six sections of 8 bars, 8 eighths a bar. It loops
with no break: the first section, the calmest, follows the last.
Notes are like A1 or F#1. As on the Arduboy they sound lower than their names: A0 is 210 Hz, the
lowest, C0, is 125 Hz.
"""
import re
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "lib/MineCore/src/mine/audio/song.h"
TICKS = 16  # an eighth note; at tempo 25 there are 50 ticks a second
BAR = 8

NAMES = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def note(name):
    m = re.fullmatch(r"([A-G])(#?)(\d)", name)
    n = 1 + NAMES[m[1]] + (m[2] == "#") + 12 * int(m[3])
    assert 1 <= n <= 63, name
    return n


def wait(ticks):
    out = []
    while ticks:
        n = min(ticks, 64)
        out.append(0x9F + n)
        ticks -= n
    return out


def notes(text, vol):
    """ "NOTE:eighths" tokens, R a rest; :1 can be left out. A ! makes a note louder."""
    out = []
    for tok in text.split():
        name, _, length = tok.partition(":")
        if name != "R":
            v = vol * 3 // 2 if name.endswith("!") else vol
            out += [0x40, v, note(name.rstrip("!"))]
        out += wait(round(float(length or 1) * TICKS))
    return out


VOLUME_SLIDE = 0x42  # step, ticks between steps - 1
TRANSPOSE = 0x4C
VIBRATO = 0x50
TEMPO = 0x9D
REPEAT = 0x9E
STOP = 0x9F
RETURN = 0xFE

tracks = {}


def track(name, data):
    tracks[name] = [b if isinstance(b, str) else b & 0xFF for b in data] + [RETURN]


def call(name, times=1):
    return [0xFC, name] if times == 1 else [0xFD, times - 1, name]


def bars(roots, name):
    """A pattern written on A, once a bar on each root: semitones from A."""
    out, i = [], 0
    while i < len(roots):
        n = 1
        while i + n < len(roots) and roots[i + n] == roots[i]:
            n += 1
        out += [TRANSPOSE, roots[i]] + call(name, n)
        i += n
    return out


# The chords of each section, a root a bar.
INTRO = [0, 0, -4, -4, 3, -2, -5, -5]        # Am . F . C G Em .
THEME = [0, -4, 5, -5, 0, -4, -5, -5]        # Am F Dm Em Am F Em .
MACHINES = [0, 0, 0, 0, 5, 5, -5, -5]        # Am . . . Dm . Em .
OPEN = [-4, -2, 0, 0, -4, -2, -5, -5]        # F G Am . F G Em .
THEME_UP = [r + 5 for r in THEME]            # the theme again, a fourth up
FURNACE = [0, 0, 3, 3, -2, -2, -5, -5]       # Am . C . G . Em .

# Pulse: a low figure, an open one, and two for the machines.
track("figure", notes("A0! R:2 E1 R:2 A0 R", 20))
track("open", notes("A0! R A1 E1 R A1 R E1", 17))
track("machine", notes("A0! A0 E1 R A0! A0 G1 R", 18))
track("furnace", notes("A0! R A0 A0 G1 R E1 D1", 18))
# Triangle: a drone on the root.
track("drone", notes("A0:8", 52))
# Noise: a hiss a bar, a press at work, and a busier one.
track("hiss", notes("C0:8", 9))
track("press", notes("C0! R C0:.5 C0:.5 R C0! R C0 R", 14))
track("hammer", notes("C0! R:.5 C0:.5 C0 R C0! C0:.5 C0:.5 C0 R", 13))
# Square: the melodies, a section each.
track("call", notes("R:8 R:8 R:8 R:8  E2:4 D2:4  B1:8  G1:4 B1:4  R:8", 24))
track("theme", notes("A1:4 C2:4  C2:4 A1:4  D2:6 F2:2  E2:8  E2:4 D2:2 C2:2  A1:8  B1:4 G1:4  E1:8", 24))
track("slow", notes("R:8 R:8 A1:8 C2:8  D2:8 F2:8 E2:8 B1:8", 24))
track("rise", notes("C2:3 A1 F1:4  D2:3 B1 G1:4  E2:6 C2:2  A1:8  C2:3 E2 F2:4  G2:3 F2 D2:4  E2:8  R:4 B1:4", 22))

ENTRY = ["pulse", "square", "triangle", "noise"]
track("pulse", [TEMPO, 25, REPEAT] + ENTRY + [VOLUME_SLIDE, -1, 1]
      + bars(INTRO + THEME, "figure") + bars(MACHINES, "machine")
      + bars(OPEN, "open") + bars(THEME_UP, "figure") + bars(FURNACE, "furnace") + [STOP])
track("square", [VOLUME_SLIDE, -1, 3, VIBRATO, 2, 5, TRANSPOSE, 0]
      + call("call") + call("theme") + call("slow") + call("rise")
      + [TRANSPOSE, 5] + call("theme") + [TRANSPOSE, -12] + call("slow") + [STOP])
track("triangle", [VOLUME_SLIDE, -1, 2]
      + bars(INTRO + THEME + MACHINES + OPEN + THEME_UP + FURNACE, "drone") + [STOP])
track("noise", [VOLUME_SLIDE, -1, 0] + call("hiss", 8) + call("press", 16) + call("hiss", 8)
      + call("press", 8) + call("hammer", 8) + [STOP])


def length(name):
    """Ticks a track plays for: the channels must end together."""
    total, i, data = 0, 0, tracks[name]
    args = {0x40: 1, VOLUME_SLIDE: 2, TRANSPOSE: 1, VIBRATO: 2, TEMPO: 1, REPEAT: 4, STOP: 0, RETURN: 0}
    while i < len(data):
        b = data[i]
        if b == 0xFC:
            total += length(data[i + 1])
            i += 2
        elif b == 0xFD:
            total += (data[i + 1] + 1) * length(data[i + 2])
            i += 3
        elif b in args:
            i += 1 + args[b]
        else:
            total += b - 0x9F if b >= 64 else 0
            i += 1
    return total


def main():
    ticks = {length(n) for n in ENTRY}
    assert len(ticks) == 1, f"the channels end apart: {[length(n) for n in ENTRY]}"
    index = {n: i for i, n in enumerate(tracks)}
    code = {n: [index[b] if isinstance(b, str) else b for b in d] for n, d in tracks.items()}
    at, starts = 0, []
    for d in code.values():
        starts += [at & 0xFF, at >> 8]
        at += len(d)
    text = "// GENERATED by scripts/song.py - do not edit.\n#pragma once\n#include <stdint.h>\n\n"
    size = 1 + len(starts) + 4 + at
    text += f"// ATMlib song, {size} bytes, {ticks.pop() / 50:.0f} s\nstatic const uint8_t SONG[] = {{\n"
    text += f"    {len(tracks)}, // tracks; where each starts:\n    " + ", ".join(map(str, starts)) + ",\n"
    text += "    " + ", ".join(str(index[n]) for n in ENTRY) + ", // the channels' tracks\n"
    for n, d in code.items():
        text += f"    // {index[n]}: {n}\n"
        for i in range(0, len(d), 20):
            text += "    " + ", ".join(map(str, d[i:i + 20])) + ",\n"
    OUT.write_text(text + "};\n")
    print(f"{OUT}: {size} bytes")


if __name__ == "__main__":
    main()
