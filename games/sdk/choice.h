// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A choice on the knob's screen, the same in every game (docs/style/knob.md, "Choices"; owner,
// 2026-12-24, after people at a table couldn't tap an answer and read a green answer beside a
// red one as right and wrong). Every option is a chip, because a chip is what can be tapped:
// the highlighted one is filled and the others are in outline. Up to four are all on the
// screen (all()), and more are a list with the highlighted one in the middle and one above
// and below (draw()). A twist moves the highlight and a tap on an option takes that option.
// A tap on no option takes nothing, and the game answers it with the "no". Shown, the right
// one is on a green band with a tick, and a wrong one that was given is under it in red.
// It is compiled into each game that includes this, so the engine knows nothing of it.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "knob.h"

namespace knob {

struct Choice {
  int row;             // The middle of the one chosen, down the glass.
  bool round = false;  // The last is followed by the first, as answers are. A list stops at its ends.
  int room = 284;      // The widest a chip is.
  int pitch = 44;      // From one option's middle to the next.
  Colour ground = rgb(10, 22, 58);  // What lies behind the choice, which fills a chip in outline.

  static constexpr Colour quiet = rgb(150, 150, 162), right = rgb(96, 208, 128), wrong = rgb(255, 96, 96);
  // What the hand feels for a tap or a twist that does nothing here. The owner is still to
  // choose it by feel on a knob (docs/style/knob.md, "What the hand feels").
  static constexpr Click no = Click::buzz;

  // Which is shown `offset` places from the one chosen, or -1 where there is none.
  int beside(int count, int chosen, int offset) const {
    int at = chosen + offset;
    if (round && count > 2) at = (at % count + count) % count;
    return at >= 0 && at < count ? at : -1;
  }

  // Words in a chip with its middle on `middle_row`: filled, or in outline where `line` is
  // given, which is then the colour of its edge. It is as wide as its words need, or `wide`.
  void chip(std::string_view said, int middle_row, Colour colour, Colour ink = black, int centre = screen_size / 2, int half = 20, bool line = false, int wide = 0) const {
    const Font font = largest({Font::reading, Font::note, Font::small, Font::body}, said, room - 40);
    const std::string words = fit(font, std::string(said), room - 40);
    if (!wide) wide = std::max(text_width(font, words) + 40, 100);
    const int left = centre - wide / 2;
    pill(left, middle_row, wide, half, colour);
    if (line) pill(left + 2, middle_row, wide - 4, half - 2, ground);
    text(font, words, centre, middle_row + font_ascent(font) * 3 / 8, ink);
  }
  // An option that is not the highlighted one.
  void other(std::string_view said, int middle_row, int wide = 0) const { chip(said, middle_row, quiet, white, screen_size / 2, std::min(20, pitch / 2 - 3), true, wide); }
  // Words with no chip, small, on a row beside the chip's.
  void beside_words(std::string_view said, int offset, Colour colour) const {
    text(Font::reading, fit(Font::reading, std::string(said), room - 30), screen_size / 2, row + offset * pitch + font_ascent(Font::reading) * 3 / 8, colour);
  }

  // One colour part of the way to another, for something that fades into what is behind it.
  static constexpr Colour faded(Colour from, Colour to, int percent) {
    const int red = ((from >> 11) * (100 - percent) + (to >> 11) * percent) / 100, green = (((from >> 5) & 63) * (100 - percent) + ((to >> 5) & 63) * percent) / 100,
              blue = ((from & 31) * (100 - percent) + (to & 31) * percent) / 100;
    return static_cast<Colour>(red << 11 | green << 5 | blue);
  }
  // A dot for each of `count` options down the right-hand edge of the screen, the one at
  // `chosen` larger and in the highlight's colour, which say how long the list is.
  void marks(int count, int chosen, Colour colour) const {
    // A long list's dots are closer, so that they stay on the right-hand side.
    const double step = std::min(0.15, 2.0 / std::max(count - 1, 1)), reach = screen_size / 2 - 14;
    for (int each = 0; each < count; ++each) {
      const double angle = (each - (count - 1) / 2.0) * step;
      disc(screen_size / 2 + static_cast<int>(std::lround(reach * std::cos(angle))), screen_size / 2 + static_cast<int>(std::lround(reach * std::sin(angle))), each == chosen ? 5 : 3,
           each == chosen ? colour : faded(quiet, ground, 40));
    }
  }

  // How wide the chip for these words is.
  int wide_of(std::string_view said) const {
    const Font font = largest({Font::reading, Font::note, Font::small, Font::body}, said, room - 40);
    return std::max(text_width(font, fit(font, std::string(said), room - 40)) + 40, 100);
  }
  // The near edge of the chip that comes next round the wheel, and no more of it: its
  // border, and the start of the curve at each end, fading as it goes. `way` is 1 for the
  // chip below, whose top edge shows and curves down, and -1 for the chip above.
  void edge(std::string_view said, int way) const {
    const int half = std::min(20, pitch / 2 - 3), wide = wide_of(said), left = screen_size / 2 - wide / 2, from = row + way * (2 * pitch - half);
    const auto inset = [&](int depth) { return half - static_cast<int>(std::lround(std::sqrt(static_cast<double>(half * half - (half - depth) * (half - depth))))); };
    for (int depth = 0; depth < 13; ++depth) {
      const Colour colour = faded(quiet, ground, depth * 7);
      const int in = inset(depth), y = from + way * depth;
      // Two lines of border along the edge, and then only the curve at each end.
      if (depth < 2) rect(left + in, y, wide - 2 * in, 1, colour);
      else rect(left + in, y, inset(depth - 1) - in + 2, 1, colour), rect(left + wide - inset(depth - 1) - 2, y, inset(depth - 1) - in + 2, 1, colour);
    }
  }

  // A list as it is chosen from, drawn as a wheel (owner, 2026-12-24, who couldn't tell that
  // there were more than the three that showed): the highlighted one on the row, the one
  // before it above and the one after it below, and beyond each of those the near edge of
  // the next chip, as the rim of a wheel shows what is coming round. Dots at the right say
  // how many there are.
  void draw(const std::vector<std::string> &options, int chosen, Colour colour, Colour ink = black) const {
    const int count = static_cast<int>(options.size());
    if (chosen < 0 || chosen >= count) return;
    for (const int offset : {-2, 2})
      if (const int at = beside(count, chosen, offset); count > 3 && at >= 0) edge(options[at], offset / 2);
    for (const int offset : {-1, 1})
      if (const int at = beside(count, chosen, offset); at >= 0) other(options[at], row + offset * pitch);
    chip(options[chosen], row, colour, ink);
    marks(count, chosen, colour);
  }

  // Which of the list a tap at this height is on, or -1 for a tap on none of them. An option
  // has the whole of its row, with no gap between rows.
  int tapped(int count, int chosen, int y) const {
    const int from = y - (row - pitch * 3 / 2);
    return from < 0 || from >= 3 * pitch ? -1 : beside(count, chosen, from / pitch - 1);
  }

  // Up to four options, all on the screen, the first on the row and the rest below it,
  // every chip as wide as the room there is.
  void all(const std::vector<std::string> &options, int chosen, Colour colour, Colour ink = black) const {
    for (int at = 0; at < static_cast<int>(options.size()); ++at)
      if (at == chosen) chip(options[at], row + at * pitch, colour, ink, screen_size / 2, std::min(20, pitch / 2 - 1), false, room);
      else other(options[at], row + at * pitch, room - 8);
  }
  // Which of them a tap at this height is on, or -1 for a tap on none.
  int all_tapped(int count, int y) const {
    const int from = y - (row - pitch / 2);
    return from < 0 || from >= count * pitch ? -1 : from / pitch;
  }

  // The answer shown: the right one on a green band that runs off both edges of the screen,
  // with a tick, and under it a wrong one that was given, if one was. A band states
  // something, and is never a chip, which is what can be tapped.
  void shown(std::string_view answer, std::string_view given = {}) const {
    const std::string words = "\xE2\x9C\x94 " + std::string(answer);
    const Font font = largest({Font::note, Font::small, Font::body, Font::large}, words, 290);
    // Each line of it stops at the edge of the round screen, as nothing is drawn beyond it.
    for (int y = row - 26; y <= row + 26; ++y) {
      const int up = y - screen_size / 2, glass = screen_size / 2 - 3, half = static_cast<int>(std::sqrt(static_cast<double>(glass * glass - up * up)));
      rect(screen_size / 2 - half, y, 2 * half, 1, right);
    }
    text(font, fit(font, words, 290), screen_size / 2, row + font_ascent(font) * 3 / 8, black);
    if (!given.empty()) beside_words("\xE2\x9D\x8C " + std::string(given), 1, wrong);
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
