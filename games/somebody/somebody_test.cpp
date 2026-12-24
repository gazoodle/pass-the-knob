// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Well, Somebody Did played as the knob plays it: the real module (main.cpp) in a pack with a
// few questions, started from the navigator on the fake board, with three or four phones. The
// rules have their own test (game_test.cpp). This one is about who is told what, and above all
// that nobody is told anyone else's answer, the go-ahead between questions, closing and
// skipping, and leaving. Prints nothing and exits 0 when it passes. tools/test runs it with the
// folder the module was built into.
#include "../../engine/test_knob.h"

using namespace engine;

namespace {

std::vector<uint8_t> module;
const std::string pack_path = "games/somebody.pack";

std::vector<uint8_t> pack(const std::string &questions) {
  return make_pack({{"title", bytes_of("Well, Somebody Did\n")}, {"players", bytes_of("3-12\n")}, {"game.wasm", module}, {"questions", bytes_of(questions)}});
}

struct Table : Knob {
  std::vector<int> phones;  // Rowan, the marshal, then Hazel, Pip and Ash.

  explicit Table(const std::string &questions = "cried at an advert\ngot in the wrong car\nre-gifted a present\n")
      : Knob(fallen_back, {{pack_path, pack(questions)}}) {}

  void sit(int people) {
    static const char *const names[] = {"Rowan", "Hazel", "Pip", "Ash"};
    for (int each = 0; each < people; ++each) phones.push_back(player(names[each]));
    make_marshal(phones[0]);
  }
  void play() {
    assert(navigator.page() == Page::game);
    for (int taps = 0; taps < 4 && board->serving != pack_path; ++taps) board->tap(180, 180);
    assert(board->serving == pack_path);
  }
  void tap() { board->tap(180, 180); }
  void go() { board->say(phones[0], "go"); }

  const std::string &game(int phone) {
    static const std::string nothing;
    const auto &sent = board->sent[phone];
    const auto found = std::find_if(sent.rbegin(), sent.rend(), [](const std::string &message) { return message.rfind("{\"game\"", 0) == 0; });
    return found == sent.rend() ? nothing : *found;
  }
  bool told(int phone, const std::string &part) { return game(phone).find(part) != std::string::npos; }
  std::string value(int phone, const std::string &name) {
    const std::string &all = game(phone);
    const size_t at = all.find("\"" + name + "\":");
    if (at == std::string::npos) return "";
    const size_t from = at + name.size() + 3;
    return all.substr(from, all.find_first_of(",}", from) - from);
  }
  // Each phone in turn answers: those in `yes` say yes, and the rest no.
  void answer(const std::vector<bool> &yes) {
    for (size_t each = 0; each < yes.size(); ++each) board->say(phones[each], yes[each] ? "game yes" : "game no");
  }
};

void it_waits_for_three() {
  Table knob;
  knob.sit(2);
  knob.play();
  assert(knob.told(knob.phones[1], R"("phase":"waiting")"));
  knob.go();
  assert(knob.told(knob.phones[1], R"("phase":"waiting")"));
  knob.fits_the_round_screen();

  // A third makes a table. With nothing begun, a hold leaves.
  knob.phones.push_back(knob.player("Ash"));
  assert(knob.told(knob.phones[1], R"("phase":"lobby")"));
  knob.fits_the_round_screen();
  knob.board->abandon();
  assert(knob.board->serving == "console.pack");
}

void nobody_is_told_anyone_elses_answer() {
  Table knob;
  knob.sit(3);
  const int tv = knob.board->connect();
  knob.board->say(tv, "display");
  knob.play();
  knob.go();
  assert(knob.told(tv, R"("phase":"asking","asked":0,"questions":8,"score":0,"most":16,"players":3)"));
  assert(knob.told(tv, R"("in":[])") && !knob.value(tv, "question").empty());
  knob.fits_the_round_screen();

  // Each phone is told its own answer, and every page who has answered.
  knob.board->say(knob.phones[1], "game yes");
  assert(knob.told(knob.phones[1], R"("in":[1],"mine":true)"));
  assert(knob.told(knob.phones[0], R"("in":[1])") && !knob.told(knob.phones[0], "mine") && !knob.told(tv, "mine"));
  knob.board->say(knob.phones[1], "game no");
  assert(knob.told(knob.phones[1], R"("mine":false)"));
  knob.board->say(knob.phones[0], "game yes");
  assert(!knob.told(knob.phones[2], "mine") && knob.told(knob.phones[2], R"("in":[0,1])"));
  knob.fits_the_round_screen();

  // The last answer closes it, and from then nobody is told even their own.
  const size_t lines = knob.board->logged.size();
  knob.board->say(knob.phones[2], "game yes");
  for (const int phone : {knob.phones[0], knob.phones[1], knob.phones[2], tv})
    assert(knob.told(phone, R"("phase":"guessing")") && knob.told(phone, R"("answered":3)") && !knob.told(phone, "mine") && !knob.told(phone, "yeses"));
  assert(knob.logged("3 answered, and the table is to guess how many said yes"));
  // The log never says who said what.
  for (size_t line = lines; line < knob.board->logged.size(); ++line)
    for (const char *name : {"Rowan", "Hazel", "Pip"}) assert(knob.board->logged[line].find(name) == std::string::npos);
  knob.fits_the_round_screen();

  // A phone can't answer once it has closed. The table sets its guess on the knob, which goes
  // no higher than those who answered.
  knob.board->say(knob.phones[0], "game no");
  knob.board->turn(9);
  knob.fits_the_round_screen();
  knob.tap();
  assert(knob.told(tv, R"("phase":"reveal","asked":1,"questions":8,"score":1,"most":16,"players":3)"));
  assert(knob.told(tv, R"("answered":3,"yeses":2,"guess":3,"points":1)"));
  assert(knob.logged("2 of 3 said yes, and the table said 3, for 1"));
  knob.fits_the_round_screen();

  // A hold in the middle of a round leaves nothing.
  knob.hold();
  assert(knob.board->serving == pack_path);
}

void a_tap_goes_on_without_whoever_has_not_answered() {
  Table knob;
  knob.sit(4);
  knob.play();
  knob.go();
  knob.answer({true, false});
  knob.tap();
  assert(knob.told(knob.phones[0], R"("phase":"asking")") && !knob.told(knob.phones[0], "closable"));
  knob.board->say(knob.phones[2], "game yes");
  assert(knob.told(knob.phones[0], R"("closable":true)"));
  knob.fits_the_round_screen();
  knob.tap();
  assert(knob.told(knob.phones[3], R"("phase":"guessing")") && knob.told(knob.phones[3], R"("answered":3)"));
}

void only_the_marshal_puts_a_question_aside() {
  Table knob;
  knob.sit(3);
  knob.play();
  knob.go();
  const std::string first = knob.value(knob.phones[1], "question");
  knob.answer({true});
  assert(knob.told(knob.phones[0], R"("skip":true)") && !knob.told(knob.phones[1], "skip"));

  knob.board->say(knob.phones[1], "game skip");
  assert(knob.value(knob.phones[1], "question") == first);
  knob.board->say(knob.phones[0], "game skip");
  assert(knob.value(knob.phones[1], "question") != first && knob.told(knob.phones[0], R"("in":[])"));
  assert(knob.logged("Rowan put the question aside") && knob.told(knob.phones[0], R"("asked":0)"));
}

void a_round_is_eight_questions_and_the_go_ahead_moves_it_on() {
  Table knob;
  knob.sit(3);
  knob.play();
  // With a marshal there, a tap on the knob gives no go-ahead.
  knob.tap();
  assert(knob.told(knob.phones[1], R"("phase":"lobby")"));
  knob.go();

  for (int question = 0; question < 8; ++question) {
    knob.answer({true, question % 2 == 0, false});
    knob.board->turn(question % 2 == 0 ? 2 : 1);
    knob.tap();
    assert(knob.told(knob.phones[1], R"("phase":"reveal")") && knob.told(knob.phones[1], R"("points":2)"));
    // A tap on the reveal is not the go-ahead: the marshal gives it.
    knob.tap();
    assert(knob.told(knob.phones[1], R"("phase":"reveal")"));
    knob.go();
  }
  assert(knob.told(knob.phones[1], R"("phase":"summary","asked":8,"questions":8,"score":16,"most":16)"));
  assert(knob.logged("The round is over: 16 out of 16"));
  knob.fits_the_round_screen();

  // Another round begins with whoever is at the table, and after a round a hold leaves.
  knob.go();
  assert(knob.told(knob.phones[1], R"("phase":"asking","asked":0)") && knob.told(knob.phones[1], R"("score":0)"));
  Table done;
  done.sit(3);
  done.play();
  done.go();
  for (int question = 0; question < 8; ++question) done.answer({false, false, false}), done.tap(), done.go();
  done.board->abandon();
  assert(done.board->serving == "console.pack");
}

void a_pack_with_no_questions_says_so() {
  Table knob("");
  knob.sit(3);
  knob.play();
  assert(knob.logged("The pack has no questions in it, so there is nothing to play"));
  knob.fits_the_round_screen();
  knob.board->abandon();
  assert(knob.board->serving == "console.pack");
}

// The longest question the pack takes, on every screen it is drawn on.
void the_longest_question_fits_the_glass() {
  Table knob("answered a quiz question aloud at the television, wrongly, with great confidence\n");
  knob.sit(3);
  knob.play();
  knob.go();
  knob.fits_the_round_screen();
  knob.answer({true, true, true});
  knob.board->turn(3);
  knob.tap();
  knob.fits_the_round_screen();
}

}  // namespace

int main(int count, char **arguments) {
  assert(count == 2);
  module = file_bytes(std::string(arguments[1]) + "/somebody.wasm");
  assert(!module.empty());

  it_waits_for_three();
  nobody_is_told_anyone_elses_answer();
  a_tap_goes_on_without_whoever_has_not_answered();
  only_the_marshal_puts_a_question_aside();
  a_round_is_eight_questions_and_the_go_ahead_moves_it_on();
  a_pack_with_no_questions_says_so();
  the_longest_question_fits_the_glass();
}
