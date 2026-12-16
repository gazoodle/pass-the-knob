// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of tic-tac-toe and the knob's play (game.h). Prints nothing and exits 0 when it
// passes. Run it with tools/test.
#undef NDEBUG
#include <cassert>
#include "game.h"

using namespace tictactoe;

namespace {

// A board from nine characters: x is you, o is the knob, and anything else is free.
Game board(const char *cells) {
  Game game;
  for (int cell = 0; cell < 9; ++cell) game.cells[cell] = cells[cell] == 'x' ? Mark::you : cells[cell] == 'o' ? Mark::knob : Mark::none;
  return game;
}

void a_line_wins_and_a_full_board_ends_it() {
  assert(board(".........").won() == -1 && !board(".........").over());
  assert(board("xxx" "oo." "...").won() == 0);
  assert(board("x.o" "xo." "x..").won() == 3);
  assert(board("o.x" ".ox" "..o").won() == 6);
  assert(board("x.o" ".o." "o.x").won() == 7);
  const Game drawn = board("xox" "xxo" "oxo");
  assert(drawn.won() == -1 && drawn.over());
}

void a_cell_is_taken_once_and_not_after_the_end() {
  Game game;
  assert(game.take(4, Mark::you) && !game.take(4, Mark::knob) && game.cells[4] == Mark::you);
  assert(!game.take(-1, Mark::you) && !game.take(9, Mark::you));

  Game won = board("xxx" "oo." "...");
  assert(!won.take(8, Mark::knob) && won.taken() == 5);
}

void the_knob_wins_when_it_can_and_blocks_when_it_must() {
  // Winning comes before blocking.
  assert(board("xx." "oo." "...").reply(0) == 5);
  assert(board("xx." "o.." "...").reply(0) == 2);
  // Then the centre, and otherwise a free cell that chance picks, counted from the top left.
  assert(board("x.." "..." "...").reply(7) == 4);
  assert(board("x.." ".o." "..x").reply(0) == 1 && board("x.." ".o." "..x").reply(2) == 3 && board("x.." ".o." "..x").reply(5) == 7);
  assert(board("xox" "xxo" "oxo").reply(3) == -1);
}

void it_can_be_beaten_with_two_lines_at_once() {
  // You hold two corners and it took a third: your last corner makes two lines, and it can only stop one.
  Game game = board("x.o" ".o." "..x");
  assert(game.take(6, Mark::you));
  const int stopped = game.reply(0);
  assert(stopped == 3 || stopped == 7);
  assert(game.take(stopped, Mark::knob) && game.take(stopped == 3 ? 7 : 3, Mark::you));
  assert(game.won() >= 0 && game.cells[lines[game.won()][0]] == Mark::you);
}

}  // namespace

int main() {
  a_line_wins_and_a_full_board_ends_it();
  a_cell_is_taken_once_and_not_after_the_end();
  the_knob_wins_when_it_can_and_blocks_when_it_must();
  it_can_be_beaten_with_two_lines_at_once();
}
