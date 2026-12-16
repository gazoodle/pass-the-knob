// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#include "../../engine/font.h"

int main(int count, char **arguments) {
  if (count != 2) return 2;
  const struct Sample {
    const char *name;
    const engine::Font &font;
    std::string_view example = "You see keys.";
  } samples[] = {
    {"fine", engine::fine_font}, {"reading", engine::reading_font}, {"note", engine::note_font},
    {"small", engine::small_font}, {"body", engine::body_font}, {"large", engine::large_font},
    {"heading", engine::heading_font}, {"title", engine::title_font}, {"banner", engine::banner_font},
    {"giant", engine::giant_font, "42"}, {"poster", engine::poster_font, "42"},
  };
  for (const auto &sample : samples) {
    int width = 4;
    for (const char character : sample.example) width += sample.font.glyphs[character - engine::Font::first].advance;
    const int baseline = sample.font.ascent + 2;
    const int height = baseline + sample.font.descent + 2;
    std::vector<char> pixels(width * height);
    int pen = 2;
    for (const char character : sample.example) {
      const auto &glyph = sample.font.glyphs[character - engine::Font::first];
      const auto *row = sample.font.coverage + glyph.offset;
      for (int y = 0; y < glyph.height; ++y, row += (glyph.width + 1) / 2) {
        for (int x = 0; x < glyph.width; ++x) {
          const unsigned alpha = 17 * (x % 2 ? row[x / 2] & 15 : row[x / 2] >> 4);
          const int left = pen + glyph.left + x, top = baseline + glyph.top + y;
          if (alpha && left >= 0 && left < width && top >= 0 && top < height) pixels[top * width + left] = char(alpha);
        }
      }
      pen += glyph.advance;
    }
    std::ofstream file(std::string(arguments[1]) + '/' + sample.name + ".pgm", std::ios::binary);
    file << "P5\n" << width << ' ' << height << "\n255\n";
    file.write(pixels.data(), pixels.size());
    if (!file) return 1;
  }
}
