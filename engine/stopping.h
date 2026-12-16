// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The screen the engine shows when a game is to be stopped part way (owner, 2026-12-14).
//
// A long hold on any game's screen brings it up, a twist chooses between carrying on and
// stopping, and a tap does it. It is the engine's, so no game can be without a way out: the
// owner has had to turn the knob off and on to leave one. Anything but a tap on "Stop the
// game" carries on.
#pragma once

#include <string>

#include "canvas.h"
#include "font.h"
#include "scores.h"

namespace engine {

inline void draw_stopping(Canvas &canvas, const std::string &title, bool stop) {
  constexpr int middle = screen_size / 2, room = 300;
  const Colour dim = rgb(120, 132, 176);
  canvas.fill(rgb(10, 22, 58));  // The navigator's blue and gold.

  // The game's name as large as it goes on one line, and cut short if it fits in none.
  const Font *font = &small_font;
  for (const Font *larger : {&body_font, &large_font})
    if (Canvas::width(*larger, title) <= room) font = larger;
  canvas.text(*font, leaderboard::fitted(*font, title, room), middle, 96, white);

  canvas.text(large_font, "Carry on", middle, 166, stop ? dim : leaderboard::gold);
  canvas.text(large_font, "Stop the game", middle, 216, stop ? leaderboard::gold : dim);
  canvas.text(small_font, "Twist to choose\nTap to do it", middle, 276, white);
}

}  // namespace engine
