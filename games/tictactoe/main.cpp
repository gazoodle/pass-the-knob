// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Tic-tac-toe as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the rules in
// game.h. Whoever holds the knob plays the knob itself. A tap on a free cell takes it, the knob
// answers a moment later, and a tap when the game is over starts another, in which the other
// side goes first. A hold leaves for the knob's menu, as a hold goes back there. The phones at
// the table have nothing to do, and their page says so.
#include "game.h"
#include "knob.h"

using namespace knob;
using namespace tictactoe;

namespace {

constexpr Colour ground = rgb(10, 22, 58), cell_colour = rgb(24, 40, 92), lit = rgb(52, 78, 150);
constexpr Colour gold = rgb(255, 196, 64), faint = rgb(140, 152, 196);
constexpr int middle = screen_size / 2;
// The board: three cells a side with a gap between, in the middle of the glass and a little
// above it, so that what is going on can be said underneath.
constexpr int cell_size = 62, gap = 6, pitch = cell_size + gap, side = 3 * cell_size + 2 * gap;
constexpr int left = middle - side / 2, top = 58;
constexpr int64_t thinking_ms = 450;  // How long the knob takes over its go, so it is seen to have one.
constexpr const char *places[] = {"the top left", "the top", "the top right", "the left", "the centre", "the right", "the bottom left", "the bottom", "the bottom right"};

Game game;
bool yours = true;      // Whose go it is, until the game is over.
bool you_first = true;  // Who went first in this game. The other does in the next.

void begin() {
  game = {};
  yours = you_first;
  if (!yours) wake_at(now() + thinking_ms);
  log(yours ? "A new game, and you go first" : "A new game, and the knob goes first");
  redraw();
}

// Says how the game ended, if the last go ended it.
void settle() {
  if (!game.over()) return;
  const int line = game.won();
  log(line < 0 ? "A draw" : game.cells[lines[line][0]] == Mark::you ? "You won" : "The knob won");
}

// A cell's middle.
int across(int cell) { return left + (cell % 3) * pitch + cell_size / 2; }
int down(int cell) { return top + (cell / 3) * pitch + cell_size / 2; }

}  // namespace

KNOB_EXPORT(start) void start() { begin(); }

KNOB_EXPORT(touched) void touched(int gesture, int x, int y, int, int) {
  if (gesture == static_cast<int>(Gesture::hold)) {
    click(Click::tick);
    log("Leaving, because the screen was held");
    return quit();
  }
  if (gesture != static_cast<int>(Gesture::tap) && gesture != static_cast<int>(Gesture::double_tap)) return;

  if (game.over()) {
    click(Click::tap);
    you_first = !you_first;
    return begin();
  }
  // A tap in a gap, or off the board, is nobody's cell.
  if (!yours || x < left || y < top || (x - left) % pitch >= cell_size || (y - top) % pitch >= cell_size) return;
  const int column = (x - left) / pitch, row = (y - top) / pitch;
  if (column > 2 || row > 2 || !game.take(row * 3 + column, Mark::you)) return;

  click(Click::tap);
  log(std::string("You took ") + places[row * 3 + column]);
  yours = false;
  settle();
  if (!game.over()) wake_at(now() + thinking_ms);
  redraw();
}

KNOB_EXPORT(woke) void woke() {
  const int cell = game.reply(random());
  if (yours || !game.take(cell, Mark::knob)) return;

  click(Click::tick);
  log(std::string("The knob took ") + places[cell]);
  yours = true;
  settle();
  redraw();
}

// People may sit down while it is played. They are the table for whatever comes next.
KNOB_EXPORT(seated) int seated(int) { return 1; }

KNOB_EXPORT(draw) void draw() {
  fill(ground);
  text(Font::plain, "Hold to leave", middle, 42, faint);

  const int line = game.won();
  for (int cell = 0; cell < 9; ++cell) {
    const bool winning = line >= 0 && (lines[line][0] == cell || lines[line][1] == cell || lines[line][2] == cell);
    rect(across(cell) - cell_size / 2, down(cell) - cell_size / 2, cell_size, cell_size, winning ? lit : cell_colour);

    if (game.cells[cell] == Mark::you) {
      // A cross: two strokes, each a row of discs.
      for (int step = -17; step <= 17; ++step) {
        disc(across(cell) + step, down(cell) + step, 4, gold);
        disc(across(cell) + step, down(cell) - step, 4, gold);
      }
    } else if (game.cells[cell] == Mark::knob) {
      disc(across(cell), down(cell), 21, white);
      disc(across(cell), down(cell), 13, winning ? lit : cell_colour);
    }
  }

  const bool yours_won = line >= 0 && game.cells[lines[line][0]] == Mark::you;
  const char *saying = !game.over() ? (yours ? "Your go" : "The knob's go") : line < 0 ? "A draw" : yours_won ? "You win!" : "The knob wins";
  text(Font::body, saying, middle, 298, game.over() ? gold : white);
  if (game.over()) text(Font::small, "Tap to play again", middle, 328, faint);
}
