// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The screen the engine shows while a game has asked for the knob to be passed to someone
// (Console::pass()): who it is for, and what they do when they have it. It is the engine's
// and not each game's, so the knob changes hands the same way in every game.
#pragma once
#include <string>
#include "canvas.h"
#include "font.h"
#include "scores.h"

namespace engine {

inline void draw_passing(Canvas &canvas, const std::string &name) {
  constexpr int middle = screen_size / 2, room = 310;
  canvas.fill(rgb(10, 22, 58));  // The navigator's blue and gold.
  canvas.text(body_font, "Pass the knob to", middle, 106, white);

  // The name as large as it goes on one line, and cut short if it fits in none.
  const Font *font = &small_font;
  for (const Font *larger : {&body_font, &large_font, &title_font, &banner_font})
    if (Canvas::width(*larger, name) <= room) font = larger;
  canvas.text(*font, leaderboard::fitted(*font, name, room), middle, 196, leaderboard::gold);

  canvas.text(small_font, "Tap when you have it", middle, 268, white);
}

}  // namespace engine
