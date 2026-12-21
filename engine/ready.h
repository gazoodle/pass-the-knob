// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The wheel the engine shows before a game's time begins (owner, 2026-12-15): "Get Ready", the
// seconds to go as a big number, and a ring round the edge that empties as they go. Then "Go".
//
// It is the engine's, so every game with a time limit gives the same notice (countdown.h says
// how a game asks). The pages have the same from the kit.
#pragma once

#include <cmath>
#include <string>

#include "canvas.h"
#include "font.h"
#include "scores.h"

namespace engine {

// A ring of 60 dots round the edge of the screen, clockwise from the top, with those from
// `from` up to `to` lit.
inline void draw_ring(Canvas &canvas, int from, int to) {
  constexpr int middle = screen_size / 2, dots = 60, radius = 171;
  for (int dot = 0; dot < dots; ++dot) {
    const double angle = (dot + 0.5) * 2 * 3.14159265358979 / dots;
    const bool on = dot >= from && dot < to;
    canvas.disc({middle + static_cast<int>(std::lround(radius * std::sin(angle))), middle - static_cast<int>(std::lround(radius * std::cos(angle)))},
                on ? 4 : 2, on ? leaderboard::gold : rgb(42, 58, 112));
  }
}

// The Get Ready is a fuse round the rim of the glass (owner, 2026-12-20, who found the wheel
// of dots "nowhere near as impressive" as the pages' Get Ready). It burns clockwise from the
// top, with a spark at its head, turns from gold to red over its last two fifths, and leaves
// ash where it has burnt. "Go" lights the whole glass. A film on the card takes the place of
// all of this (film.h).
//
// `count` is the number to show, or 0 for "Go". `left` is how much of the fuse is still to
// burn, in thousandths. `pulse` is the start of a second, when the number is at its largest:
// the fonts are drawn at fixed sizes, so the pulse is a step between two of them.
inline void draw_ready(Canvas &canvas, int count, int left, bool pulse) {
  constexpr int middle = screen_size / 2, steps = 360, radius = 166;
  const Colour green = rgb(120, 224, 146), ground = rgb(10, 22, 58);  // The navigator's blue.

  if (count == 0) {
    canvas.fill(green);
    return canvas.text(poster_font, "Go", middle, 214, ground);
  }
  canvas.fill(ground);

  const auto at = [&](int step, int out) {
    const double angle = step * 2 * 3.14159265358979 / steps;
    return Point{middle + static_cast<int>(std::lround((radius + out) * std::sin(angle))), middle - static_cast<int>(std::lround((radius + out) * std::cos(angle)))};
  };
  // Gold until two fifths are left, and red by the end.
  const int heat = std::clamp((400 - left) * 256 / 400, 0, 256);
  const Colour fuse = rgb(245 + 10 * heat / 256, 196 - 130 * heat / 256, 66 - 30 * heat / 256);
  const int head = steps - (left * steps + 999) / 1000;
  for (int step = 0; step < steps; ++step) {
    if (step >= head) canvas.disc(at(step, 0), 6, fuse);
    else if (step % 6 == 0) canvas.disc(at(step, 0), 2, rgb(42, 58, 112));
  }

  // The spark flickers: its size and a few flecks thrown off it change with every frame.
  const int flicker = left * 7 % 5;
  canvas.disc(at(head, 0), 13 + flicker, rgb(255, 150, 40));
  canvas.disc(at(head, 0), 8 + flicker / 2, rgb(255, 244, 200));
  for (int fleck = 1; fleck <= 3; ++fleck)
    canvas.disc(at(head - 2 - (left * fleck * 13 % 9), (left * fleck * 29 % 31) - 22), 2, rgb(255, 214, 120));

  canvas.text(body_font, "Get Ready", middle, 96, white);
  canvas.text(pulse ? poster_font : giant_font, std::to_string(count), middle, pulse ? 232 : 220, pulse ? green : fuse);
}

}  // namespace engine
