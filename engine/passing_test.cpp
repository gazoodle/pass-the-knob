// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the engine does for a game that asks for the knob to be passed to someone
// (Console::pass()), and the rest of what a game may ask about the people at the table: how
// old they are, whether their phone is there, and a score for a pair. Prints nothing and exits
// 0 when it passes. Run it with tools/test.
#undef NDEBUG
#include <cassert>
#include "test_film.h"
#include "test_pack.h"
#include "engine.h"
#include "fake_board.h"

using namespace engine;

namespace {

constexpr Colour games_own = rgb(255, 0, 0);

// A game that does what a phone tells it, and writes down what it hears.
struct Asker : Game {
  Console *console = nullptr;
  std::string heard;

  void start(Console &asked) override { console = &asked; }
  void turned(int) override { heard += "turned "; }
  void touched(const Touch &touch) override { heard += touch.gesture == Gesture::hold ? "held " : "touched "; }
  bool seated(int) override { return true; }
  void said(int seat, std::string_view message) override {
    if (message == "pass on") return console->pass(Console::on);
    if (message.substr(0, 5) == "pass ") console->pass(std::atoi(std::string(message.substr(5)).c_str()));
    if (message == "who") heard += "age " + std::to_string(console->seat_age(1)) + " there " + std::to_string(console->seat_present(1)) + std::to_string(console->seat_present(2)) + " ";
    if (message == "pair") {
      console->score_pair(seat, 2, 4);
      console->score_pair(seat, seat, 9);
      console->score_pair(seat, 7, 9);
      console->scored(true);
    }
  }
  void woke() override {}
  void passed(int seat) override { heard += "passed " + std::to_string(seat) + " "; }
  void draw(Canvas &canvas) override { canvas.fill(games_own); }
};

struct Knob {
  FakeBoard board;
  Asker game;
  Engine engine{board, game};
  int rowan = join("Rowan"), hazel = join("Hazel");

  int join(const std::string &name) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, "join " + name);
    return phone;
  }
  bool games_screen() const { return (*board.frame)[0] == games_own; }
  bool logged(const std::string &sentence) const { return board.logged.back() == sentence; }
};

void the_knob_is_passed_and_the_game_is_told_when_it_has_been() {
  Knob knob;
  assert(knob.games_screen());

  // The engine's own screen says who the knob is for. The knob is locked while it is in the
  // air: the game hears nothing of a twist, a swipe or a tap, and a tap does not take it.
  knob.board.say(knob.rowan, "game pass 1");
  assert(!knob.games_screen() && knob.logged("The knob is to go to Hazel"));
  knob.board.turn(1);
  knob.board.touch(Gesture::west, {200, 180}, {100, 180});
  knob.board.tap(180, 180);
  assert(knob.game.heard.empty() && !knob.games_screen());

  // A hold starts the ring filling, and letting go before it is full takes nothing.
  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  knob.board.advance(take_ms - 100);
  knob.board.touch(Gesture::released, {180, 180}, {180, 180});
  knob.board.advance(take_ms);
  assert(knob.game.heard.empty() && !knob.games_screen());

  // Held until it is full, they have it: it is felt, the game is told, and its screen is back.
  const size_t clicks = knob.board.clicks.size();
  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  knob.board.advance(take_ms - 1);
  assert(knob.game.heard.empty());
  knob.board.advance(1);
  assert(knob.game.heard == "passed 1 " && knob.games_screen() && knob.logged("Hazel has the knob"));
  assert(knob.board.clicks.size() == clicks + 2 && knob.board.clicks.back() == Click::tap);

  // The finger that took it may still be down: that is not the long hold that stops a game,
  // and the game is never told of a finger letting go.
  knob.board.touch(Gesture::long_hold, {180, 180}, {180, 180});
  knob.board.touch(Gesture::released, {180, 180}, {180, 180});
  assert(knob.games_screen() && knob.game.heard == "passed 1 ");
  knob.board.tap(180, 180);
  knob.board.turn(1);
  assert(knob.game.heard == "passed 1 touched turned ");
}

// A tap or a twist on a passed knob shows how it is taken, where the card has that film, and
// a hold takes it all the same.
void a_tap_on_a_passed_knob_shows_how_it_is_taken() {
  constexpr uint16_t help = 0x2468;
  Knob knob;
  knob.board.files[Card::own_pages] = make_pack({{"help-hold.bin", film_of(std::vector<uint16_t>(48, help))}});
  knob.board.say(knob.rowan, "game pass 1");
  const Frame pass = *knob.board.frame;

  for (int twist = 0; twist < 2; ++twist) {
    if (twist) knob.board.turn(1); else knob.board.tap(180, 180);
    knob.board.advance(100);
    assert((*knob.board.frame)[0] == help && knob.game.heard.empty());
    knob.board.advance(2000);
    assert(*knob.board.frame == pass);
  }

  knob.board.tap(180, 180);
  knob.board.advance(100);
  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  assert((*knob.board.frame)[0] != help);
  knob.board.advance(take_ms);
  assert(knob.game.heard == "passed 1 " && knob.games_screen());
}

void an_asking_can_be_taken_back_and_a_seat_must_be_there() {
  Knob knob;
  knob.board.say(knob.rowan, "game pass 7");
  assert(knob.games_screen() && knob.logged("The knob was not passed: the game named a seat nobody is in"));

  knob.board.say(knob.rowan, "game pass 0");
  assert(!knob.games_screen());
  knob.board.say(knob.rowan, "game pass -1");
  knob.board.tap(180, 180);
  assert(knob.games_screen() && knob.game.heard == "touched ");
}

// A game that knows no names has the knob passed on, and is told when someone has it.
void a_knob_is_passed_on_to_nobody_by_name() {
  Knob knob;
  knob.board.say(knob.rowan, "game pass on");
  assert(!knob.games_screen() && knob.logged("The knob is to be passed on"));
  knob.board.tap(180, 180);
  assert(knob.game.heard.empty());

  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  knob.board.advance(take_ms);
  assert(knob.game.heard == "passed -2 " && knob.games_screen() && knob.logged("The knob has been passed on"));
}

void a_game_knows_ages_and_phones_and_scores_a_pair() {
  Knob knob;
  // Pip has no phone: Rowan, the marshal, seats them. Hazel says how old she is.
  knob.board.say(knob.rowan, "marshal");
  knob.board.tap(180, 180);
  knob.board.say(knob.rowan, "seat Pip");
  knob.board.say(knob.hazel, "age 1 9");
  knob.board.say(knob.rowan, "game who");
  assert(knob.game.heard == "age 9 there 10 ");

  // A pair is one row and a medal each. Two that are not two seats are left off.
  knob.board.say(knob.rowan, "game pair");
  assert(knob.board.sent.at(knob.rowan).back() ==
         R"({"leaderboard":{"board":[{"who":0,"also":2,"name":"Rowan & Pip","points":4}],"final":true,"evening":[)"
         R"({"who":0,"name":"Rowan","gold":1,"silver":0,"bronze":0},{"who":2,"name":"Pip","gold":1,"silver":0,"bronze":0}]}})");
}

}  // namespace

int main() {
  a_tap_on_a_passed_knob_shows_how_it_is_taken();
  the_knob_is_passed_and_the_game_is_told_when_it_has_been();
  an_asking_can_be_taken_back_and_a_seat_must_be_there();
  a_knob_is_passed_on_to_nobody_by_name();
  a_game_knows_ages_and_phones_and_scores_a_pair();
}
