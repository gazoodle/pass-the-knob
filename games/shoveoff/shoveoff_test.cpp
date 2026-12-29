// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Shove Off played as the knob plays it: the real module (main.cpp) in a pack, started from
// the navigator on the fake board. The rules and the levels have their own test
// (game_test.cpp). This one is about the twists and taps, a phone's pushes, taking a move
// back and what is kept. Prints nothing and exits 0 when it passes. tools/test runs it with
// the folder the module was built into.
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

  // `card` is what an earlier knob left on its card.
  explicit Knob(const decltype(FakeBoard::files) &card = {}) {
    board.net = {false, "", "http://10.0.0.7", 0, true};
    for (const auto &[path, bytes] : card) board.files[path] = bytes;
    board.files["games/shoveoff.pack"] = make_pack({{"title", bytes_of("Shove Off\n")}, {"players", bytes_of("0\n")}, {"game.wasm", module}});
    engine = std::make_unique<Engine>(board, navigator);
    assert(navigator.page() == Page::game);
    board.tap(180, 180);
    assert(board.serving == "games/shoveoff.pack");
    // With no marshal, a tap on the knob is the go-ahead it starts on.
    board.tap(180, 180);
  }
  // Taps the middle of a cell of the board.
  void tap(int column, int row) { board.tap(65 + column * 46 + 23, 65 + row * 46 + 23); }
  void tap_off() { board.tap(180, 30); }
  bool said(const std::string &sentence) const { return board.logged.back() == sentence; }
  int phone(const std::string &name) {
    const int phone = board.connect();
    board.say(phone, "hello"), board.say(phone, "join " + name);
    return phone;
  }
  bool told(int phone, const std::string &part) const { return board.sent.at(phone).back().find(part) != std::string::npos; }
};

// Level 1 is one piece at (1, 2) with its gate at the right of its row. Level 2 is one at
// (1, 3) with its gate at the top of column 3.
void a_tap_takes_hold_and_a_twist_slides_it_out() {
  Knob knob;
  assert(knob.said("Level 1 begins"));

  // A twist before anything is held moves nothing.
  knob.board.turn(1);
  knob.tap(1, 2);
  for (int cell = 0; cell < 3; ++cell) knob.board.turn(1);
  assert(knob.said("Level 1 begins"));
  knob.board.turn(1);
  assert(knob.said("Level 1 was done in 1 moves"));

  // A tap plays the next level, and how far it has got is on the card.
  knob.board.tap(180, 180);
  assert(knob.said("Level 2 begins"));
  Knob later(knob.board.files);
  assert(later.said("Level 2 begins"));
}

void it_can_be_played_with_no_aim() {
  Knob knob;
  // Taps off the board take hold of the piece walked to, and one spin takes it out.
  knob.tap_off();
  knob.board.turn(6);
  assert(knob.said("Level 1 was done in 1 moves"));
  knob.tap_off();
  assert(knob.said("Level 2 begins"));

  // Along two, then the next tap turns its way to up and down, and anticlockwise is up.
  knob.tap_off();
  knob.board.turn(2);
  knob.tap_off();
  knob.board.turn(-4);
  assert(knob.said("Level 2 was done in 2 moves"));

  // A twist chooses among the levels reached, and stops at the furthest.
  knob.board.turn(1), knob.board.turn(-1), knob.board.turn(-1), knob.board.turn(-1);
  knob.tap_off();
  assert(knob.said("Level 1 begins"));
}

void a_move_is_taken_back_with_a_swipe() {
  Knob knob;
  knob.tap(1, 2);
  knob.board.turn(2);
  knob.board.touch(Gesture::east, {100, 180}, {260, 180});

  // It is back where it began, so the same piece is under the same tap and four cells from out.
  assert(knob.said("A swipe to the right took the game back a choice"));
  knob.tap(1, 2);
  knob.board.turn(3);
  assert(knob.said("A swipe to the right took the game back a choice"));
  knob.board.turn(1);
  assert(knob.said("Level 1 was done in 1 moves"));
}

void a_finger_drags_a_piece() {
  Knob knob;
  // Two cells to the right, and the swipe that ends the drag doesn't take the move back.
  knob.board.touch(Gesture::moving, {134, 180}, {180, 180});
  knob.board.touch(Gesture::moving, {134, 180}, {226, 180});
  knob.board.touch(Gesture::east, {134, 180}, {226, 180});
  assert(knob.said("Level 1 begins"));

  // A drag that starts on no piece moves nothing, and one past the edge goes out by the gate.
  knob.board.touch(Gesture::moving, {134, 180}, {300, 180});
  knob.board.touch(Gesture::east, {134, 180}, {300, 180});
  assert(knob.said("A swipe to the right took the game back a choice"));
  knob.board.touch(Gesture::moving, {134, 180}, {340, 180});
  assert(knob.said("Level 1 was done in 1 moves"));
  knob.board.touch(Gesture::east, {134, 180}, {340, 180});
  knob.board.tap(180, 180);

  // Level 2's piece is at (1, 3) and its gate is at the top of column 3: round the corner
  // in one drag, across and then up and out.
  knob.board.touch(Gesture::moving, {134, 226}, {226, 226});
  knob.board.touch(Gesture::moving, {134, 226}, {226, 30});
  assert(knob.said("Level 2 was done in 2 moves"));
}

void a_phone_moves_the_same_board() {
  Knob knob;
  const int hazel = knob.phone("Hazel");
  assert(knob.told(hazel, "\"phase\":\"playing\"") && knob.told(hazel, "\"pieces\":[[0,1,2,1,1]]") && knob.told(hazel, "\"gates\":[[1,2,1,0]]"));

  // A push is one cell. One that can't go changes nothing, and neither does a piece that isn't there.
  knob.board.say(hazel, "game push 0 1");
  assert(knob.told(hazel, "\"pieces\":[[0,2,2,1,1]]") && knob.told(hazel, "\"moves\":1") && knob.told(hazel, "\"undo\":true"));
  knob.board.say(hazel, "game push 0 0"), knob.board.say(hazel, "game push 0 0"), knob.board.say(hazel, "game push 0 0");
  knob.board.say(hazel, "game push 7 1"), knob.board.say(hazel, "game push 0 9");
  assert(knob.told(hazel, "\"pieces\":[[0,2,0,1,1]]") && knob.told(hazel, "\"moves\":2"));

  knob.board.say(hazel, "game undo");
  assert(knob.told(hazel, "\"pieces\":[[0,2,2,1,1]]") && knob.told(hazel, "\"moves\":1"));
  knob.board.say(hazel, "game push 0 1"), knob.board.say(hazel, "game push 0 1"), knob.board.say(hazel, "game push 0 1");
  assert(knob.said("Level 1 was done in 2 moves") && knob.told(hazel, "\"phase\":\"done\"") && knob.told(hazel, "\"pieces\":[[-1,"));

  // Only a level that has been reached can be played.
  knob.board.say(hazel, "game play 3");
  assert(knob.told(hazel, "\"phase\":\"done\""));
  knob.board.say(hazel, "game play 2");
  assert(knob.said("Level 2 begins") && knob.told(hazel, "\"level\":2"));
}

}  // namespace

int main(int count, char **arguments) {
  assert(count == 2);
  module = file_bytes(std::string(arguments[1]) + "/shoveoff.wasm");
  assert(!module.empty());

  a_tap_takes_hold_and_a_twist_slides_it_out();
  it_can_be_played_with_no_aim();
  a_move_is_taken_back_with_a_swipe();
  a_finger_drags_a_piece();
  a_phone_moves_the_same_board();
}
