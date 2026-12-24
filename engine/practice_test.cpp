// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The practice round (practice.h): the clock a practising game is told, and the engine
// running a real module that has one (testdata/practice_probe.cpp). Prints nothing and exits
// 0 when it passes. tools/test runs it with the folder the module was built into.
#undef NDEBUG
#include <cassert>
#include "engine.h"
#include "fake_board.h"
#include "navigator.h"
#include "test_pack.h"

using namespace engine;

namespace {

std::vector<uint8_t> module;

struct Knob {
  Knob() : board(std::make_unique<FakeBoard>()) {
    board->net = {false, "", "http://10.0.0.7", 0, true};
    board->practice = true;
    board->files["games/probe.pack"] = make_pack({{"title", bytes_of("The Probe\n")}, {"game.wasm", module}});
    engine = std::make_unique<Engine>(*board, navigator);
    assert(navigator.page() == Navigator::Page::game);
  }
  bool logged(const std::string &sentence) const { return std::count(board->logged.begin(), board->logged.end(), sentence) > 0; }
  int times(const std::string &sentence) const { return static_cast<int>(std::count(board->logged.begin(), board->logged.end(), sentence)); }
  bool told(int phone, const std::string &message) const { return std::count(board->sent.at(phone).begin(), board->sent.at(phone).end(), message) > 0; }
  void tap() { board->tap(180, 180); }
  int player(const std::string &name) {
    const int phone = board->connect();
    board->say(phone, "hello");
    board->say(phone, "join " + name);
    return phone;
  }
  std::unique_ptr<FakeBoard> board;
  Navigator navigator;
  std::unique_ptr<Engine> engine;
};

void the_clock() {
  PracticeClock clock;
  assert(clock.game(700) == 700 && clock.real(900) == 900);  // The board's, until it is started.

  clock.start(1000);
  assert(clock.game(1500) == 1500 && clock.real(1700) == 1700);
  // Half speed between two of its own times, and its own speed before and after.
  clock.slow(1500, 2000, 3000);
  assert(clock.real(2000) == 2000 && clock.real(2500) == 3000 && clock.real(3000) == 4000 && clock.real(3500) == 4500);
  assert(clock.game(1900) == 1900 && clock.game(3000) == 2500 && clock.game(4000) == 3000 && clock.game(4100) == 3100);
  // It stands still while frozen, and nothing it is asked for comes due.
  clock.freeze(3000);
  assert(clock.frozen() && clock.game(9000) == 2500 && clock.real(2600) == Board::never && clock.real(Board::never) == Board::never);
  clock.thaw(5000);
  assert(clock.game(5000) == 2500 && clock.real(3000) == 6000 && clock.game(6000) == 3000);
  // A time that has gone is due now.
  assert(clock.real(100) == 5000);
}

void asked_practised_and_then_for_real() {
  Knob knob;
  FakeBoard &board = *knob.board;
  // A deck of ten kept on the card with none dealt (games/sdk/deck.h): its size, how many
  // have been out, and its order.
  for (int number : {10, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9}) board.files["state/probe/deck"].insert(board.files["state/probe/deck"].end(), {static_cast<uint8_t>(number), 0});
  const int phone = knob.player("Hazel");
  const auto mark = board.shown;

  // Starting the game asks first, on Yes, and the game has not started.
  knob.tap();
  assert(knob.told(phone, "{\"practice\":{\"stage\":\"ask\",\"yes\":true}}"));
  assert(!knob.logged("probe practising") && !knob.logged("probe for real") && board.shown > mark);
  board.turn(-1);
  assert(knob.told(phone, "{\"practice\":{\"stage\":\"ask\",\"yes\":false}}"));
  board.turn(1);

  // The answers are chips, and a tap between or beside them answers nothing.
  board.tap(180, 120);
  assert(!knob.logged("probe practising") && !knob.logged("probe for real"));
  board.tap(180, 246);  // "Yes, show us how", the second of them.
  assert(knob.logged("probe practising") && knob.logged("The Probe is being practised, so nothing in it counts"));
  // A practice deals from the middle of the deck, so the game after it doesn't begin with the same.
  assert(knob.logged("probe dealt 5"));
  assert(board.files.count(Practice::kept_path) == 1);
  // The knob says the step, with no go-ahead and no countdown until it is read.
  assert(knob.told(phone, "{\"practice\":{\"stage\":\"on\",\"coach\":\"Twist to choose\"}}"));
  assert(board.sent.at(phone).back().find("countdown") == std::string::npos || knob.told(phone, "{\"countdown\":null}"));

  // The game's clock stands still, a twist doesn't reach the game, and a minute changes nothing.
  board.turn(1);
  board.advance(60000);
  assert(!knob.logged("woke at 10000") && knob.times("turned at 0") == 0);

  // "Got it": the go-ahead is back, and the ten seconds take twenty.
  knob.tap();
  assert(knob.told(phone, "{\"practice\":{\"stage\":\"on\"}}"));
  bool counted = false;
  for (const std::string &message : board.sent.at(phone)) counted = counted || message.find("\"total\":20000") != std::string::npos;
  assert(counted);
  board.advance(19000);
  assert(knob.times("woke at 10000") == 0);
  board.advance(1000);
  assert(knob.times("woke at 10000") == 1);

  // It scored, finished and kept something, and none of it lasts.
  assert(knob.logged("kept") && board.files.count("state/probe/kept") == 0);
  assert(board.files.count("state/records") == 0 && !knob.logged("The Probe is over, and its medals are given"));
  assert(knob.times("The knob says: Twist to choose") == 1);
  assert(knob.told(phone, "{\"practice\":{\"stage\":\"over\",\"choice\":0}}"));

  // What next: for real, which starts the game afresh with no question.
  knob.tap();
  assert(knob.logged("probe for real") && knob.told(phone, "{\"practice\":null}"));
  assert(knob.logged("probe dealt 0"));
  assert(knob.times("Asking whether The Probe is to be practised first") == 1);
  board.advance(10000);
  assert(knob.times("woke at 90000") == 1);  // The board's clock again.
  assert(board.files.count("state/probe/kept") == 1 && knob.logged("The Probe is over, and its medals are given"));
}

void asked_on_no_the_second_time_and_answered_from_a_phone() {
  Knob knob;
  FakeBoard &board = *knob.board;
  board.files[Practice::kept_path] = bytes_of("probe\n");
  const int phone = knob.player("Hazel");
  board.say(phone, "marshal");
  knob.tap();

  knob.tap();
  assert(knob.told(phone, "{\"practice\":{\"stage\":\"ask\",\"yes\":false}}"));
  // Only the marshal's answer is taken, and it is as a tap on the knob.
  const int other = knob.player("Rowan");
  board.say(other, "practice yes");
  assert(!knob.logged("probe practising"));
  board.say(phone, "practice yes");
  assert(knob.logged("probe practising"));
  board.say(phone, "practice got");
  assert(knob.told(other, "{\"practice\":{\"stage\":\"on\"}}"));

  // A hold asks whether to stop, and stopping ends the practice.
  board.advance(20000);
  board.say(phone, "practice leave");
  assert(knob.navigator.page() == Navigator::Page::game && knob.told(phone, "{\"practice\":null}"));

  // And on No, a tap plays it for real.
  knob.tap();
  knob.tap();
  assert(knob.logged("probe for real"));
}

// A module may import what the engine hasn't, as a pack built for a newer engine does: it
// loads and plays, and fails only if it calls it.
void a_newer_packs_import() {
  Knob knob;
  knob.board->files[Practice::kept_path] = bytes_of("probe\n");
  knob.tap();
  knob.tap();
  assert(knob.logged("probe for real"));
  knob.board->turn(1);
  assert(knob.logged("turned at 0"));
  knob.board->turn(9);
  assert(knob.navigator.page() == Navigator::Page::game && !knob.engine->busy_installing());
  bool failed = false;
  for (const std::string &line : knob.board->logged) failed = failed || line.find("The game failed: turned() stopped") == 0;
  assert(failed);
}

}  // namespace

// WAMR warns of the import no engine has each time the probe is loaded, which is the point
// of it, and a passing test prints nothing: 1 is errors only.
extern "C" void bh_log_set_verbose_level(uint32_t level);

int main(int count, char **arguments) {
  bh_log_set_verbose_level(1);
  assert(count == 2);
  module = file_bytes(std::string(arguments[1]) + "/practice_probe.wasm");
  assert(!module.empty());

  the_clock();
  asked_practised_and_then_for_real();
  asked_on_no_the_second_time_and_answered_from_a_phone();
  a_newer_packs_import();
}
