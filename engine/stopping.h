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

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "canvas.h"
#include "font.h"
#include "scores.h"
#include "wheel.h"

namespace engine {

// A question with two answers, the engine's own. Its answers are chips, both on the screen
// (wheel.h): a twist moves the highlight and a tap on one takes it. `other` is whether the
// second is highlighted, and the first is always the one that changes nothing.
constexpr Wheel choice_wheel{186, 60, 300, false, rgb(10, 22, 58)};
inline void draw_choice(Canvas &canvas, const std::string &title, const char *keep, const char *change, bool other) {
  constexpr int middle = screen_size / 2, room = 300;
  canvas.fill(choice_wheel.ground);  // The navigator's blue and gold.

  // The title as large as it goes on one line, and cut short if it fits in none.
  const Font *font = &small_font;
  for (const Font *larger : {&body_font, &large_font})
    if (Canvas::width(*larger, title) <= room) font = larger;
  canvas.text(*font, leaderboard::fitted(*font, title, room), middle, 110, white);

  choice_wheel.all(canvas, {keep, change}, other, leaderboard::gold);
}

// A hold is seen and felt as it is made (docs/style/knob.md, "Hold"): a moment after a
// finger goes down a ring of dots starts to fill round the rim, and what the hold does
// happens when it is full. Why: a hold that showed nothing until it was done looked as if
// it did nothing, and a finger that only rested on the screen had no warning.
inline constexpr uint64_t hold_dwell_ms = 180;  // A tap is over before this, so it shows no ring.
inline constexpr uint64_t hold_frame_ms = 50;   // How often the ring is drawn as it fills.
// The ring `filled`, in thousandths, laid over whatever the screen shows.
inline void draw_hold_ring(Canvas &canvas, int filled) {
  constexpr int middle = screen_size / 2, dots = 60, radius = 172;
  for (int dot = 0; dot < dots && dot * 1000 < filled * dots; ++dot) {
    const double angle = (dot + 0.5) * 2 * 3.14159265358979 / dots;
    canvas.disc({middle + static_cast<int>(std::lround(radius * std::sin(angle))), middle - static_cast<int>(std::lround(radius * std::cos(angle)))}, 4, leaderboard::gold);
  }
}

// The menu a hold opens (engine/menu.cpp): the wheel every list is (wheel.h), under the name
// of what it is the menu of. A line that asks once more says "Sure?", in red.
constexpr Wheel menu_wheel{190, 52, 284, false, rgb(10, 22, 58)};
inline void draw_menu(Canvas &canvas, const std::string &title, std::vector<std::string> lines, int at, bool sure) {
  canvas.fill(menu_wheel.ground);
  canvas.text(note_font, leaderboard::fitted(note_font, title, 200), screen_size / 2, 60, rgb(150, 162, 206));
  if (sure) lines[at] = "Sure?";
  menu_wheel.draw(canvas, lines, at, sure ? rgb(255, 96, 96) : leaderboard::gold);
}
// Help, from the menu: how the knob is worked, in the four words for what a hand does.
inline void draw_menu_help(Canvas &canvas, bool playing) {
  constexpr int middle = screen_size / 2;
  canvas.fill(rgb(10, 22, 58));
  canvas.text(body_font, "Help", middle, 70, leaderboard::gold);
  canvas.text(small_font, "Twist to move\nTap to choose\nSwipe right to go back\nPress and hold for the menu", middle, 116, white);
  canvas.text(note_font, playing ? "How this game is played\nis on its page on a phone" : "More is on the knob's page\non a phone, under Help", middle, 236, rgb(150, 162, 206));
  Chip{middle, 304, 22, 284, 0, leaderboard::gold}.draw(canvas, "Back");
}

// A knob switched on with a table still at it, kept from before it went off (table.h), asks
// whether those people are still here (owner, 2026-12-20). Why: switched on the day after an
// evening, the knob had yesterday's table, so its settings code, reset and About page were
// out of its round, and nothing on it could send the table away.
inline void draw_returned(Canvas &canvas, int seats, bool clear) {
  draw_choice(canvas, seats == 1 ? "1 person was here" : std::to_string(seats) + " people were here", "Same table", "Clear the table", clear);
}

}  // namespace engine
