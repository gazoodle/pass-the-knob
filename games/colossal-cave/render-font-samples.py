# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Regenerate the size trials from the Roboto variable font used by tools/make_font.py."""

from pathlib import Path
import runpy
import sys

from PIL import Image


game = Path(__file__).resolve().parent
draw_font = runpy.run_path(game.parents[1] / 'tools/make_font.py')['draw']
sample = 'You see keys.'

for size in (10, 12, 14, 16, 18):
    ascent, descent, glyphs, coverage = draw_font(sys.argv[1], size, 500)
    letters = [glyphs[ord(character) - 32] for character in sample]
    mask = Image.new('L', (4 + sum(letter[5] for letter in letters), ascent + descent + 4))
    pen = 2
    for offset, width, height, left, top, advance in letters:
        for y in range(height):
            for x in range(width):
                packed = coverage[offset + y * ((width + 1) // 2) + x // 2]
                alpha = 17 * ((packed & 15) if x % 2 else packed >> 4)
                if alpha:
                    mask.putpixel((pen + left + x, ascent + 2 + top + y), alpha)
        pen += advance
    image = Image.new('RGBA', mask.size, '#f1e8d5')
    image.putalpha(mask)
    image.save(game / 'web' / 'fonts' / f'roboto-{size}.png')
