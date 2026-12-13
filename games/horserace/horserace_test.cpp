// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The horse race played as the knob plays it: the real module (main.cpp) in a pack, started
// from the navigator on the fake board with two phones at the table. The rules have their own
// test (game_test.cpp). This one is about the tap, the knob, what the phones send and are told,
// and leaving. Prints nothing and exits 0 when it passes. tools/test runs it with the folder
// the module was built into.
#undef NDEBUG
#include <algorithm>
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
  int rowan = 0, hazel = 0;  // Their phones. Rowan sat down first.

  // `holder` is who the first at the table says is holding the knob, if they say.
  explicit Knob(const std::string &holder = "") {
    board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
    board.files["games/horserace.pack"] = make_pack({{"title", bytes_of("Horse Race\n")}, {"players", bytes_of("1-12\n")}, {"game.wasm", module}});
    engine = std::make_unique<Engine>(board, navigator);
    rowan = join("Rowan"), hazel = join("Hazel");
    if (!holder.empty()) board.say(rowan, "knob " + holder);
    while (navigator.page() != Page::directory) board.turn(1);
    board.tap(180, 180);
    board.tap(180, 180);
    assert(board.serving == "games/horserace.pack" && said("A new cup, with 3 riders"));
  }
  int join(const std::string &name) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, "join " + name);
    return phone;
  }
  bool said(const std::string &sentence) const { return board.logged.back() == sentence; }
  // Whether the last thing a phone was sent, the scores aside, has this in it.
  bool told(int phone, const std::string &part) {
    const auto &sent = board.sent[phone];
    const auto last = std::find_if(sent.rbegin(), sent.rend(), [](const std::string &message) { return message.rfind("{\"leaderboard\"", 0) != 0; });
    return last != sent.rend() && last->find(part) != std::string::npos;
  }
  // Taps, waits out the countdown, and has a phone gallop until the race is over.
  void race(int phone) {
    board.tap(180, 180);
    board.advance(3000);
    for (int batch = 0; batch < 200 && board.logged.back().find(" is off") != std::string::npos; ++batch) {
      board.say(phone, "game go lr");
      board.advance(200);
    }
  }
};

void the_knobs_rider_is_whoever_the_table_says_holds_the_knob() {
  Knob unnamed;
  assert(unnamed.told(unnamed.hazel, "\"phase\":\"lineup\"") && unnamed.told(unnamed.hazel, "\"name\":\"The Knob\""));
  Knob knob("Pip");
  assert(knob.told(knob.hazel, "\"phase\":\"lineup\"") && knob.told(knob.hazel, "\"name\":\"Pip\""));
}

// The last the phone was told of the scores.
std::string leaderboard(Knob &knob, int phone) {
  const auto &sent = knob.board.sent[phone];
  const auto found = std::find_if(sent.rbegin(), sent.rend(), [](const std::string &message) { return message.rfind("{\"leaderboard\"", 0) == 0; });
  return found == sent.rend() ? "" : *found;
}

void the_cup_is_the_engines_leaderboard_and_gives_medals() {
  Knob knob("Pip");
  // Rowan gallops and wins. Hazel and the knob's rider never leave the start, and get nothing.
  knob.race(knob.rowan);
  assert(leaderboard(knob, knob.hazel) ==
         R"({"leaderboard":{"board":[{"who":0,"name":"Rowan","points":10},{"who":-1,"name":"Pip","points":0},{"who":1,"name":"Hazel","points":0}],"final":false,"evening":[]}})");
  knob.race(knob.rowan);
  knob.race(knob.rowan);
  assert(leaderboard(knob, knob.hazel) ==
         R"({"leaderboard":{"board":[{"who":0,"name":"Rowan","points":30},{"who":-1,"name":"Pip","points":0},{"who":1,"name":"Hazel","points":0}],"final":true,"evening":[{"who":0,"name":"Rowan","gold":1,"silver":0,"bronze":0}]}})");
}

void a_race_is_counted_down_run_and_won() {
  Knob knob;
  knob.board.tap(180, 180);
  assert(knob.said("Race 1 is about to start") && knob.told(knob.rowan, "\"go_in\":3"));

  // Nothing counts before the off, on a phone or on the knob.
  const size_t clicks = knob.board.clicks.size();
  knob.board.say(knob.hazel, "game go lrlr");
  knob.board.turn(2);
  knob.board.advance(1000);
  assert(knob.board.clicks.size() == clicks && knob.told(knob.rowan, "\"go_in\":2"));
  knob.board.advance(2000);
  assert(knob.said("Race 1 is off") && knob.told(knob.hazel, "\"points\":0},{\"name\":\"Rowan\",\"at\":0"));

  // The knob is rocked: each swing is felt, and spinning on is not.
  const size_t off = knob.board.clicks.size();
  knob.board.turn(2), knob.board.turn(3), knob.board.turn(-2);
  assert(knob.board.clicks.size() == off + 2);

  // A hold in a race doesn't leave it.
  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  assert(knob.board.serving == "games/horserace.pack");

  // Hazel gallops home. The phones hear where the horses are as she goes.
  knob.board.say(knob.hazel, "game go lr");
  knob.board.advance(200);
  assert(knob.told(knob.rowan, "\"name\":\"Hazel\",\"at\":12,\"place\":2"));
  for (int batch = 0; batch < 200 && knob.said("Race 1 is off"); ++batch) {
    knob.board.say(knob.hazel, "game go lr");
    knob.board.advance(200);
  }
  assert(knob.said("Race 1 went to Hazel") && knob.told(knob.rowan, "\"phase\":\"result\""));
  assert(knob.told(knob.rowan, "\"name\":\"Hazel\",\"at\":1000,\"place\":1,\"points\":10"));
}

void a_cup_is_three_races_and_then_another() {
  Knob knob;
  knob.race(knob.hazel), knob.race(knob.rowan);
  assert(knob.said("Race 2 went to Rowan"));
  knob.race(knob.hazel);
  // The engine gives the evening's medals as the cup ends.
  assert(knob.board.logged[knob.board.logged.size() - 2] == "The cup went to Hazel" && knob.said("Horse Race is over, and its medals are given"));
  assert(knob.told(knob.rowan, "\"phase\":\"finished\""));

  // Nothing more happens by itself. A tap is a new cup's line-up, and a hold leaves.
  const size_t logged = knob.board.logged.size();
  knob.board.advance(5000);
  assert(knob.board.logged.size() == logged);
  knob.board.tap(180, 180);
  assert(knob.said("A new cup, with 3 riders") && knob.told(knob.rowan, "\"points\":0},{\"name\":\"Rowan\",\"at\":0,\"place\":1,\"points\":0"));
  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  assert(knob.navigator.page() == Page::game && knob.board.serving == "console.pack");
}

// A cup needn't be finished: a hold between races leaves, as the result's screen says.
void a_hold_between_races_leaves_the_cup() {
  Knob knob;
  knob.race(knob.hazel);
  assert(knob.said("Race 1 went to Hazel"));
  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  const std::vector<std::string> &logged = knob.board.logged;
  assert(std::find(logged.begin(), logged.end(), "Leaving, because the screen was held") != logged.end());
  assert(knob.navigator.page() == Page::game && knob.board.serving == "console.pack");

  // The game's clock stopped with it.
  const size_t said = logged.size();
  knob.board.advance(5000);
  assert(logged.size() == said);
}

void someone_who_sits_down_late_gets_a_horse() {
  Knob knob;
  knob.board.tap(180, 180);
  knob.board.advance(3000);
  const int ash = knob.join("Ash");
  assert(knob.told(ash, "\"name\":\"Ash\",\"at\":0"));
  knob.board.say(ash, "game go l");
  knob.board.advance(200);
  assert(knob.told(knob.rowan, "\"name\":\"Ash\",\"at\":6,\"place\":1"));
}

// With nobody at the table the knob races two horses of its own, and the game is not objected to.
void one_person_plays_alone_against_the_knobs_horses() {
  FakeBoard board;
  Navigator navigator;
  board.net = {true, "Pass the Knob", "http://192.168.4.1", 0, false};
  board.files["games/horserace.pack"] = make_pack({{"title", bytes_of("Horse Race\n")}, {"players", bytes_of("0-12\n")}, {"game.wasm", module}});
  Engine engine(board, navigator);
  while (navigator.page() != Page::directory) board.turn(1);
  board.tap(180, 180);
  board.tap(180, 180);
  assert(board.logged.back() == "A new cup, with 3 riders");

  board.tap(180, 180);
  board.advance(3000);
  for (int swing = 0; swing < 400 && board.logged.back() == "Race 1 is off"; ++swing) {
    board.turn(swing % 2 ? -2 : 2);
    board.advance(100);
  }
  assert(board.logged.back() == "Race 1 went to The Knob");

  // Left alone, the knob's horses still finish the race between them.
  board.tap(180, 180);
  board.advance(3000 + 45000);
  assert(board.logged.back() == "Race 2 went to Dobbin" || board.logged.back() == "Race 2 went to Biscuit");
}

}  // namespace

int main(int count, char **arguments) {
  assert(count == 2);
  module = file_bytes(std::string(arguments[1]) + "/horserace.wasm");
  assert(!module.empty());

  the_knobs_rider_is_whoever_the_table_says_holds_the_knob();
  the_cup_is_the_engines_leaderboard_and_gives_medals();
  a_race_is_counted_down_run_and_won();
  a_cup_is_three_races_and_then_another();
  a_hold_between_races_leaves_the_cup();
  someone_who_sits_down_late_gets_a_horse();
  one_person_plays_alone_against_the_knobs_horses();
}
