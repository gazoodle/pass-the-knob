// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The engine's fonts: Roboto, with a few emoji from Noto Emoji, drawn once on a computer by
// tools/make_font.py into fonts/font_data.cpp, so the knob needs no font file and draws the same
// pixels as a host test.
#pragma once
#include <cstddef>
#include <cstdint>

namespace engine {

struct Glyph {
  uint32_t offset;      // Where its coverage starts.
  uint8_t width, height;
  int8_t left, top;     // From the pen, on the baseline, to the glyph's top left. Top is negative.
  uint8_t advance;      // How far the pen moves on.
};

struct Font {
  int ascent, descent;      // The line's height above and below the baseline.
  const Glyph *glyphs;      // For ' ' to '~', then the characters beyond ASCII (`extras`).
  const uint8_t *coverage;  // Each glyph's pixels, 0 to 15, two to a byte, each row from a new byte.

  static constexpr char first = ' ', last = '~';
  int line() const { return ascent + descent; }
};

extern const Font title_font;  // 40 pixels, bold.
extern const Font body_font;   // 26 pixels.
extern const Font small_font;  // 20 pixels.
extern const Font large_font;  // 30 pixels, regular weight.
extern const Font plain_font;  // 20 pixels, regular weight.
extern const Font fine_font;     // 12 pixels: the smallest that reads on the knob.
extern const Font reading_font;  // 14 pixels: a long description.
extern const Font note_font;     // 16 pixels.
extern const Font banner_font;   // 48 pixels, bold.
extern const Font giant_font;    // 64 pixels, bold: a score, a countdown.
extern const Font heading_font;  // 36 pixels, medium weight.
extern const Font poster_font;   // 96 pixels, bold: a number or a word that fills the screen.

// The characters beyond ASCII that every font has, by code, each with its place in a font's glyphs:
// the letters of Europe's Latin alphabets, a few signs and a few emoji. tools/make_font.py's EXTRA
// is the list. Text is UTF-8.
struct Extra {
  char32_t character;
  uint16_t glyph;
};
extern const Extra extras[];
extern const size_t extra_count;

}  // namespace engine
