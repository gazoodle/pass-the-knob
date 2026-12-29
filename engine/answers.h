// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A few answers all on the screen, of which whoever holds the knob gives one (docs/style/knob.md,
// "Choices"). This is the one place that says what a twist and a tap do to them, so that it is
// the same in every game. A game reaches it through `answers_begin` and the calls beside it
// (wasm_game.cpp, games/sdk/choice.h), and is told only what was given.
//
// A twist moves the highlight. A tap on an answer gives that answer. Twisted to and not yet
// given, the highlighted answer is given by a tap wherever it lands, because whoever twists
// taps the middle of the glass. An answer given may be changed, by a tap on another or by a
// twist, and for a few seconds after it was last given it is not yet settled: a game that
// would end its question early waits for that.
//
// Why (owner, 2026-12-27): four answers under a question are rows under 5 mm high, people
// tapped the one next to the one they meant, and the first tap was final. A tap log on a knob
// showed no offset to correct, only taps scattered across the whole of a row.
#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "canvas.h"
#include "font.h"
#include "wheel.h"

namespace engine {

struct Answers {
  // How long an answer must stand before it is settled. To be tuned on the knob.
  static constexpr uint64_t grace_ms = 3000;

  enum class Did { nothing, moved, gave };  // What a twist or a tap did. A game's SDK has the same numbers.

  int count = 0;
  int at = 0;      // The highlighted one, until one is given.
  int given = -1;  // The one given, or -1.
  bool twisted = false;
  uint64_t given_at = 0;

  static Answers of(int count) {
    Answers fresh;
    fresh.count = count;
    return fresh;
  }

  // The list stops at its ends. Once an answer is given a twist moves the answer itself.
  Did turned(int detents, uint64_t now) {
    const int next = std::clamp(at + (detents > 0 ? 1 : -1), 0, std::max(count - 1, 0));
    if (next == at) return Did::nothing;
    at = next;
    if (given < 0) return twisted = true, Did::moved;
    return give(next, now);
  }

  // A tap at this height, where the answers are drawn as `where` has them.
  Did tapped(const Wheel &where, int y, uint64_t now) {
    const int on = given < 0 && twisted ? at : where.all_at(y, count);
    return on < 0 || on == given ? Did::nothing : give(on, now);
  }

  // How long until it is settled, in milliseconds, and nothing with no answer given.
  int unsettled(uint64_t now) const { return given < 0 || now >= given_at + grace_ms ? 0 : static_cast<int>(given_at + grace_ms - now); }

  // The answers, with the one given or highlighted filled in `colour`. Once one is given,
  // how it is changed is said under them, over a bar that shortens until it is settled.
  void draw(Canvas &canvas, const Wheel &where, const std::vector<std::string> &options, Colour colour, Colour ink, uint64_t now) const {
    where.all(canvas, options, given < 0 ? at : given, colour, ink, true);
    if (given < 0) return;
    const int under = where.row + count * where.pitch - where.pitch / 2, bar = 80 * unsettled(now) / static_cast<int>(grace_ms);
    canvas.text(fine_font, "Tap another to change it", screen_size / 2, under + 19, quiet);
    canvas.rect(screen_size / 2 - bar / 2, under + 27, bar, 3, colour);
  }

 private:
  Did give(int which, uint64_t now) {
    at = given = which;
    given_at = now;
    return Did::gave;
  }
};

}  // namespace engine
