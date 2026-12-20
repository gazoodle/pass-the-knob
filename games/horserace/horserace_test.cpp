// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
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
#include "game.h"

using namespace engine;
using Page = Navigator::Page;

namespace {

std::vector<uint8_t> module;

struct Knob {
  FakeBoard board;
  Navigator navigator;
  std::unique_ptr<Engine> engine;
  int rowan = 0, hazel = 0;  // Their phones. Rowan sat down first.

  // `holder` is who the marshal says is holding the knob, if they say.
  explicit Knob(const std::string &holder = "") {
    board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
    board.files["games/horserace.pack"] = make_pack({{"title", bytes_of("Horse Race\n")}, {"players", bytes_of("1-12\n")}, {"game.wasm", module}});
    engine = std::make_unique<Engine>(board, navigator);
    rowan = join("Rowan"), hazel = join("Hazel");
    board.say(rowan, "marshal");  // Whoever holds the knob agrees that Rowan is the marshal.
    board.tap(180, 180);
    if (!holder.empty()) board.say(rowan, "knob " + holder);
    assert(navigator.page() == Page::game);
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
  // Whether the last thing the game told a phone has this in it.
  // The last thing a phone was told by the game, or about the time.
  std::string last(int phone, const std::string &kind) {
    const auto &sent = board.sent[phone];
    const auto found = std::find_if(sent.rbegin(), sent.rend(), [&](const std::string &message) { return message.rfind("{\"" + kind + "\"", 0) == 0; });
    return found == sent.rend() ? "" : *found;
  }
  bool told(int phone, const std::string &part) { return last(phone, "game").find(part) != std::string::npos; }
  // The go-ahead for whatever the game waits to do, from Rowan, the marshal, with Hazel ready.
  // A tap on the knob gives none while a marshal is there.
  void go() {
    board.tap(180, 180);
    board.say(hazel, "ready 1");
    board.say(rowan, "go");
  }
  // Goes, waits out the countdown, and has a phone gallop until the race is over, jumping
  // whatever hurdle it reaches.
  void race(int phone) {
    go();
    board.advance(5000);
    for (int batch = 0; batch < 200 && board.logged.back().find(" is off") != std::string::npos; ++batch) {
      board.say(phone, "game go lrj");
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
  knob.go();
  assert(knob.said("Race 1 is about to start"));
  // The seconds to the off are the engine's to tell (engine/countdown.h).
  assert(knob.last(knob.rowan, "countdown") == R"({"countdown":{"starts":5000,"left":95000,"total":90000,"ready":5000}})");
  // The dial is the engine's meanwhile: its fuse, on its own blue (engine/ready.h).
  assert((*knob.board.frame)[0] == rgb(10, 22, 58));

  // Nothing counts before the off, on a phone or on the knob: the only click is the tick of
  // the engine's Get Ready, a second on.
  const size_t clicks = knob.board.clicks.size();
  knob.board.say(knob.hazel, "game go lrlr");
  knob.board.turn(2);
  knob.board.advance(1000);
  assert(knob.board.clicks.size() == clicks + 1 && knob.last(knob.rowan, "countdown") == R"({"countdown":{"starts":4000,"left":94000,"total":90000,"ready":5000}})");
  // At the off the race has no more to say of its time, and "Go" is said all the same, and
  // felt once. The seconds grow in the hand, from a tick to a tap, and "Go" is a buzz.
  knob.board.advance(4000);
  assert(knob.last(knob.rowan, "countdown") == R"({"countdown":null,"go":true})");
  assert((std::vector<Click>(knob.board.clicks.begin() + clicks, knob.board.clicks.end()) == std::vector<Click>{Click::tick, Click::firm, Click::firm, Click::tap, Click::buzz}));
  assert(knob.said("Race 1 is off") && knob.told(knob.hazel, "\"points\":0,\"waiting\":false},{\"name\":\"Rowan\",\"at\":0"));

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

  // Nothing more happens by itself. A go-ahead is a new cup's line-up, and a hold leaves.
  const size_t logged = knob.board.logged.size();
  knob.board.advance(5000);
  assert(knob.board.logged.size() == logged);
  knob.go();
  assert(knob.said("A new cup, with 3 riders") && knob.told(knob.rowan, "\"points\":0,\"waiting\":false},{\"name\":\"Rowan\",\"at\":0,\"place\":1,\"points\":0"));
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

void the_marshal_ends_the_cup_between_races() {
  Knob knob;
  // Only the marshal, and not while a race is on.
  knob.board.say(knob.hazel, "game end");
  knob.go();
  knob.board.advance(5000);
  knob.board.say(knob.rowan, "game end");
  assert(knob.board.serving == "games/horserace.pack");

  knob.race(knob.hazel);
  knob.board.say(knob.rowan, "game end");
  const std::vector<std::string> &logged = knob.board.logged;
  assert(std::find(logged.begin(), logged.end(), "Leaving, because the marshal ended the cup") != logged.end());
  assert(knob.board.serving == "console.pack");
}

// The engine keeps the question of who is to be the marshal off the screen while a race is on
// (engine.h), which takes a game that asks for go-aheads to show.
void the_marshals_question_waits_for_the_race_to_end() {
  constexpr Colour question = rgb(10, 22, 58);
  Knob knob;
  const auto corner = [&] { return (*knob.board.frame)[0]; };
  knob.go();
  knob.board.advance(5000 + Countdown::go_ms);  // The engine's "Go" is on the same blue, and has gone.
  assert(knob.said("Race 1 is off"));

  // Rowan, the marshal, closes his page, so the asking will be the knob's to decide once he has
  // been gone a minute (role.h). Hazel asks mid-race. The dial stays the race's, and a twist
  // is a stride, not a refusal.
  knob.board.disconnect(knob.rowan);
  knob.board.say(knob.hazel, "marshal");
  assert(knob.said("Hazel asks to be the marshal") && corner() != question);
  knob.board.turn(1);
  const std::vector<std::string> &logged = knob.board.logged;
  const auto refused = [&] { return std::find(logged.begin(), logged.end(), "Hazel was not made the marshal: whoever holds the knob refused") != logged.end(); };
  assert(!refused());

  // The race over, the game waits for a go-ahead, and the question is asked.
  for (int batch = 0; batch < 200 && logged.back().find(" went to ") == std::string::npos; ++batch) {
    knob.board.say(knob.hazel, "game go lrj");
    knob.board.advance(200);
  }
  knob.board.advance(Table::gone_ms);
  assert(corner() == question);
  knob.board.tap(180, 180);
  assert(knob.said("Hazel is the marshal now") && corner() != question);
}

// Any game can be stopped part way, by the engine (engine/stopping.h): a long hold asks, and
// only a twist to "Stop the game" and a tap stop it. A race is where a hold alone does nothing.
void a_long_hold_a_twist_and_a_tap_stop_the_game() {
  Knob knob;
  knob.go();
  knob.board.advance(5000);
  const Frame race = *knob.board.frame;
  knob.board.touch(Gesture::long_hold, {180, 180}, {180, 180});
  assert(*knob.board.frame != race);
  knob.board.tap(180, 180);  // "Carry on" is what a tap alone does.
  assert(knob.board.serving == "games/horserace.pack");

  knob.board.touch(Gesture::long_hold, {180, 180}, {180, 180});
  knob.board.turn(1);
  knob.board.tap(180, 180);
  const std::vector<std::string> &logged = knob.board.logged;
  assert(std::find(logged.begin(), logged.end(), "Horse Race was stopped from the knob") != logged.end());
  assert(knob.board.serving == "console.pack");
}

void someone_who_sits_down_late_gets_a_horse() {
  Knob knob;
  knob.go();
  knob.board.advance(5000);
  const int ash = knob.join("Ash");
  assert(knob.told(ash, "\"name\":\"Ash\",\"at\":0"));
  knob.board.say(ash, "game go l");
  knob.board.advance(200);
  assert(knob.told(knob.rowan, "\"name\":\"Ash\",\"at\":6,\"place\":1"));
}

// A race started too soon is called back by the marshal, until it has a result.
void the_marshal_calls_a_race_back() {
  Knob knob;
  // Hazel is not ready, so the first go-ahead only nudges her, and the second starts the race.
  knob.board.say(knob.rowan, "go");
  assert(knob.told(knob.rowan, "\"phase\":\"lineup\""));
  knob.board.say(knob.rowan, "go");
  assert(knob.said("Race 1 is about to start"));

  // Ash sits down during the countdown. Called back, the line-up has Ash's horse in it.
  knob.join("Ash");
  knob.board.say(knob.hazel, "back");
  assert(knob.told(knob.rowan, "\"phase\":\"countdown\""));
  knob.board.say(knob.rowan, "back");
  assert(knob.said("The marshal took the game back a step") && knob.told(knob.rowan, "\"phase\":\"lineup\"") && knob.told(knob.rowan, "\"name\":\"Ash\""));
  const size_t logged = knob.board.logged.size();
  knob.board.advance(5000);
  assert(knob.board.logged.size() == logged);

  // It is run again as race 1, and called back from the middle of it as well.
  knob.go();
  knob.board.advance(5000);
  knob.board.say(knob.hazel, "game go lr");
  knob.board.say(knob.rowan, "back");
  assert(knob.told(knob.rowan, "\"phase\":\"lineup\""));
  knob.race(knob.hazel);
  assert(knob.said("Race 1 went to Hazel"));

  // A race that has its result stays run.
  knob.board.say(knob.rowan, "back");
  assert(knob.said("The marshal asked for a step back, and the game can't go back from here") && knob.told(knob.rowan, "\"phase\":\"result\""));
}

// With nobody at the table the knob races two horses of its own, and the game is not objected to.
Pad triggers(int lt, int rt) {
  Pad pad;
  pad.connected = true;
  pad.lt = static_cast<uint8_t>(lt);
  pad.rt = static_cast<uint8_t>(rt);
  return pad;
}

void a_controller_rides_its_seats_horse() {
  Knob knob;
  knob.board.say(knob.rowan, "pad 1 0");  // The marshal gives Hazel controller 1.
  knob.go();
  knob.board.advance(5000);
  assert(knob.told(knob.rowan, R"("name":"Hazel","at":0,)"));

  // LT and RT in turn gallop. A trigger resting half down is still pressed.
  for (int stride = 0; stride < 10; ++stride) {
    knob.board.pad(0, stride % 2 ? triggers(0, 255) : triggers(255, 100));
    knob.board.advance(100);
  }
  assert(!knob.told(knob.rowan, R"("name":"Hazel","at":0,)") && knob.told(knob.rowan, R"("name":"The Knob","at":0,)"));
  assert(knob.told(knob.rowan, R"("name":"Rowan","at":0,)"));
}

void a_hurdle_waits_for_a_jump() {
  Knob knob;
  knob.race(knob.rowan);
  knob.go();
  knob.board.advance(5000);
  assert(knob.told(knob.rowan, R"("hurdles":[250,500,750])"));

  // The knob's horse reaches the first hurdle and stops there until the knob is tapped.
  for (int swing = 0; swing < 100 && !knob.told(knob.rowan, R"("waiting":true)"); ++swing) {
    knob.board.turn(swing % 2 ? -2 : 2);
    knob.board.advance(100);
  }
  assert(knob.told(knob.rowan, R"("name":"The Knob","at":250,)"));
  knob.board.turn(2), knob.board.turn(-2);
  knob.board.advance(200);
  assert(knob.told(knob.rowan, R"("name":"The Knob","at":250,)"));
  knob.board.tap(180, 180);
  knob.board.turn(2);
  knob.board.advance(200);
  assert(!knob.told(knob.rowan, R"("waiting":true)") && !knob.told(knob.rowan, R"("name":"The Knob","at":250,)"));
}

// Triggers that overlap as they gallop are not a jump: until 2026-12-15 they were, and every
// horse cleared each hurdle as it reached it. A is.
void a_controllers_horse_waits_at_a_hurdle_for_its_a() {
  Knob knob;
  knob.board.say(knob.rowan, "pad 1 0");  // The marshal gives Hazel controller 1.
  knob.race(knob.rowan);
  knob.go();
  knob.board.advance(5000);

  const auto gallop = [&] {
    // Each trigger goes down while the other is still held, and then the other comes up.
    for (int stride = 0; stride < 200; ++stride) {
      knob.board.pad(0, triggers(255, 255));
      knob.board.pad(0, stride % 2 ? triggers(0, 255) : triggers(255, 0));
      knob.board.advance(100);
    }
  };
  gallop();
  assert(knob.told(knob.rowan, R"("name":"Hazel","at":250,)"));

  Pad a = triggers(0, 0);
  a.buttons = Pad::a;
  knob.board.pad(0, a);
  gallop();
  assert(knob.told(knob.rowan, R"("name":"Hazel","at":500,)"));
}

void one_person_plays_alone_against_the_knobs_horses() {
  FakeBoard board;
  Navigator navigator;
  board.net = {true, "Pass the Knob", "http://192.168.4.1", 0, false};
  board.files["games/horserace.pack"] = make_pack({{"title", bytes_of("Horse Race\n")}, {"players", bytes_of("0-12\n")}, {"game.wasm", module}});
  Engine engine(board, navigator);
  assert(navigator.page() == Page::game);
  board.tap(180, 180);
  assert(board.logged.back() == "Race 1 is about to start");
  board.advance(5000);
  for (int swing = 0; swing < 400 && board.logged.back() == "Race 1 is off"; ++swing) {
    board.turn(swing % 2 ? -2 : 2);
    board.advance(100);
  }
  assert(board.logged.back() == "Race 1 went to The Knob");

  // Left alone, the knob's horses still finish the race between them.
  board.tap(180, 180);
  board.advance(5000 + 45000);
  assert(board.logged.back() == "Race 2 went to Dobbin" || board.logged.back() == "Race 2 went to Biscuit");

  // Win the last race by rocking the knob and tapping at each hurdle.
  board.tap(180, 180);
  board.advance(5000);
  constexpr int swings = (horserace::hurdle(0) + horserace::knob_stride - 1) / horserace::knob_stride;
  for (int swing = 0; swing < 400 && board.logged.back() == "Race 3 is off"; ++swing) {
    board.turn(swing % 2 ? -2 : 2);
    if ((swing + 1) % swings == 0 && swing < horserace::hurdles * swings) board.tap(180, 180);
    board.advance(100);
  }
  assert(board.logged[board.logged.size() - 3] == "Race 3 went to The Knob");
  assert(board.logged.back() == "Horse Race is over, and its medals are given");
  board.tap(180, 180);
  assert(board.logged.back() == "Race 1 is about to start");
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
  the_marshal_ends_the_cup_between_races();
  the_marshals_question_waits_for_the_race_to_end();
  a_long_hold_a_twist_and_a_tap_stop_the_game();
  someone_who_sits_down_late_gets_a_horse();
  the_marshal_calls_a_race_back();
  one_person_plays_alone_against_the_knobs_horses();
  a_controller_rides_its_seats_horse();
  a_hurdle_waits_for_a_jump();
  a_controllers_horse_waits_at_a_hurdle_for_its_a();
}
