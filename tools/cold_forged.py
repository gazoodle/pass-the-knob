# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""The silver TM beside the B on the leaflet and the dial's final still."""

from PIL import Image, ImageDraw, ImageOps


def trade_mark(image):
    # Coordinates on the 360-pixel dial. Draw large for a smooth edge in print.
    mask = Image.new("L", (180, 80))
    pen = ImageDraw.Draw(mask)
    pen.rectangle((0, 0, 75, 15), 255)
    pen.rectangle((29, 0, 46, 79), 255)
    pen.polygon([(90, 80), (90, 0), (110, 0), (135, 43), (160, 0), (180, 0),
                 (180, 80), (163, 80), (163, 27), (140, 65), (130, 65),
                 (107, 27), (107, 80)], 255)
    scale = image.width / 360
    pos = (round(331 * scale), round(162 * scale))
    size = (round(18 * scale), round(8 * scale))
    mask = mask.resize(size, Image.Resampling.LANCZOS)
    silver = Image.linear_gradient("L").resize(size)
    ink = ImageOps.colorize(silver, "#ffffff", "#a3b5c8")
    if image.mode == "P":
        # Keep the still's palette and every index outside the lettering.
        tile = image.crop((*pos, pos[0] + size[0], pos[1] + size[1])).convert("RGB")
        tile.paste(ink, mask=mask)
        ink = tile.quantize(palette=image, dither=Image.Dither.NONE)
        mask = mask.point(lambda a: 255 if a else 0)
    image.paste(ink, pos, mask)
