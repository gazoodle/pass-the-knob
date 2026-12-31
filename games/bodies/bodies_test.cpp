// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Heads, Bodies and Legs played as the knob plays it: the real module (main.cpp) in a pack,
// started from the navigator on the fake board, with phones and a big screen. The rules have
// their own test (game_test.cpp). This one is about who is told which drawing and when, the
// clock on a part, the wall, the vote and the scores. Prints nothing and exits 0 when it
// passes. tools/test runs it with the folder the module was built into.
#include "../../engine/test_knob.h"

using namespace engine;

namespace {

std::vector<uint8_t> module;
const std::string pack_path = "games/bodies.pack";

struct Table : Knob {
  std::vector<int> phones;  // Rowan, the marshal, then Hazel and Pip.
  int tv = -1;

  Table() : Knob(fallen_back, {{pack_path, make_pack({{"title", bytes_of("Heads, Bodies and Legs\n")}, {"players", bytes_of("2-12\n")}, {"game.wasm", module}})}}) {}

  void sit(int people) {
    static const char *const names[] = {"Rowan", "Hazel", "Pip"};
    for (int each = 0; each < people; ++each) phones.push_back(player(names[each]));
    make_marshal(phones[0]);
    tv = board->connect();
    board->say(tv, "display");
    assert(navigator.page() == Page::game);
    for (int taps = 0; taps < 4 && board->serving != pack_path; ++taps) board->tap(180, 180);
    assert(board->serving == pack_path);
  }
  // Everyone says they are ready, and the marshal gives the go-ahead.
  void go() {
    for (const int phone : phones) board->say(phone, "ready 1");
    board->say(phones[0], "go");
  }
  void say(int who, const std::string &words) { board->say(phones[who], "game " + words); }

  const std::string &game(int phone) {
    static const std::string nothing;
    const auto &sent = board->sent[phone];
    const auto found = std::find_if(sent.rbegin(), sent.rend(), [](const std::string &message) { return message.rfind("{\"game\"", 0) == 0; });
    return found == sent.rend() ? nothing : *found;
  }
  bool told(int phone, const std::string &part) { return game(phone).find(part) != std::string::npos; }
  // In anything it was sent, such as the scores, which are a message of the engine's.
  bool heard(int phone, const std::string &part) {
    const auto &sent = board->sent[phone];
    return std::any_of(sent.begin(), sent.end(), [&](const std::string &message) { return message.find(part) != std::string::npos; });
  }
  bool all_told(const std::string &part) {
    return told(tv, part) && std::all_of(phones.begin(), phones.end(), [&](int phone) { return told(phone, part); });
  }
  // Everyone draws the part that is out: seat N's is a line in ink N, which says whose it is.
  void draw_part() {
    board->advance(3000);
    for (size_t who = 0; who < phones.size(); ++who) say(who, "draw " + std::to_string(who) + "AAAAYF");
  }
};

void a_round_for_three() {
  Table knob;
  knob.sit(3);
  assert(knob.all_told(R"("phase":"lobby")"));
  knob.fits_the_round_screen();

  // A doodle is on the wall for two minutes.
  knob.say(2, "post 6AAA");
  assert(knob.told(knob.tv, R"("wall":[{"seat":2,"sketch":"6AAA"}])"));
  knob.board->advance(119000);
  assert(knob.told(knob.tv, "6AAA"));
  knob.board->advance(1000);
  assert(knob.told(knob.tv, R"("wall":[])"));

  // A Get Ready, in which nothing drawn is taken, and then the head.
  knob.go();
  assert(knob.all_told(R"("phase":"ready")") && !knob.told(knob.phones[0], R"("draw":)"));
  knob.say(0, "draw 0AAA");
  assert(knob.told(knob.phones[0], R"("phase":"ready")"));
  knob.board->advance(3000);
  assert(knob.all_told(R"("phase":"drawing")") && knob.told(knob.phones[1], R"("part":0,"in":[],"draw":true)") && !knob.told(knob.tv, R"("draw":)"));
  knob.fits_the_round_screen();

  // What isn't a sketch is refused. Whoever has drawn waits, with the wall, and may doodle.
  knob.say(1, "draw \"}");
  assert(knob.told(knob.phones[1], R"("draw":true)"));
  knob.say(1, "draw 1AAAAYF");
  assert(knob.told(knob.phones[1], R"("in":[1],"wall":[])") && !knob.told(knob.phones[1], R"("draw":)") && !knob.told(knob.phones[0], "wall"));
  knob.say(1, "post 3AAA.EAAAAA");
  assert(knob.told(knob.phones[1], R"("wall":[{"seat":1,"sketch":"3AAA.EAAAAA"}])") && knob.told(knob.tv, R"("sketch":"3AAA.EAAAAA")"));
  knob.say(1, "post 4AAA");  // Too soon after the last.
  assert(!knob.told(knob.tv, "4AAA"));
  knob.fits_the_round_screen();
  // Only the marshal wipes it.
  knob.say(1, "wipe");
  assert(knob.told(knob.tv, "3AAA"));
  knob.say(2, "draw 2AAAAYF");
  knob.say(2, "post 5AAA");
  knob.say(0, "wipe");
  assert(knob.told(knob.phones[2], R"("wall":[])") && !knob.told(knob.tv, "3AAA"));
  knob.say(0, "draw 0AAAAYF");

  // The papers have moved one place round: each is shown the part above its own.
  knob.board->advance(3000);
  assert(knob.told(knob.phones[0], R"("part":1,"in":[],"draw":true,"above":"2AAAAYF")"));
  assert(knob.told(knob.phones[1], R"("above":"0AAAAYF")") && knob.told(knob.phones[2], R"("above":"1AAAAYF")") && !knob.told(knob.tv, "above"));
  for (int who = 0; who < 3; ++who) knob.say(who, "draw " + std::to_string(who) + "AAAAYF");
  knob.draw_part();

  // Each creature comes out a part at a time, and the next waits for the go-ahead.
  assert(knob.all_told(R"("phase":"reveal")") && knob.all_told(R"("of":3,"unrolled":false,"creature":{"id":100,"number":1,"by":[0,1,2],"parts":["0AAAAYF"]})"));
  knob.fits_the_round_screen();
  knob.go();
  assert(knob.all_told(R"("number":1)"));
  knob.board->advance(2500);
  knob.board->advance(2500);
  assert(knob.all_told(R"("unrolled":true,"creature":{"id":100,"number":1,"by":[0,1,2],"parts":["0AAAAYF","1AAAAYF","2AAAAYF"]})"));
  knob.fits_the_round_screen();
  for (int paper = 1; paper < 3; ++paper) {
    knob.go();
    assert(knob.all_told("\"number\":" + std::to_string(paper + 1)));
    knob.board->advance(2500), knob.board->advance(2500);
  }
  knob.go();

  // The vote: not for the one you started, and it is counted when everyone has voted.
  assert(knob.all_told(R"("phase":"voting")") && knob.told(knob.phones[1], R"("voted":[],"own":1)") && !knob.told(knob.tv, "own"));
  knob.fits_the_round_screen();
  knob.say(1, "vote 1");
  assert(knob.told(knob.tv, R"("voted":[])"));
  knob.say(1, "vote 2");
  assert(knob.told(knob.phones[1], R"("voted":[1],"mine":2)") && !knob.told(knob.phones[0], "mine"));
  knob.fits_the_round_screen();
  knob.say(0, "vote 2");
  knob.say(2, "vote 0");
  assert(knob.all_told(R"("phase":"result")") && knob.all_told(R"("winners":[2],"best":{"id":102,"number":3,"by":[2,0,1])"));
  assert(knob.told(knob.phones[0], R"("end":true)") && !knob.told(knob.phones[1], "end") && !knob.told(knob.tv, "wall"));
  assert(knob.heard(knob.tv, R"("who":2,"name":"Pip","points":1)"));
  assert(knob.logged("The best was started by Pip"));
  knob.fits_the_round_screen();

  // Another round keeps the points, and then the marshal ends it.
  knob.go();
  assert(knob.all_told(R"("phase":"ready","round":2)"));
  knob.say(1, "end");
  knob.draw_part(), knob.draw_part(), knob.draw_part();
  for (int paper = 0; paper < 3; ++paper) knob.board->advance(2500), knob.board->advance(2500), knob.go();
  knob.go();  // The votes are counted with none in: the go-ahead isn't offered, so nothing happens.
  assert(knob.all_told(R"("phase":"voting")"));
  knob.say(0, "vote 1");
  knob.go();
  assert(knob.all_told(R"("phase":"result")"));
  knob.say(0, "end");
  assert(knob.all_told(R"("phase":"over")") && knob.heard(knob.tv, R"("final":true)"));
  knob.fits_the_round_screen();
}

void time_runs_out_on_a_part() {
  Table knob;
  knob.sit(2);
  knob.go();
  knob.board->advance(3000);
  knob.say(0, "draw 0AAAAYF");

  // When the time is up, a phone that owes its part is told to send what it has.
  knob.board->advance(120000);
  assert(knob.told(knob.phones[1], R"("draw":true,"hurry":true)"));
  knob.say(1, "draw 1AAA");
  assert(knob.all_told(R"("phase":"ready")"));

  // And one that sends nothing has left a blank.
  knob.board->advance(3000);
  knob.board->advance(120000);
  knob.board->advance(2500);
  assert(knob.all_told(R"("phase":"ready")") && knob.logged("Time ran out on the body with 0 of 2 in"));
  knob.draw_part();
  assert(knob.all_told(R"("parts":["0AAAAYF"])"));
  knob.board->advance(2500);
  assert(knob.all_told(R"("parts":["0AAAAYF",""])"));
}

}  // namespace

int main(int count, char **arguments) {
  assert(count == 2);
  module = file_bytes(std::string(arguments[1]) + "/bodies.wasm");
  a_round_for_three();
  time_runs_out_on_a_part();
}
