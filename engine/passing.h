// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The screen the engine shows while a game has asked for the knob to be passed to someone
// (Console::pass()): who it is for, or that it is passed on, and what they do when they have it. It is the engine's
// and not each game's, so the knob changes hands the same way in every game.
//
// The knob is locked while it is in the air (owner, 2026-12-16): a tap or a twist does
// nothing, because both happen as it is handed over. Whoever it is for holds the glass. A
// finger held still for Gestures::hold_ms starts a ring of dots filling, which takes take_ms
// more, and the knob is theirs when it is full. Lifting the finger before then empties it.
// `words` is the game's line for the top of the screen, such as what the last turn scored.
#pragma once
#include <cmath>
#include <string>
#include "canvas.h"
#include "font.h"
#include "scores.h"

namespace engine {

inline constexpr uint64_t take_ms = 700;        // How long the ring takes to fill. To be tuned on the knob.
inline constexpr uint64_t take_frame_ms = 50;   // How often it is drawn as it fills.

// `filled` is how much of the ring is, in thousandths.
inline void draw_passing(Canvas &canvas, const std::string &name, const std::string &words, int filled) {
  constexpr int middle = screen_size / 2, room = 310, dots = 60, radius = 171;
  canvas.fill(rgb(10, 22, 58));  // The navigator's blue and gold.
  if (!words.empty()) canvas.text(small_font, leaderboard::fitted(small_font, words, 230), middle, 62, leaderboard::gold);
  // With no name it is passed on, to whoever is next (Console::on).
  const std::string to = name.empty() ? "on" : name;
  canvas.text(body_font, name.empty() ? "Pass the knob" : "Pass the knob to", middle, 112, white);
  for (int dot = 0; filled > 0 && dot < dots; ++dot) {
    const double angle = (dot + 0.5) * 2 * 3.14159265358979 / dots;
    const bool on = dot * 1000 < filled * dots;
    canvas.disc({middle + static_cast<int>(std::lround(radius * std::sin(angle))), middle - static_cast<int>(std::lround(radius * std::cos(angle)))}, on ? 4 : 2, on ? leaderboard::gold : rgb(60, 76, 130));
  }

  // The name as large as it goes on one line, and cut short if it fits in none.
  const Font *font = &small_font;
  for (const Font *larger : {&body_font, &large_font, &title_font, &banner_font})
    if (Canvas::width(*larger, to) <= room) font = larger;
  canvas.text(*font, leaderboard::fitted(*font, to, room), middle, 196, leaderboard::gold);

  canvas.text(small_font, filled > 0 ? "Keep holding" : "Hold the glass to take it", middle, 268, white);
}

}  // namespace engine
