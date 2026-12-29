// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Shove Off (game.h), and the levels that ship (levels.h): every one can be
// done, in the moves it says. Prints nothing and exits 0 when it passes.
#undef NDEBUG
#include <cassert>
#include <iterator>
#include "levels.h"
#include "solve.h"

using namespace shoveoff;

namespace {

void a_piece_slides_until_something_is_in_its_way() {
  // A red piece, a crate two cells to its right, and a rock under it.
  Board board = Board::of("5 a0021 o3011 x0111 E01a");
  assert(board.size == 5 && board.pieces.size() == 3 && board.gates.size() == 1);

  assert(board.push(0, Way::right) == Moved::slid && board.pieces[0].x == 1);
  assert(board.push(0, Way::right) == Moved::no);  // The crate.
  assert(board.push(0, Way::up) == Moved::no);     // The edge, with no gate in it.
  assert(board.push(0, Way::left) == Moved::slid && board.push(0, Way::down) == Moved::no);  // The rock.
  assert(board.push(2, Way::right) == Moved::no);  // A rock never moves.
  assert(board.at(0, 0) == 0 && board.at(1, 0) == 0 && board.at(3, 0) == 1 && board.at(4, 4) == -1);
}

void a_piece_leaves_through_a_gate_of_its_colour_that_it_fits() {
  // Red is two cells high, with a red gate one cell long beside it and a blue one below.
  Board board = Board::of("5 a4012 b4311 o4211 E01a E11b S41a");
  assert(!board.can(0, Way::right));  // The red gate there is too short for it.
  assert(!board.can(1, Way::right));  // Blue's row has no gate.
  assert(!board.can(2, Way::right));  // A crate never leaves.

  // Blue goes up to its gate once the crate and red are out of the way.
  assert(board.push(0, Way::left) == Moved::slid && board.push(2, Way::up) == Moved::slid && board.push(2, Way::up) == Moved::slid);
  assert(board.push(1, Way::up) == Moved::slid && board.push(1, Way::up) == Moved::slid);
  assert(board.push(1, Way::right) == Moved::left && board.pieces[1].gone && board.at(4, 1) == -1);
  assert(board.push(1, Way::left) == Moved::no && board.left() == 1 && !board.done());

  // Red leaves end on through the gate at the bottom.
  assert(board.push(0, Way::down) == Moved::slid && board.push(0, Way::down) == Moved::slid && board.push(0, Way::down) == Moved::slid);
  assert(board.push(0, Way::right) == Moved::slid && board.push(0, Way::down) == Moved::left && board.done());
}

void a_line_that_is_wrong_is_no_board() {
  assert(Board::of("5 a0021 a1011 E01a").size == 0);  // One piece on another.
  assert(Board::of("5 a4021 E01a").size == 0);        // Off the board.
  assert(Board::of("5 a0011 E01b").size == 0);        // No gate of its colour.
  assert(Board::of("5 a0011 E42a").size == 0);        // A gate off the side.
  assert(Board::of("5 a0011 what E01a").size == 0);
  assert(Board::of("").size == 0);
}

void a_move_is_one_piece_one_way_and_is_taken_back_whole() {
  Game game(Board::of("5 a0011 o0211 E01a"));
  assert(!game.can_undo() && !game.undo());

  // Three cells along is one move, and so is the cell back.
  for (int cell = 0; cell < 3; ++cell) assert(game.push(0, Way::right) == Moved::slid);
  assert(game.moves == 1 && game.push(0, Way::up) == Moved::no && game.moves == 1);
  assert(game.push(0, Way::left) == Moved::slid && game.moves == 2 && game.board.pieces[0].x == 2);

  assert(game.undo() && game.moves == 1 && game.board.pieces[0].x == 3);
  // The same way again after a move was taken back is a new move.
  assert(game.push(0, Way::right) == Moved::slid && game.moves == 2 && game.push(0, Way::right) == Moved::left && game.moves == 2);
  assert(game.board.done() && game.undo() && !game.board.done() && game.board.pieces[0].x == 3);
  assert(game.undo() && game.board.pieces[0].x == 0 && !game.can_undo());
}

void every_level_can_be_done_in_the_moves_it_says() {
  assert(std::size(levels) == 40);
  int last = 0;
  for (const char *const level : levels) {
    const Board board = Board::of(level);
    assert(board.size == 5 && board.par > 0 && fewest(board) == board.par);
    // What the dial has room for, and what the solver can hold.
    assert(board.pieces.size() <= 12 && board.left() >= 1);
    last = board.par;
  }
  assert(last >= 10);  // They end harder than they began.
}

}  // namespace

int main() {
  a_piece_slides_until_something_is_in_its_way();
  a_piece_leaves_through_a_gate_of_its_colour_that_it_fits();
  a_line_that_is_wrong_is_no_board();
  a_move_is_one_piece_one_way_and_is_taken_back_whole();
  every_level_can_be_done_in_the_moves_it_says();
}
