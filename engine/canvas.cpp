// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "canvas.h"

#include <algorithm>
#include <string>
#include "third_party/qrcodegen/qrcodegen.h"

namespace engine {
namespace {

const Glyph &glyph_for(const Font &font, char32_t character) {
  if (character >= static_cast<char32_t>(Font::first) && character <= static_cast<char32_t>(Font::last))
    return font.glyphs[character - Font::first];

  const Extra *end = extras + extra_count;
  const Extra *found = std::lower_bound(extras, end, character, [](const Extra &extra, char32_t wanted) { return extra.character < wanted; });
  return font.glyphs[found != end && found->character == character ? found->glyph : '?' - Font::first];
}

// Calls `each` with the glyph of every character of a line of UTF-8. A byte that doesn't begin
// a character, or a character cut short, is one '?'. The variation selectors are skipped: a
// phone sends "❤" followed by U+FE0F to ask for it in colour, and that has no width.
template <typename Each>
void glyphs(const Font &font, std::string_view line, Each each) {
  for (size_t at = 0; at < line.size();) {
    const auto byte = static_cast<unsigned char>(line[at]);
    const int more = byte < 0x80 ? 0 : (byte & 0xE0) == 0xC0 ? 1 : (byte & 0xF0) == 0xE0 ? 2 : (byte & 0xF8) == 0xF0 ? 3 : -1;
    char32_t character = more == 0 ? byte : byte & (0x3F >> more);

    bool whole = more >= 0 && at + more < line.size();
    for (int i = 1; whole && i <= more; ++i) {
      const auto next = static_cast<unsigned char>(line[at + i]);
      whole = (next & 0xC0) == 0x80;
      character = character << 6 | (next & 0x3F);
    }

    if (whole) {
      at += more + 1;
    } else {
      character = '?';
      for (++at; at < line.size() && (static_cast<unsigned char>(line[at]) & 0xC0) == 0x80;) ++at;
    }
    if (character != U'︎' && character != U'️') each(glyph_for(font, character));
  }
}

}  // namespace

void Canvas::rect(int left, int top, int width, int height, Colour colour) {
  const int right = std::min(left + width, screen_size), bottom = std::min(top + height, screen_size);
  for (int y = std::max(top, 0); y < bottom; ++y)
    for (int x = std::max(left, 0); x < right; ++x) frame_[y * screen_size + x] = colour;
}

void Canvas::pixels(int left, int top, int width, int height, const uint8_t *data) {
  for (int y = std::max(top, 0); y < std::min(top + height, screen_size); ++y)
    for (int x = std::max(left, 0); x < std::min(left + width, screen_size); ++x) {
      const uint8_t *pixel = data + 2 * (static_cast<size_t>(y - top) * width + (x - left));
      frame_[y * screen_size + x] = static_cast<Colour>(pixel[0] | pixel[1] << 8);
    }
}

void Canvas::disc(Point centre, int radius, Colour colour) {
  for (int y = -radius; y <= radius; ++y)
    for (int x = -radius; x <= radius; ++x)
      if (x * x + y * y <= radius * radius) rect(centre.x + x, centre.y + y, 1, 1, colour);
}

// Lays `colour` over one pixel. Coverage is 0 to 15, as the fonts keep it, so the edges of
// letters are smooth against whatever is already there.
void Canvas::blend(int x, int y, Colour colour, int coverage) {
  if (x < 0 || y < 0 || x >= screen_size || y >= screen_size) return;

  Colour &pixel = frame_[y * screen_size + x];
  const auto mixed = [&](int shift, int mask) {
    const int under = (pixel >> shift) & mask, over = (colour >> shift) & mask;
    return ((under * (15 - coverage) + over * coverage) / 15) << shift;
  };
  pixel = static_cast<Colour>(mixed(11, 0x1F) | mixed(5, 0x3F) | mixed(0, 0x1F));
}

int Canvas::width(const Font &font, std::string_view line) {
  int width = 0;
  glyphs(font, line, [&](const Glyph &glyph) { width += glyph.advance; });
  return width;
}

void Canvas::text(const Font &font, std::string_view text, int centre, int baseline, Colour colour) {
  while (true) {
    const size_t end = text.find('\n');
    const std::string_view line = text.substr(0, end);

    int pen = centre - width(font, line) / 2;
    glyphs(font, line, [&](const Glyph &glyph) {
      const uint8_t *row = font.coverage + glyph.offset;
      for (int y = 0; y < glyph.height; ++y, row += (glyph.width + 1) / 2)
        for (int x = 0; x < glyph.width; ++x) {
          const int coverage = x % 2 ? row[x / 2] & 0x0F : row[x / 2] >> 4;
          if (coverage) blend(pen + glyph.left + x, baseline + glyph.top + y, colour, coverage);
        }
      pen += glyph.advance;
    });

    if (end == std::string_view::npos) return;
    text.remove_prefix(end + 1);
    baseline += font.line();
  }
}

// Version 10 holds over 200 characters, far more than an address needs.
std::vector<std::string> qr_rows(std::string_view text) {
  constexpr int largest_version = 10;
  uint8_t code[qrcodegen_BUFFER_LEN_FOR_VERSION(largest_version)], scratch[qrcodegen_BUFFER_LEN_FOR_VERSION(largest_version)];
  const std::string terminated(text);
  if (!qrcodegen_encodeText(terminated.c_str(), scratch, code, qrcodegen_Ecc_MEDIUM, qrcodegen_VERSION_MIN, largest_version,
                            qrcodegen_Mask_AUTO, true))
    return {};

  std::vector<std::string> rows(qrcodegen_getSize(code));
  for (size_t y = 0; y < rows.size(); ++y)
    for (size_t x = 0; x < rows.size(); ++x) rows[y] += qrcodegen_getModule(code, static_cast<int>(x), static_cast<int>(y)) ? '1' : '0';
  return rows;
}

bool Canvas::qr(std::string_view text, Point centre, int side) {
  // The standard asks for four modules of white round a code; two is enough for phones, and
  // the round screen has no room to spare. Modules under three pixels are too fine to scan off
  // this screen.
  constexpr int quiet = 2, smallest_module = 3;

  const std::vector<std::string> rows = qr_rows(text);
  const int modules = static_cast<int>(rows.size());
  const int module = side / (modules + 2 * quiet);
  if (modules == 0 || module < smallest_module) return false;

  rect(centre.x - side / 2, centre.y - side / 2, side, side, white);
  const int left = centre.x - modules * module / 2, top = centre.y - modules * module / 2;
  for (int y = 0; y < modules; ++y)
    for (int x = 0; x < modules; ++x)
      if (rows[y][x] == '1') rect(left + x * module, top + y * module, module, module, black);
  return true;
}

}  // namespace engine
