// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Words fitted to the dial: broken into lines, and in the largest font that a space takes.
// These are compiled into each game that includes this, so the engine knows nothing of them.
// Trivia and Pub Quiz have their own wrapped(), from before this was here (BACKLOG.md).
#pragma once
#include <algorithm>
#include <initializer_list>
#include <string>
#include <string_view>
#include "knob.h"

namespace knob {

// Words broken into lines no wider than `room`, with '\n' between them as text() takes them.
// A word wider than the room has a line to itself.
inline std::string wrapped(Font font, std::string_view words, int room) {
  std::string lines, line;
  for (size_t at = 0; at < words.size();) {
    const size_t end = std::min(words.find(' ', at), words.size());
    const std::string word(words.substr(at, end - at));
    at = end + 1;
    if (word.empty()) continue;

    if (!line.empty() && text_width(font, line + " " + word) > room) lines += line + "\n", line.clear();
    line += (line.empty() ? "" : " ") + word;
  }
  return lines + line;
}

// Words wrapped to `room`, and how tall they then are.
struct Block {
  Font font;
  std::string words;
  int tall;
};

// The words in the largest of these fonts, given smallest first, in which they are no taller
// than `height`. In the smallest if they fit in none.
inline Block block(std::initializer_list<Font> fonts, std::string_view words, int room, int height) {
  Block best{};
  for (const Font font : fonts) {
    Block now{font, wrapped(font, words, room), 0};
    now.tall = font_line(font) * (1 + static_cast<int>(std::count(now.words.begin(), now.words.end(), '\n')));
    if (font == *fonts.begin() || now.tall <= height) best = std::move(now);
  }
  return best;
}

// A block drawn with its middle on the row `centre_row`.
inline void text_centred(const Block &block, int centre, int centre_row, Colour colour) {
  text(block.font, block.words, centre, centre_row - block.tall / 2 + font_ascent(block.font), colour);
}

}  // namespace knob
