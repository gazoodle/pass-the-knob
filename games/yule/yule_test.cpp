// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Would I Lie to Yule? played as the knob plays it: the real module (main.cpp) in a pack,
// started from the navigator on the fake board, with phones at the table. The rules have their
// own test (game_test.cpp). This one is about the knob, the tap, the table and what each phone
// is told. Prints nothing and exits 0 when it passes. tools/test runs it with the folder the
// module was built into.
#undef NDEBUG
#include <cassert>
#include "../../engine/engine.h"
#include "../../engine/fake_board.h"
#include "../../engine/navigator.h"
#include "../../engine/test_pack.h"
#include "questions.h"

using namespace engine;
using Page = Navigator::Page;

namespace {

std::vector<uint8_t> module;

struct Evening {
  FakeBoard board;
  Navigator navigator;
  std::unique_ptr<Engine> engine;

  Evening() {
    board.net = {false, "", "http://10.0.0.7", 0, true};
    board.files["games/yule.pack"] = make_pack({{"title", bytes_of("Would I Lie to Yule?\n")}, {"game.wasm", module}});
    engine = std::make_unique<Engine>(board, navigator);
  }

  int player(const std::string &name) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, "join " + name);
    return phone;
  }
  // Starts the game from the navigator's page for it.
  void play() {
    while (navigator.page() != Page::directory && navigator.page() != Page::game) board.turn(1);
    if (navigator.page() == Page::directory) board.tap(180, 180);
    board.tap(180, 180);
    assert(board.serving == "games/yule.pack");
  }
  // One tap is one step: the game takes no second tap within 700 ms.
  void tap() {
    board.advance(700);
    board.tap(180, 180);
  }
  // The last thing of this kind the phone was sent: "game" or "table".
  std::string last(int phone, const std::string &kind) {
    const auto &sent = board.sent.at(phone);
    for (auto message = sent.rbegin(); message != sent.rend(); ++message)
      if (message->rfind("{\"" + kind + "\":", 0) == 0) return *message;
    return "";
  }
  bool told(int phone, const std::string &part) { return last(phone, "game").find(part) != std::string::npos; }
  bool lit() const {  // Something is drawn on the game's black screen.
    return std::any_of(board.frame->begin(), board.frame->end(), [](uint16_t pixel) { return pixel != 0; });
  }
};

void an_evening_from_the_lobby_to_the_final_scores() {
  Evening evening;
  FakeBoard &board = evening.board;
  const int rowan = evening.player("Rowan"), hazel = evening.player("Hazel");
  evening.play();
  assert(evening.told(rowan, R"({"phase":"lobby"})") && evening.lit());

  // Two are not enough: a tap does nothing. The third arrives while the game is in its lobby.
  const size_t clicks = board.clicks.size();
  evening.tap();
  assert(board.clicks.size() == clicks);
  const int ash = evening.player("Ash");
  assert(evening.last(ash, "table").find(R"("page":"yule","count":3,"you":2,"name":"Ash","knob":"The Knob","marshal":-1,"asking":-1,"table":["Rowan","Hazel","Ash"])") != std::string::npos);

  // A tap opens the chooser and a tap deals the first question. The fake board's random
  // numbers count up, so the bluffer is seat 1 and the made-up story the third.
  evening.tap();
  evening.tap();
  const yule::Question &question = yule::questions[0];
  assert(evening.told(rowan, R"("role":"truthful")") && evening.told(rowan, R"("story":"")"));
  assert(evening.told(hazel, R"("role":"bluffer")") && evening.told(hazel, std::string("\"story\":\"") + question.lies[2] + "\""));
  assert(evening.told(ash, std::string("\"title\":\"") + question.title + "\",\"prompt\":\"" + question.prompt + "\""));
  assert(evening.told(ash, R"({"phase":"briefing","waiting":[0,1,2])"));
  assert(evening.told(ash, R"("players":3,"ready":false,"readies":0})"));
  // Everyone has eight seconds to read their part, which the engine counts for every page.
  assert(evening.last(ash, "countdown").find(R"("total":8000)") != std::string::npos);

  // Rowan is ready. Everyone sees the count, and only Rowan's own page says he is.
  board.say(rowan, "game ready");
  assert(evening.told(rowan, R"("ready":true,"readies":1})") && evening.told(ash, R"("ready":false,"readies":1})"));
  assert(evening.told(ash, R"("waiting":[1,2])"));

  // The quizmaster taps before everyone is ready: the two who aren't are nudged, and nothing starts.
  evening.tap();
  assert(evening.last(hazel, "table").find(R"("nudge":1,"nudger":"The quizmaster")") != std::string::npos);
  assert(evening.last(ash, "table").find(R"("nudge":1,"nudger":"The quizmaster")") != std::string::npos);
  assert(evening.last(rowan, "table").find(R"("nudge":0)") != std::string::npos && evening.told(ash, R"("phase":"briefing")"));

  // Hazel loses her page and comes back by name, on a new connection. She is the same player,
  // still the bluffer, and nobody new is at the table. This is the fault of 2026-12-11.
  board.disconnect(hazel);
  const int hazel_again = evening.player("hazel");
  assert(evening.told(hazel_again, R"("role":"bluffer")"));
  assert(evening.last(hazel_again, "table").find(R"("count":3,"you":1,"name":"Hazel")") != std::string::npos);

  // A second tap starts the stories anyway. One player is speaking, and knows it.
  evening.tap();
  assert(evening.told(rowan, R"("phase":"stories")") && evening.told(rowan, R"("turn":0)"));
  assert(evening.last(rowan, "countdown") == R"({"countdown":null})");
  const auto speaking = [&] {
    return evening.told(rowan, R"("speaking":true)") + evening.told(hazel_again, R"("speaking":true)") + evening.told(ash, R"("speaking":true)");
  };
  assert(speaking() == 1);

  // Fern arrives mid-round: she is at the table, and watches this one.
  const int fern = evening.player("Fern");
  assert(evening.told(fern, R"("role":"spectator")") && evening.told(fern, R"("players":3)"));

  // A tap for each speaker, and after the last a tap opens the vote.
  evening.tap();
  evening.tap();
  assert(evening.told(rowan, R"("turn":2)") && speaking() == 1 && evening.told(rowan, R"("phase":"stories")"));
  evening.tap();
  assert(evening.told(rowan, R"({"phase":"voting","waiting":[0,1,2])"));
  assert(evening.told(rowan, R"("votes":0,"voted":false,"suspects":[1,2]})"));

  // Rowan is right and Ash is wrong. A vote for yourself, or a second vote, is not taken.
  board.say(rowan, "game vote 0");
  board.say(rowan, "game vote 1");
  board.say(rowan, "game vote 2");
  board.say(ash, "game vote 0");
  board.say(hazel_again, "game vote 0");
  assert(evening.told(ash, R"("votes":3,"voted":true)") && evening.told(fern, R"("votes":3,"voted":false)"));

  // The reveal takes a turn and a tap.
  evening.tap();
  assert(evening.told(rowan, R"("phase":"voting")"));
  board.turn(1);
  evening.tap();
  assert(evening.told(rowan, R"({"phase":"reveal","culprit":1,"verdict":"right","fooled":1,"players":3})"));
  assert(evening.told(ash, R"("verdict":"wrong")") && evening.told(hazel_again, R"("verdict":"bluffer")") && evening.told(fern, R"("verdict":"none")"));
  // A big screen is told who caught the bluffer and who was fooled, by seat. A phone is not.
  const int screen = board.connect();
  board.say(screen, "display");
  assert(evening.told(screen, R"("caught":[0],"taken_in":[2])") && !evening.told(rowan, "caught"));
  // The scores are the engine's leaderboard, which every page is told.
  assert(evening.last(fern, "leaderboard").find(R"("board":[{"who":0,"name":"Rowan","points":1},{"who":1,"name":"Hazel","points":1},{"who":2,"name":"Ash","points":0},{"who":3,"name":"Fern","points":0}],"final":false)") != std::string::npos);

  // The leaderboard, then the chooser, which has stepped past the question already played.
  // One back from there is "Final scores", and a tap ends the game.
  evening.tap();
  board.turn(-1);
  evening.tap();
  assert(evening.told(rowan, R"({"phase":"finished"})") && evening.last(rowan, "leaderboard").find(R"("final":true)") != std::string::npos);

  // The game is over, so it takes nobody new, and a phone with no seat sees the final scores.
  const int late = evening.player("Late");
  assert(board.sent.at(late).back() == R"({"refused":true})");
  assert(evening.told(late, R"({"phase":"finished"})") && evening.last(late, "leaderboard").find(R"({"who":0,"name":"Rowan","points":1})") != std::string::npos);

  // A turn and a tap start a new game for the same table, and from its lobby a turn and a tap
  // leave for the knob's menu, where the phones follow.
  board.turn(1);
  evening.tap();
  assert(evening.told(rowan, R"({"phase":"lobby"})"));
  board.turn(1);
  evening.tap();
  assert(evening.navigator.page() == Page::game && board.serving == "console.pack");
  assert(evening.last(rowan, "table").find(R"({"table":{"page":"","count":4,"you":0)") == 0);
}

void the_knob_goes_back_after_a_slip() {
  Evening evening;
  FakeBoard &board = evening.board;
  const int rowan = evening.player("Rowan");
  evening.player("Hazel"), evening.player("Ash");
  evening.play();
  evening.tap();
  evening.tap();
  for (const int phone : {1, 2, 3}) board.say(phone, "game ready");
  evening.tap();
  evening.tap();
  assert(evening.told(rowan, R"("turn":1)"));

  // One turn of the knob is "go back", and a tap there goes to the speaker before.
  board.turn(1);
  evening.tap();
  assert(evening.told(rowan, R"("turn":0)"));
  // From the first speaker, back is the briefing, with everyone still ready.
  board.turn(1);
  evening.tap();
  assert(evening.told(rowan, R"("phase":"briefing")") && evening.told(rowan, R"("ready":true,"readies":3})"));

  // In the briefing a turn offers another question, which opens the chooser. Its last entry
  // is "Back", which a turn the other way reaches.
  board.turn(1);
  evening.tap();
  board.turn(-1);
  evening.tap();
  assert(evening.told(rowan, R"("phase":"briefing")"));

  // The screen was drawn for each of those, and never left blank.
  assert(evening.lit());
}

}  // namespace

int main(int count, char **arguments) {
  assert(count == 2);
  module = file_bytes(std::string(arguments[1]) + "/yule.wasm");
  assert(!module.empty());

  an_evening_from_the_lobby_to_the_final_scores();
  the_knob_goes_back_after_a_slip();
}
