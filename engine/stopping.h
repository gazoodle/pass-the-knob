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

// The menu a hold opens (engine/menu.cpp), drawn as a wheel of chips (owner, 2026-12-24,
// who couldn't tell from one line above and one below that there were more): the
// highlighted line is a filled chip in the middle, the lines next to it are chips in
// outline, and of the ones beyond those only the near edge shows, cut off, as the rim of a
// wheel shows what is coming round. So an edge always means there is more. Dots down the
// right-hand edge of the screen say how many lines there are and which is highlighted. A
// line that asks once more says "Sure?". A game's list is drawn the same way
// (games/sdk/choice.h), which can't share this code: it is compiled into the game.
constexpr int menu_row_at = 190, menu_miss = 99;
// How far from the highlighted line the next is, and the one after it would be.
constexpr int menu_near = 52, menu_far = 2 * menu_near;
// Which line a touch at this height is on, from the highlighted one: -2 to 2, or menu_miss
// for a touch on none of the five. A line has the whole of its row.
inline int menu_row(int y) {
  const int from = y - menu_row_at, far = from < 0 ? -from : from;
  const int row = far <= menu_near / 2 ? 0 : far <= (menu_near + menu_far) / 2 ? 1 : far <= menu_far ? 2 : menu_miss;
  return row == menu_miss ? menu_miss : from < 0 ? -row : row;
}
// A chip: filled with `colour`, or in outline where `ink` is not black, which is then the
// colour of its words.
inline void menu_chip(Canvas &canvas, const Font &font, const std::string &words, int row, int half, Colour colour, Colour ink) {
  constexpr int middle = screen_size / 2;
  constexpr Colour ground = rgb(10, 22, 58);
  const int wide = std::max(Canvas::width(font, words) + 2 * half + 4, 6 * half), left = middle - wide / 2;
  for (const int in : {0, 2}) {
    if (in && ink == black) break;
    const Colour paint = in ? ground : colour;
    canvas.rect(left + half, row - half + in, wide - 2 * half, 2 * (half - in) + 1, paint);
    canvas.disc({left + half, row}, half - in, paint);
    canvas.disc({left + wide - half - 1, row}, half - in, paint);
  }
  canvas.text(font, words, middle, row + font.ascent * 3 / 8, ink);
}
// The near edge of the chip that comes next round the wheel, and no more of it: its border
// and the start of the curve at each end, fading as it goes. `way` is 1 for the line below,
// whose top edge shows and curves down, and -1 for the line above.
inline void menu_edge(Canvas &canvas, const std::string &words, int way) {
  constexpr int middle = screen_size / 2, half = 17;
  const int wide = std::max(Canvas::width(small_font, words) + 2 * half + 4, 6 * half), left = middle - wide / 2, from = menu_row_at + way * (menu_far - half);
  const auto inset = [](int depth) { return half - static_cast<int>(std::lround(std::sqrt(static_cast<double>(half * half - (half - depth) * (half - depth))))); };
  for (int depth = 0; depth < 13; ++depth) {
    // From the grey of a chip's border to the blue behind it.
    const int left_of = 100 - depth * 7;
    const Colour colour = rgb((150 * left_of + 10 * (100 - left_of)) / 100, (150 * left_of + 22 * (100 - left_of)) / 100, (162 * left_of + 58 * (100 - left_of)) / 100);
    const int in = inset(depth), y = from + way * depth;
    // Two lines of border along the edge, and then only the curve at each end.
    if (depth < 2) canvas.rect(left + in, y, wide - 2 * in, 1, colour);
    else canvas.rect(left + in, y, inset(depth - 1) - in + 2, 1, colour), canvas.rect(left + wide - inset(depth - 1) - 2, y, inset(depth - 1) - in + 2, 1, colour);
  }
}
// A dot for each of `count` things down the right-hand edge of the screen, the one at `at`
// larger and in gold.
inline void draw_marks(Canvas &canvas, int count, int at) {
  // A long list's dots are closer, so that they stay on the right-hand side.
  const double step = std::min(0.15, 2.0 / std::max(count - 1, 1)), reach = screen_size / 2 - 14;
  for (int each = 0; each < count; ++each) {
    const double angle = (each - (count - 1) / 2.0) * step;
    const Point where{screen_size / 2 + static_cast<int>(std::lround(reach * std::cos(angle))), screen_size / 2 + static_cast<int>(std::lround(reach * std::sin(angle)))};
    canvas.disc(where, each == at ? 5 : 3, each == at ? leaderboard::gold : rgb(96, 104, 142));
  }
}
inline void draw_menu(Canvas &canvas, const std::string &title, const std::vector<std::string> &lines, int at, bool sure) {
  constexpr int middle = screen_size / 2;
  const int count = static_cast<int>(lines.size());
  canvas.fill(rgb(10, 22, 58));
  canvas.text(note_font, leaderboard::fitted(note_font, title, 200), middle, 60, rgb(150, 162, 206));
  for (const int offset : {-2, 2})
    if (at + offset >= 0 && at + offset < count) menu_edge(canvas, lines[at + offset], offset / 2);
  for (const int offset : {-1, 1})
    if (at + offset >= 0 && at + offset < count) menu_chip(canvas, small_font, lines[at + offset], menu_row_at + offset * menu_near, 17, rgb(150, 150, 162), white);
  menu_chip(canvas, body_font, sure ? "Sure?" : lines[at], menu_row_at, 22, sure ? rgb(255, 96, 96) : leaderboard::gold, black);
  draw_marks(canvas, count, at);
}
// Help, from the menu: how the knob is worked, in the four words for what a hand does.
inline void draw_menu_help(Canvas &canvas, bool playing) {
  constexpr int middle = screen_size / 2;
  canvas.fill(rgb(10, 22, 58));
  canvas.text(body_font, "Help", middle, 70, leaderboard::gold);
  canvas.text(small_font, "Twist to move\nTap to choose\nSwipe right to go back\nPress and hold for the menu", middle, 116, white);
  canvas.text(note_font, playing ? "How this game is played\nis on its page on a phone" : "More is on the knob's page\non a phone, under Help", middle, 236, rgb(150, 162, 206));
  menu_chip(canvas, body_font, "Back", 304, 22, leaderboard::gold, black);
}

// A knob switched on with a table still at it, kept from before it went off (table.h), asks
// whether those people are still here (owner, 2026-12-20). Why: switched on the day after an
// evening, the knob had yesterday's table, so its settings code, reset and About page were
// out of its round, and nothing on it could send the table away.
inline void draw_returned(Canvas &canvas, int seats, bool clear) {
  draw_choice(canvas, seats == 1 ? "1 person was here" : std::to_string(seats) + " people were here", "Same table", "Clear the table", clear);
}

}  // namespace engine
