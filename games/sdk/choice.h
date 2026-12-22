// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A choice on the dial, the same in every game (owner, 2026-12-22, after someone playing
// Trivia didn't see that a twist would show another answer): the one chosen is large, in a
// chip, with the one before it smaller above and the one after it smaller below. A twist
// moves the choice and a tap takes it, and a tap on the one above or below takes that one.
// Shown, the right one is a green chip with a tick, under a wrong one in red with a cross.
// It is compiled into each game that includes this, so the engine knows nothing of it.
#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include "knob.h"

namespace knob {

struct Choice {
  int row;             // The middle of the one chosen, down the glass.
  bool round = false;  // The last is followed by the first, as answers are. A list stops at its ends.
  int room = 284;      // The widest a chip is.
  int pitch = 44;      // From the one chosen to the one above and the one below.

  static constexpr Colour quiet = rgb(150, 150, 162), right = rgb(96, 208, 128), wrong = rgb(255, 96, 96);

  // Which is shown `offset` places from the one chosen, or -1 where there is none.
  int beside(int count, int chosen, int offset) const {
    int at = chosen + offset;
    if (round && count > 2) at = (at % count + count) % count;
    return at >= 0 && at < count ? at : -1;
  }

  // Words in a chip with its middle on `middle_row`.
  void chip(std::string_view said, int middle_row, Colour colour, Colour ink = black, int centre = screen_size / 2) const {
    const Font font = largest({Font::reading, Font::note, Font::small, Font::body}, said, room - 40);
    const std::string words = fit(font, std::string(said), room - 40);
    const int half = 20, wide = std::max(text_width(font, words) + 40, 100), left = centre - wide / 2;
    rect(left + half, middle_row - half, wide - 2 * half, 2 * half + 1, colour);
    disc(left + half, middle_row, half, colour);
    disc(left + wide - half - 1, middle_row, half, colour);
    text(font, words, centre, middle_row + font_ascent(font) * 3 / 8, ink);
  }
  // Words with no chip, small, on a row beside the chip's.
  void beside_words(std::string_view said, int offset, Colour colour) const {
    text(Font::reading, fit(Font::reading, std::string(said), room - 30), screen_size / 2, row + offset * pitch + font_ascent(Font::reading) * 3 / 8, colour);
  }

  // The choice as it is made.
  void draw(const std::vector<std::string> &options, int chosen, Colour colour, Colour ink = black) const {
    const int count = static_cast<int>(options.size());
    if (chosen < 0 || chosen >= count) return;
    for (const int offset : {-1, 1})
      if (const int at = beside(count, chosen, offset); at >= 0) beside_words(options[at], offset, quiet);
    chip(options[chosen], row, colour, ink);
  }

  // Which of them a tap at this height is on: the one chosen for a tap anywhere but on the
  // one above or the one below.
  int tapped(int count, int chosen, int y) const {
    const int offset = y < row - pitch / 2 && y >= row - pitch * 3 / 2 ? -1 : y > row + pitch / 2 && y <= row + pitch * 3 / 2 ? 1 : 0;
    const int at = beside(count, chosen, offset);
    return at >= 0 ? at : chosen;
  }

  // The answer shown: the right one, and above it a wrong one that was given, if one was.
  void shown(std::string_view answer, std::string_view given = {}) const {
    if (!given.empty()) beside_words("\xE2\x9D\x8C " + std::string(given), -1, wrong);
    chip("\xE2\x9C\x94 " + std::string(answer), row, right);
  }

  // Two to choose between, side by side on the row, as Wrong and Right are: the one chosen
  // is lit and a tap on either takes it. Neither is lit until one is chosen.
  void pair(std::string_view left, std::string_view right_one, int chosen, Colour left_colour = wrong, Colour right_colour = right) const {
    chip(left, row, chosen == 0 ? left_colour : rgb(52, 48, 84), chosen == 0 ? black : white, screen_size / 2 - 72);
    chip(right_one, row, chosen == 1 ? right_colour : rgb(52, 48, 84), chosen == 1 ? black : white, screen_size / 2 + 72);
  }
  // Which of a pair a touch is on, 0 or 1, or -1 for a touch off their row.
  int pair_tapped(int x, int y) const { return y < row - 34 || y > row + 34 ? -1 : x >= screen_size / 2; }
};

}  // namespace knob
