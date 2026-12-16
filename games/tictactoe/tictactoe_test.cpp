// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Noughts and crosses played as the knob plays it: the real module (main.cpp) in a pack, started from
// the navigator on the fake board. The rules have their own test (game_test.cpp). This one is
// about the taps, the knob's go, and leaving. Prints nothing and exits 0 when it passes.
// tools/test runs it with the folder the module was built into.
#undef NDEBUG
#include <cassert>
#include "../../engine/engine.h"
#include "../../engine/fake_board.h"
#include "../../engine/navigator.h"
#include "../../engine/test_pack.h"

using namespace engine;
using Page = Navigator::Page;

namespace {

std::vector<uint8_t> module;

struct Knob {
  FakeBoard board;
  Navigator navigator;
  std::unique_ptr<Engine> engine;

  Knob() {
    board.net = {false, "", "http://10.0.0.7", 0, true};
    board.files["games/tictactoe.pack"] = make_pack({{"title", bytes_of("Noughts and crosses\n")}, {"players", bytes_of("0\n")}, {"game.wasm", module}});
    engine = std::make_unique<Engine>(board, navigator);
    board.turn(1), board.turn(1);  // From the welcome, past the page's code, to the games.
    board.tap(180, 180);
    board.tap(180, 180);
    assert(board.serving == "games/tictactoe.pack" && said("A new game, and you go first"));
  }
  // Taps the middle of a cell, numbered row by row from the top left.
  void take(int cell) { board.tap(112 + (cell % 3) * 68, 89 + (cell / 3) * 68); }
  bool said(const std::string &sentence) const { return board.logged.back() == sentence; }
};

void a_tap_takes_a_cell_and_the_knob_answers() {
  Knob knob;
  const int shown = knob.board.shown;
  knob.take(0);
  assert(knob.said("You took the top left") && knob.board.shown == shown + 1);

  // It is the knob's go until it has had it: your taps are not taken.
  knob.take(1);
  assert(knob.said("You took the top left") && knob.board.shown == shown + 1);
  knob.board.advance(450);
  assert(knob.said("The knob took the centre") && knob.board.shown == shown + 2);

  // A tap on a cell that is taken, in a gap, or off the board is nobody's go.
  knob.take(4);
  knob.board.tap(112 + 34, 89);
  knob.board.tap(180, 300);
  assert(knob.said("The knob took the centre") && knob.board.shown == shown + 2);

  // Two in a row, and the knob must stop the third.
  knob.take(1);
  knob.board.advance(450);
  assert(knob.said("The knob took the top right"));
}

void a_game_ends_and_the_next_starts_with_the_other_side() {
  Knob knob;
  // You take the first free cell at each go, and the knob answers, until it is over.
  for (int go = 0; go < 9 && knob.board.logged.back() != "You won" && knob.board.logged.back() != "The knob won" && knob.board.logged.back() != "A draw"; ++go) {
    for (int cell = 0; cell < 9; ++cell) {
      const size_t before = knob.board.logged.size();
      knob.take(cell);
      if (knob.board.logged.size() != before) break;
    }
    knob.board.advance(450);
  }
  const std::string ending = knob.board.logged.back();
  assert(ending == "You won" || ending == "The knob won" || ending == "A draw");

  // Nothing more is taken, and the knob has no further go.
  const size_t said = knob.board.logged.size();
  knob.board.advance(1000);
  assert(knob.board.logged.size() == said);

  // A tap anywhere starts the next, and the knob goes first in it.
  knob.board.tap(180, 180);
  assert(knob.said("A new game, and the knob goes first"));
  knob.board.advance(450);
  assert(knob.said("The knob took the centre"));
}

void a_hold_leaves_for_the_knobs_menu() {
  Knob knob;
  knob.take(0);
  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  assert(knob.navigator.page() == Page::game && knob.board.serving == "console.pack");

  // The knob's go was still to come. It must not reach the navigator, or the next game.
  knob.board.advance(1000);
  knob.board.tap(180, 180);
  assert(knob.said("A new game, and you go first"));
}

}  // namespace

int main(int count, char **arguments) {
  assert(count == 2);
  module = file_bytes(std::string(arguments[1]) + "/tictactoe.wasm");
  assert(!module.empty());

  a_tap_takes_a_cell_and_the_knob_answers();
  a_game_ends_and_the_next_starts_with_the_other_side();
  a_hold_leaves_for_the_knobs_menu();
}
