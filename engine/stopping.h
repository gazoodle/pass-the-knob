// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The screen the engine shows when a game is to be stopped part way (owner, 2026-12-14).
//
// A long hold on any game's screen brings it up, a twist chooses between carrying on and
// stopping, and a tap does it. It is the engine's, so no game can be without a way out: the
// owner has had to turn the knob off and on to leave one. Anything but a tap on "Abandon
// it" carries on.
#pragma once

#include <string>

#include "canvas.h"
#include "font.h"
#include "scores.h"

namespace engine {

// A question with two answers, the engine's own: a twist chooses and a tap does it. `other`
// is whether the second is chosen, and the first is always the one that changes nothing.
inline void draw_choice(Canvas &canvas, const std::string &title, const char *keep, const char *change, bool other) {
  constexpr int middle = screen_size / 2, room = 300;
  const Colour dim = rgb(120, 132, 176);
  canvas.fill(rgb(10, 22, 58));  // The navigator's blue and gold.

  // The game's name as large as it goes on one line, and cut short if it fits in none.
  const Font *font = &small_font;
  for (const Font *larger : {&body_font, &large_font})
    if (Canvas::width(*larger, title) <= room) font = larger;
  canvas.text(*font, leaderboard::fitted(*font, title, room), middle, 96, white);

  canvas.text(large_font, keep, middle, 166, other ? dim : leaderboard::gold);
  canvas.text(large_font, change, middle, 216, other ? leaderboard::gold : dim);
  canvas.text(small_font, "Twist to choose\nTap to do it", middle, 276, white);
}

// The question is "Abandon game?" (owner, 2026-12-22), as the marshal's button is "Abandon game".
inline void draw_stopping(Canvas &canvas, bool stop) {
  draw_choice(canvas, "Abandon game?", "Carry on", "Abandon it", stop);
}

// A knob switched on with a table still at it, kept from before it went off (table.h), asks
// whether those people are still here (owner, 2026-12-20). Why: switched on the day after an
// evening, the knob had yesterday's table, so its settings code, reset and About page were
// out of its round, and nothing on it could send the table away.
inline void draw_returned(Canvas &canvas, int seats, bool clear) {
  draw_choice(canvas, seats == 1 ? "1 person was here" : std::to_string(seats) + " people were here", "Same table", "Clear the table", clear);
}

}  // namespace engine
