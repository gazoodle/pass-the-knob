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

// `count` is the number to show, or 0 for "Go". `left` is how much of the ring is still lit,
// in thousandths. `pulse` is the start of a second, when the number is at its largest: the
// fonts are drawn at fixed sizes, so the pulse is a step between two of them.
inline void draw_ready(Canvas &canvas, int count, int left, bool pulse) {
  constexpr int middle = screen_size / 2, dots = 60;
  const Colour green = rgb(120, 224, 146);
  canvas.fill(rgb(10, 22, 58));  // The navigator's blue and gold.

  if (count == 0) return canvas.text(poster_font, "Go", middle, 214, green);

  // The ring goes out clockwise from the top, as a game's own clock does (ring() in knob.h).
  draw_ring(canvas, dots - (left * dots + 999) / 1000, dots);
  canvas.text(body_font, "Get Ready", middle, 96, white);
  canvas.text(pulse ? poster_font : giant_font, std::to_string(count), middle, pulse ? 232 : 220, pulse ? green : leaderboard::gold);
}

}  // namespace engine
