// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A picture that fills the screen behind a page's words: a pack's `art` file, or one painted
// here for whatever has none, so every page that takes a picture has one. A picture is the
// whole screen as Canvas::pixels() takes it: two bytes a pixel, low byte first, row by row.
#pragma once
#include <algorithm>
#include <cstdint>
#include <string_view>
#include <vector>
#include "canvas.h"

namespace engine {

inline constexpr size_t picture_bytes = static_cast<size_t>(screen_size) * screen_size * 2;

// A pixel's share of the rounding, 0 to 255, in a pattern that repeats every four pixels. The
// screen has 32 levels of red and blue, so a slow change of light across it shows as bands
// unless the rounding is spread about like this.
inline int grain(int x, int y) {
  static constexpr int order[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  return order[y & 3][x & 3] * 16 + 8;
}

// Paints a picture from a name: a colour and a scatter of soft discs that the name chooses, so
// each game's is its own and is the same every time. It stands in until a pack has an `art`.
inline void placeholder(std::string_view name, std::vector<uint8_t> &into) {
  static constexpr int palette[][3] = {{52, 120, 196}, {176, 70, 110}, {40, 150, 120}, {200, 120, 40}, {120, 90, 190}, {60, 140, 160}};
  uint32_t hash = 2166136261u;  // FNV-1a.
  for (const char character : name) hash = (hash ^ static_cast<uint8_t>(character)) * 16777619u;
  const int *colour = palette[hash % 6];

  struct Disc {
    int x, y, radius;
  } discs[6];
  for (Disc &disc : discs) {
    hash = hash * 1664525u + 1013904223u;
    disc = {static_cast<int>(hash >> 8) % screen_size, static_cast<int>(hash >> 17) % 220, 30 + static_cast<int>(hash >> 26)};
  }

  into.resize(picture_bytes);
  for (int y = 0; y < screen_size; ++y)
    for (int x = 0; x < screen_size; ++x) {
      // Brightest at the top, and a little brighter for each disc the pixel is in.
      int light = 150 + 100 * (screen_size - y) / screen_size;
      for (const Disc &disc : discs)
        if ((x - disc.x) * (x - disc.x) + (y - disc.y) * (y - disc.y) <= disc.radius * disc.radius) light += 22;
      const auto part = [&](int of) { return std::min(255, colour[of] * light / 256 + (light > 250 ? light - 250 : 0)); };
      const int spread = grain(x, y);
      const Colour pixel = rgb(std::min(255, part(0) + spread / 32), std::min(255, part(1) + spread / 64), std::min(255, part(2) + spread / 32));
      into[2 * (y * screen_size + x)] = static_cast<uint8_t>(pixel);
      into[2 * (y * screen_size + x) + 1] = static_cast<uint8_t>(pixel >> 8);
    }
}

// Makes a picture ready to have words on it. Outside the round glass it becomes `ground`, as
// every page is there. Inside it is darkened, a little at the top and more towards the bottom,
// where a page's words are, so white and gold text can be read on any picture.
inline void behind_words(std::vector<uint8_t> &picture, Colour ground) {
  constexpr int top = 200, bottom = 72, from = 110, to = 290;  // The light kept, out of 256, and the rows between.
  for (int y = 0; y < screen_size; ++y) {
    const int kept = y <= from ? top : y >= to ? bottom : top - (top - bottom) * (y - from) / (to - from);
    for (int x = 0; x < screen_size; ++x) {
      uint8_t *bytes = &picture[2 * (y * screen_size + x)];
      const int dx = 2 * x - (screen_size - 1), dy = 2 * y - (screen_size - 1);
      Colour pixel = ground;
      if (dx * dx + dy * dy <= (screen_size - 4) * (screen_size - 4)) {
        const int was = bytes[0] | bytes[1] << 8;
        const auto dimmed = [&](int level) { return (level * kept + grain(x, y)) / 256; };
        pixel = static_cast<Colour>(dimmed(was >> 11) << 11 | dimmed((was >> 5) & 0x3F) << 5 | dimmed(was & 0x1F));
      }
      bytes[0] = static_cast<uint8_t>(pixel);
      bytes[1] = static_cast<uint8_t>(pixel >> 8);
    }
  }
}

}  // namespace engine
