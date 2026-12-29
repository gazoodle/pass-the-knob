// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A choice on the knob's screen, the same in every game (docs/style/knob.md, "Choices"; owner,
// 2026-12-24, after people at a table couldn't tap an answer and read a green answer beside a
// red one as right and wrong). Every option is a chip, because a chip is what can be tapped:
// the highlighted one is filled and the others are in outline. Up to four are all on the
// screen (draw_answers()), and more are a list with the highlighted one in the middle and one above
// and below (draw()). A twist moves the highlight and a tap on an option takes that option.
// A tap on no option takes nothing, and the game answers it with the "no". Shown, the right
// one is on a green band with a tick, and a wrong one that was given is under it in red.
// A chip and the list are drawn by the engine (engine/wheel.h), which draws its own menu with
// the same code, so neither is written twice.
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

  // Words in a chip with its middle on `middle_row`: filled, or in outline where `line` is
  // given, which is then the colour of its edge. It is as wide as its words need, or `wide`.
  void chip(std::string_view said, int middle_row, Colour colour, Colour ink = black, int centre = screen_size / 2, int half = 20, bool line = false, int wide = 0) const {
    const int32_t numbers[] = {centre, middle_row, half, room, wide, colour, ink, line, ground};
    knob_chip(said.data(), static_cast<uint32_t>(said.size()), numbers, sizeof numbers);
  }
  // An option that is not the highlighted one.
  void other(std::string_view said, int middle_row, int wide = 0) const { chip(said, middle_row, quiet, white, screen_size / 2, std::min(20, pitch / 2 - 3), true, wide); }
  // Words with no chip, small, on a row beside the chip's.
  void beside_words(std::string_view said, int offset, Colour colour) const {
    text(Font::reading, fit(Font::reading, std::string(said), room - 30), screen_size / 2, row + offset * pitch + font_ascent(Font::reading) * 3 / 8, colour);
  }

  // A list as a wheel: the highlighted option in the middle, its neighbours in outline, the
  // cut-off edge of the ones beyond, and a dot for each down the right-hand edge.
  void draw(const std::vector<std::string> &options, int chosen, Colour colour, Colour ink = black) const {
    std::string lines;
    for (const std::string &option : options) lines += option + "\n";
    const int32_t numbers[] = {chosen, row, pitch, room, round, ground, colour, ink};
    knob_wheel(lines.data(), static_cast<uint32_t>(lines.size()), numbers, sizeof numbers);
  }
  // Which of the list a tap at this height is on, or -1 for a tap on none of them.
  int tapped(int count, int chosen, int y) const { return knob_wheel_at(y, count, chosen, row, pitch, round); }

  // Up to four answers, all on the screen, the first on the row and the rest below it, of
  // which whoever holds the knob gives one. What a twist and a tap do to them is the
  // engine's (engine/answers.h), and so are the clicks: a game says how many answers there
  // are as they go up, passes on every twist and tap, and is told what each did. An answer
  // given may be changed, so a game takes the last, and before it ends a question early it
  // waits until answer_unsettled() is nothing.
  enum class Did { nothing, moved, gave };
  void begin_answers(int count) const { knob_answers_begin(count); }
  Did answers_turned(int detents) const { return static_cast<Did>(knob_answers_turned(detents)); }
  Did answers_tapped(int y) const { return static_cast<Did>(knob_answers_tapped(y, row, pitch)); }
  // The answer given, or -1, and how long until it is settled, in milliseconds, which is
  // nothing with none given. The engine draws that time running down under the answers.
  static int answer_given() { return knob_answers_given(); }
  static int answer_unsettled() { return knob_answers_unsettled(); }
  void draw_answers(const std::vector<std::string> &options, Colour colour, Colour ink = black) const {
    std::string lines;
    for (const std::string &option : options) lines += option + "\n";
    const int32_t numbers[] = {row, pitch, room, ground, colour, ink};
    knob_answers_draw(lines.data(), static_cast<uint32_t>(lines.size()), numbers, sizeof numbers);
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
