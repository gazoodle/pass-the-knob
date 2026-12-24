// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Safecracker played as the knob plays it: the real module (main.cpp) in a pack, started from
// the navigator on the fake board. The rules have their own test (game_test.cpp). This one is
// about the spin for who goes first, the clicks of a safe, the knob changing hands, the loot
// shared, pocketed with nothing told to anyone, the alarm, naming the thief, and the scores.
// The fake board's random numbers count up, so the test works out from the rules which safe
// the module will make. Prints nothing and exits 0 when it passes. tools/test runs it with
// the folder the module was built into.
#include "../../engine/test_knob.h"
#include "game.h"

using namespace engine;
using safecracker::numbers;
using safecracker::turn_ms;

namespace {

std::vector<uint8_t> module;
const std::string pack_path = "games/safecracker.pack";
uint32_t counter = 0;
uint32_t counting() { return counter++; }

// A knob on its own Wi-Fi with the game on its card, and the people at its table.
struct Table : Knob {
  int rowan = 0, hazel = 0, pip = 0;  // Their phones, in seats 0, 1 and 2.
  safecracker::Game safe;             // The safe the module has made: its kind and its combination.
  int at = 0;                         // The number at the top of the dial.

  Table() : Knob(fallen_back, {{pack_path, make_pack({{"title", bytes_of("Safecracker\n")}, {"players", bytes_of("2-12\n")}, {"game.wasm", module}})}}) {}

  void three() { rowan = player("Rowan"), hazel = player("Hazel"), pip = player("Pip"); }
  // From the navigator into the game.
  void play() {
    assert(navigator.page() == Page::game);
    for (int taps = 0; taps < 4 && board->serving != pack_path; ++taps) board->tap(180, 180);
    assert(board->serving == pack_path);
  }
  void tap() { board->tap(180, 300); }
  // The safe the module makes from the board's next random numbers.
  void expect() {
    counter = board->next_random;
    safe.begin(3, 0, counting);
  }
  // The knob is spun, and whoever it stops at finds the name in this seat and taps.
  void spin(int seat) {
    board->turn(1);
    board->advance(3600);
    board->turn(seat);
    expect();
    tap();
    at = 0;
  }
  // A passed knob is taken by holding the glass until its ring is full (engine/passing.h).
  void take() {
    hold();
    board->advance(700);
  }
  // The go-ahead, which with no marshal is a tap on the knob. It makes the next safe.
  void go() {
    expect();
    tap();
    at = 0;  // A new safe's dial starts at nought.
  }

  // Turns the dial this way to a number, a step at a time. How many of the steps clicked.
  int dial(int number, int way) {
    const int far = ((number - at) * way % numbers + numbers) % numbers, steps = far ? far : numbers;
    const size_t before = board->clicks.size();
    for (int step = 0; step < steps; ++step) board->turn(way);
    at = number;
    return static_cast<int>(board->clicks.size() - before);
  }
  // Dials the whole combination and tries the handle.
  void crack() {
    for (int wheel = 0; wheel < safecracker::wheels; ++wheel) dial(safe.combination[wheel], safecracker::Dial::way(wheel));
    tap();
  }
  // A whole turn at the dial with nothing found, and the knob taken by the next person.
  void idle() {
    tap();
    board->advance(turn_ms);
  }

  bool said(const std::string &sentence) const { return board->logged.back() == sentence; }
  // What the game last told a phone.
  const std::string &game(int phone) {
    static const std::string nothing;
    const auto &sent = board->sent[phone];
    const auto found = std::find_if(sent.rbegin(), sent.rend(), [](const std::string &message) { return message.rfind("{\"game\"", 0) == 0; });
    return found == sent.rend() ? nothing : *found;
  }
  bool told(int phone, const std::string &part) { return game(phone).find(part) != std::string::npos; }
  // How many things the game has told a phone.
  size_t tellings(int phone) {
    const auto &sent = board->sent[phone];
    return std::count_if(sent.begin(), sent.end(), [](const std::string &message) { return message.rfind("{\"game\"", 0) == 0; });
  }
  // The last of the engine's leaderboards a phone was sent.
  std::string scores(int phone) {
    const auto &sent = board->sent[phone];
    const auto found = std::find_if(sent.rbegin(), sent.rend(), [](const std::string &message) { return message.rfind("{\"leaderboard\"", 0) == 0; });
    return found == sent.rend() ? "" : *found;
  }
};

void the_table_spins_and_a_hold_leaves_before_a_game() {
  Table knob;
  knob.three();
  knob.play();
  assert(knob.told(knob.rowan, "\"phase\":\"spin\""));
  knob.fits_the_round_screen();
  knob.spin(1);
  assert(knob.said("A game begins with 3 at the table, and Hazel has the knob"));
  assert(knob.told(knob.pip, R"("phase":"ready","solo":false,"safe":1,"safes":3,"holder":1,"turn":1,"turns":9)"));
  knob.fits_the_round_screen();

  Table leaving;
  leaving.three();
  leaving.play();
  leaving.board->abandon();
  assert(leaving.board->serving == "console.pack");
}

void a_safe_clicks_as_its_kind_does() {
  for (const uint32_t seed : {2u, 3u}) {
    Table knob;
    knob.three();
    knob.play();
    // The spin, with the board's numbers set before the safe is made from them.
    knob.board->turn(1), knob.board->advance(3600);
    knob.board->next_random = seed;
    knob.expect();
    knob.tap();

    // Nothing is felt until their time starts.
    size_t clicks = knob.board->clicks.size();
    knob.board->turn(3);
    assert(knob.board->clicks.size() == clicks);
    knob.tap();
    assert(knob.told(knob.rowan, "\"phase\":\"cracking\"") && knob.said("Rowan is at the dial, on turn 1 of safe 1"));
    knob.fits_the_round_screen();

    // A noisy safe clicks at every number but the wheel's, and a quiet one only there.
    const int first = knob.safe.combination[0], steps = first ? first : numbers;
    assert(knob.dial(first, 1) == (knob.safe.quiet ? 1 : steps - 1));
    // The first of a game's clicks are the weakest.
    assert(knob.board->clicks.back() == Click::tick);
  }
}

void the_loot_is_shared() {
  Table knob;
  knob.three();
  knob.play();
  knob.spin(0);
  knob.tap();

  // A wrong handle says so on the dial alone.
  size_t told = knob.tellings(knob.hazel);
  knob.tap();
  assert(knob.said("Rowan tried the handle, and the safe stayed locked") && knob.tellings(knob.hazel) == told);

  // Open: the choice is on the dial, and nobody is told. A tap straight after is the handle's.
  knob.crack();
  assert(knob.said("Rowan opened the safe") && knob.tellings(knob.hazel) == told);
  knob.fits_the_round_screen();
  knob.board->tap(108, 214);
  assert(knob.said("Rowan opened the safe"));
  knob.board->advance(700);
  knob.board->tap(108, 214);
  assert(knob.said("Rowan shared the loot") && knob.told(knob.hazel, "\"phase\":\"opened\"") && knob.told(knob.hazel, "\"opener\":0"));
  assert(knob.scores(knob.pip).find(R"("name":"Rowan","points":20)") != std::string::npos);
  knob.fits_the_round_screen();

  // The go-ahead makes the next safe, and the knob goes on to Hazel.
  knob.go();
  assert(knob.told(knob.rowan, R"("phase":"passing","solo":false,"safe":2,"safes":3,"holder":1)"));
  knob.take();
  assert(knob.told(knob.rowan, "\"phase\":\"ready\""));
}

void the_loot_is_pocketed_and_the_thief_is_named() {
  Table knob;
  knob.three();
  knob.play();
  knob.spin(0);
  knob.tap();
  knob.crack();

  // Rowan twists to Pocket and taps. Not a click, and not a word to anyone.
  const size_t told = knob.tellings(knob.hazel), clicks = knob.board->clicks.size();
  knob.board->turn(1);
  knob.board->advance(700);
  knob.tap();
  assert(knob.said("Rowan pocketed the loot"));
  assert(knob.tellings(knob.hazel) == told && knob.tellings(knob.pip) == told && knob.board->clicks.size() == clicks);
  knob.fits_the_round_screen();

  // Their turn runs out as any other does, and the knob goes to Hazel.
  knob.board->advance(turn_ms);
  assert(knob.told(knob.hazel, R"("phase":"passing","solo":false,"safe":1,"safes":3,"holder":1,"turn":2,"turns":9)"));
  knob.take();

  // Hazel opens it and finds it empty. The table names Rowan, with two taps.
  knob.tap();
  knob.crack();
  assert(knob.said("Hazel opened the safe and found it empty") && knob.told(knob.pip, "\"phase\":\"accusing\"") && knob.told(knob.pip, "\"found\":true"));
  assert(knob.board->clicks.back() == Click::buzz);
  knob.fits_the_round_screen();
  knob.board->turn(1), knob.board->turn(-1);
  knob.tap();
  assert(knob.told(knob.pip, "\"phase\":\"accusing\""));
  knob.tap();
  assert(knob.said("The table named Rowan, who had the loot"));
  assert(knob.told(knob.pip, R"("thief":0,"accused":0,"caught":true)"));
  assert(knob.scores(knob.pip).find(R"("name":"Hazel","points":10)") != std::string::npos);
  knob.fits_the_round_screen();

  // Before the verdict, no phone was ever told who had it.
  for (const auto &[phone, sent] : knob.board->sent)
    for (const std::string &message : sent)
      assert(message.find("thief") == std::string::npos || message.find("\"phase\":\"verdict\"") != std::string::npos);
}

void a_thief_who_is_not_named_keeps_the_lot() {
  Table knob;
  knob.three();
  knob.play();
  knob.spin(0);
  knob.tap();
  knob.crack();
  knob.board->turn(1), knob.board->advance(700), knob.tap();
  knob.board->advance(turn_ms);

  // Once more round the table and the alarm goes, sooner than the nine turns planned.
  for (int turn = 0; turn < 3; ++turn) knob.take(), knob.idle();
  assert(knob.said("The alarm went, and the loot has gone") && knob.told(knob.pip, "\"found\":false"));
  knob.board->turn(1);
  knob.tap(), knob.tap();
  assert(knob.said("The table named Hazel. Rowan had it") && knob.told(knob.pip, R"("thief":0,"accused":1,"caught":false)"));
  assert(knob.scores(knob.pip).find(R"("name":"Rowan","points":40)") != std::string::npos);
  knob.fits_the_round_screen();
}

void the_alarm_and_a_whole_game() {
  Table knob;
  knob.three();
  knob.play();
  knob.spin(0);

  // Nine turns with nothing found: the clicks grow stronger, and then the alarm.
  for (int turn = 0; turn < 9; ++turn) {
    if (turn) knob.take();
    knob.tap();
    if (!knob.safe.quiet || knob.safe.combination[0] != (knob.at + 1) % numbers) {
      knob.board->turn(1), knob.at = (knob.at + 1) % numbers;
      if (!knob.safe.quiet) assert(knob.board->clicks.back() == (turn < 3 ? Click::tick : turn < 6 ? Click::firm : Click::tap));
    }
    knob.board->advance(turn_ms);
  }
  assert(knob.said("The alarm went with the loot still inside") && knob.told(knob.rowan, "\"phase\":\"alarm\""));
  knob.fits_the_round_screen();

  // Two more safes, each shared, and the game is over with the engine's scores.
  for (int safe = 1; safe < safecracker::safes; ++safe) {
    knob.go();
    knob.take(), knob.tap();
    knob.crack();
    knob.board->advance(700), knob.board->tap(108, 214);
    assert(knob.told(knob.rowan, "\"phase\":\"opened\""));
  }
  knob.tap();
  const auto &logged = knob.board->logged;
  assert(std::find(logged.begin(), logged.end(), "Every safe has been played") != logged.end() && knob.told(knob.rowan, "\"phase\":\"over\""));
  assert(knob.scores(knob.rowan).find("\"final\":true") != std::string::npos);
  knob.fits_the_round_screen();

  // A tap plays again, from the spin. After a game, a hold leaves for the knob's menu.
  knob.tap();
  assert(knob.told(knob.rowan, "\"phase\":\"spin\""));
  knob.spin(2);
  for (int turn = 0; turn < 9; ++turn) {
    if (turn) knob.take();
    knob.idle();
  }
  for (int safe = 1; safe < safecracker::safes; ++safe) {
    knob.tap();
    for (int turn = 0; turn < 9; ++turn) knob.take(), knob.idle();
  }
  knob.tap();
  assert(knob.told(knob.rowan, "\"phase\":\"over\""));
  knob.board->abandon();
  assert(knob.board->serving == "console.pack");
}

void one_person_alone() {
  // With nobody at the table the game begins as it starts, so the safe is worked out first.
  Table knob;
  counter = knob.board->next_random, knob.safe.begin(0, 0, counting);
  knob.play();
  assert(knob.said("One person plays alone"));
  knob.fits_the_round_screen();

  // Nobody to pass it to, and nobody to share with or to steal from.
  knob.idle();
  knob.tap();
  knob.crack();
  assert(knob.said("The Knob shared the loot"));
  knob.fits_the_round_screen();
}

}  // namespace

int main(int count, char **arguments) {
  assert(count == 2);
  module = file_bytes(std::string(arguments[1]) + "/safecracker.wasm");
  assert(!module.empty());

  the_table_spins_and_a_hold_leaves_before_a_game();
  a_safe_clicks_as_its_kind_does();
  the_loot_is_shared();
  the_loot_is_pocketed_and_the_thief_is_named();
  a_thief_who_is_not_named_keeps_the_lot();
  the_alarm_and_a_whole_game();
  one_person_alone();
}
