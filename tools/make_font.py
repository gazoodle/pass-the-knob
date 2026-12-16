#!/usr/bin/env python3
# NEVER TEST THIS
# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Draws the engine's fonts from Roboto, and their few emoji from Noto Emoji, into
engine/fonts/font_data.cpp.

Neither font is kept in the repository. Fetch "Roboto[wdth,wght].ttf" from
https://github.com/google/fonts/tree/main/ofl/roboto and "NotoEmoji[wght].ttf" from
https://github.com/google/fonts/tree/main/ofl/notoemoji, and run, with Pillow installed:

    python3 tools/make_font.py <Roboto's .ttf> <Noto Emoji's .ttf> [--redraw]

A font that is already in the file is kept as it is, and only new fonts, and characters new
to EXTRA, are drawn: another computer's FreeType draws a few pixels in a few hundred a shade
differently, and the fonts the pages were laid out with must not shift because one was added.
--redraw draws them all.

Each glyph is kept as its coverage, 0 to 15, two pixels to a byte, row by row.
"""
import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

# name, size in pixels, weight
FONTS = [
    ("title_font", 40, 700),
    ("body_font", 26, 500),
    ("small_font", 20, 500),
    # The two the Yule prototype drew its screens with.
    ("large_font", 30, 400),
    ("plain_font", 20, 400),
    # Chosen on the knob's own screen (owner, 2026-12-13): 12 is the smallest that reads, 14
    # suits a long description, and 10 is too small. 48 and 64 are for a score or a big title.
    ("fine_font", 12, 500),
    ("reading_font", 14, 500),
    ("note_font", 16, 500),
    ("banner_font", 48, 700),
    ("giant_font", 64, 700),
    ("heading_font", 36, 500),  # Medium, to be told from the 40 bold beside it.
    ("poster_font", 96, 700),  # Two lines of it fill the screen. Near the format's limit of about 125.
]
FIRST, LAST = 32, 126  # The printable ASCII characters.
# Then these, in this order, which is the glyphs' order in every font. A new one goes on the end,
# so that the glyphs already drawn keep their places. The file lists them by code for the engine.
EMOJI = "❤⭐✔❌\U0001F3B5❄\U0001F384\U0001F381\U0001F3C6\U0001F600"
EXTRA = "£°…" + EMOJI + "".join(
    # The letters of every European language written in the Latin alphabet, with Latin-1's
    # punctuation and signs, so a name or a word is spelt as its owner spells it (owner,
    # 2026-12-15). Soft hyphen is left out: it is never drawn.
    [chr(code) for code in range(0xA1, 0x180) if chr(code) not in "£°\u00AD"]
    # Romanian's comma below, the quotes and dashes a phone's keyboard types, a bullet and the euro.
    + list("\u0218\u0219\u021A\u021B\u2018\u2019\u201A\u201C\u201D\u201E\u2013\u2014\u2022\u20AC"))
# Emoji are drawn from Noto Emoji, smaller, so that they sit in a line of text.
EMOJI_SCALE = 0.8
# Noto Emoji draws the red heart with stripes to stand for red, which reads oddly in one colour on
# the knob, so it is drawn with the solid heart of the suit of cards.
SHAPE = {"\u2764": "\u2665"}
OUT = Path(__file__).resolve().parent.parent / "engine" / "fonts" / "font_data.cpp"


def characters():
    return [chr(code) for code in range(FIRST, LAST + 1)] + list(EXTRA)


def draw(paths, size, weight, start=0, offset=0):
    """The font's metrics, and its glyphs and their coverage from characters()[start] on, the
    coverage counted from `offset`."""
    text = ImageFont.truetype(paths[0], size)
    text.set_variation_by_axes([weight, 100])  # This file's axes are weight, then width.
    emoji = ImageFont.truetype(paths[1], round(size * EMOJI_SCALE))
    emoji.set_variation_by_axes([min(weight, 700)])
    ascent, descent = text.getmetrics()
    glyphs, data = [], bytearray()
    for index, char in enumerate(characters()[start:], start):
        font = emoji if char in EMOJI else text
        char = SHAPE.get(char, char)
        left, top, right, bottom = font.getbbox(char, anchor="ls")
        width, height = max(right - left, 0), max(bottom - top, 0)
        assert width < 256 and height < 256 and -128 <= left < 128 and -128 <= top < 128, (char, size)
        glyphs.append((offset + len(data), width, height, left, top, round(font.getlength(char))))
        if width == 0 or height == 0:
            continue
        image = Image.new("L", (width, height), 0)
        ImageDraw.Draw(image).text((-left, -top), char, font=font, fill=255, anchor="ls")
        pixels = image.tobytes()
        for y in range(height):
            row = [pixels[y * width + x] >> 4 for x in range(width)]
            if width % 2:
                row.append(0)
            data.extend(row[i] << 4 | row[i + 1] for i in range(0, len(row), 2))
    return ascent, descent, glyphs, data


def kept(name):
    """A font's glyphs' lines, its coverage and its own line, as the file has them now, or
    nothing if it isn't there."""
    was = OUT.read_text() if OUT.is_file() else ""
    glyphs = re.search(rf"^const Glyph {name}_glyphs\[\] = \{{\n(.*?)^\}};$", was, re.S | re.M)
    coverage = re.search(rf"^const uint8_t {name}_coverage\[\] = \{{\n(.*?)^\}};$", was, re.S | re.M)
    font = re.search(rf"^const Font {name}\{{.*\}};$", was, re.M)
    if not (glyphs and coverage and font):
        return None
    return glyphs.group(1).splitlines(), bytearray(int(b) for b in re.findall(r"\d+", coverage.group(1))), font.group(0)


def main():
    paths, redraw = sys.argv[1:3], "--redraw" in sys.argv[3:]
    out = [
        "// Generated by tools/make_font.py from Roboto and Noto Emoji. Do not edit.",
        "// Roboto is Copyright 2011 The Roboto Project Authors, and Noto Emoji Copyright 2013",
        "// Google LLC, both under the SIL Open Font License, Version 1.1, which is beside this",
        "// file as OFL.txt.",
        '#include "../font.h"',
        "",
        "namespace engine {",
        "namespace {",
    ]
    tail = []
    for name, size, weight in FONTS:
        was = None if redraw else kept(name)
        if was:
            # The glyphs it has are kept, and only characters added to EXTRA since are drawn.
            lines, data, font_line = was
            *_, glyphs, more = draw(paths, size, weight, len(lines), len(data))
            if glyphs:
                print(f"Drawing {len(glyphs)} more for {name}")
            lines += [f"    {{{o}, {w}, {h}, {l}, {t}, {a}}}," for o, w, h, l, t, a in glyphs]
            data += more
            tail.append(font_line)
        else:
            print(f"Drawing {name}")
            ascent, descent, glyphs, data = draw(paths, size, weight)
            lines = [f"    {{{o}, {w}, {h}, {l}, {t}, {a}}}," for o, w, h, l, t, a in glyphs]
            tail.append(f"const Font {name}{{{ascent}, {descent}, {name}_glyphs, {name}_coverage}};")
        out.append(f"const Glyph {name}_glyphs[] = {{")
        out += lines
        out.append("};")
        out.append(f"const uint8_t {name}_coverage[] = {{")
        out += ["    " + ",".join(str(b) for b in data[i:i + 32]) + "," for i in range(0, len(data), 32)]
        out.append("};")
    # The extra characters by code, for the engine to find a glyph by halving.
    extras = sorted((ord(char), LAST - FIRST + 1 + index) for index, char in enumerate(EXTRA))
    out += ["}  // namespace", ""] + tail + ["", "const Extra extras[] = {"]
    out += [f"    {{0x{code:X}, {glyph}}}," for code, glyph in extras]
    out += ["};", f"const size_t extra_count = {len(extras)};", "", "}  // namespace engine", ""]
    OUT.write_text("\n".join(out))
    print(f"Wrote {OUT}")


if __name__ == "__main__":
    main()
