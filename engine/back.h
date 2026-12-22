// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Going back (owner, 2026-12-22): a choice that is not a reveal can be undone with a swipe
// to the right, and the knob says so with a "<" that pulses at the left edge of the glass.
//
// It is the engine's, so that it is the same in every game. A game that can undo what was
// just chosen exports undoable(), which answers whether it can at this moment, and undo(),
// which does it. The engine asks as it draws the game's screen, and gives the game's swipe
// to the right to undo() while the answer is yes. A game with neither is never asked, and
// an engine before this one calls neither, so a pack and a firmware of different ages
// still play together.
#pragma once
#include "canvas.h"
#include "scores.h"
#include "stopping.h"

namespace engine {

inline constexpr uint32_t back_pulse_ms = 400;  // The "<" is bright and then dim for this long each.

inline void draw_back(Canvas &canvas, bool bright) {
  const Colour colour = bright ? leaderboard::gold : rgb(150, 116, 40);
  canvas.disc({24, screen_size / 2}, 30, rgb(10, 22, 58));
  canvas.text(banner_font, "<", 26, screen_size / 2 + 16, colour);
}

}  // namespace engine
