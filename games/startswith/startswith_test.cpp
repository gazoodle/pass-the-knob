// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Starts With… played as the knob plays it: the real module (main.cpp) in a pack with the real
// questions, started from the navigator on the fake board, with three phones and a big screen.
// The rules have their own test (game_test.cpp). This one is about the sides, the knob going
// to whoever spins, the dial, the clock, who is told which answers and when, the menu, the
// scores and what is kept on the card. Prints nothing and exits 0 when it passes. tools/test
// runs it from the repository's root, with the folder the module was built into.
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
constexpr uint64_t whirl_ms = 2000, count_ms = 3000, writing_ms = 180000;  // As game.h and main.cpp have them.

struct Knob {
  FakeBoard board;
  Navigator navigator;
  std::unique_ptr<Engine> engine;
  int rowan = 0, hazel = 0, ash = 0;  // Their phones, in seats 0, 1 and 2.
  int screen = 0;                     // A big screen.

  // The game is open, with nobody in a side. `card` is what a game before left on the card.
  explicit Knob(std::map<std::string, std::vector<uint8_t>> card = {}, bool questions = true, bool teams = true) {
    board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
    for (auto &[path, bytes] : card) board.files[path] = std::move(bytes);
    std::map<std::string, std::vector<uint8_t>> files{{"title", bytes_of("Starts With...\n")}, {"players", bytes_of("0-12\n")}, {"game.wasm", module}};
    if (questions) files["questions"] = file_bytes("games/startswith/questions");
    board.files["games/startswith.pack"] = make_pack(files);
    engine = std::make_unique<Engine>(board, navigator);
    if (teams) {
      rowan = join("Rowan"), hazel = join("Hazel"), ash = join("Ash");
      board.say(rowan, "marshal");
      board.tap(180, 180);
    }
    screen = board.connect();
    board.say(screen, "display");
    assert(navigator.page() == Page::game);
    board.tap(180, 180);
    assert(board.serving == "games/startswith.pack");
  }
  int join(const std::string &name) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, "join " + name);
    return phone;
  }
  bool logged(const std::string &sentence) const { return std::find(board.logged.begin(), board.logged.end(), sentence) != board.logged.end(); }
  bool said(const std::string &sentence) const { return board.logged.back() == sentence; }
  // The last thing a phone was told by the game, or about the scores.
  const std::string &last(int phone, const std::string &kind) {
    static const std::string nothing;
    const auto &sent = board.sent[phone];
    const auto found = std::find_if(sent.rbegin(), sent.rend(), [&](const std::string &message) { return message.rfind("{\"" + kind + "\"", 0) == 0; });
    return found == sent.rend() ? nothing : *found;
  }
  bool told(int phone, const std::string &part) { return last(phone, "game").find(part) != std::string::npos; }
  bool phase(const std::string &name) { return told(ash, "\"phase\":\"" + name + "\""); }
  // What follows a name in what the phone was last told, up to the next comma or bracket.
  std::string value(int phone, const std::string &name) {
    const std::string &all = last(phone, "game");
    const size_t at = all.find("\"" + name + "\":");
    if (at == std::string::npos) return "";
    const size_t from = at + name.size() + 3;
    return all.substr(from, all.find_first_of(",}", from) - from);
  }

  // What the game waits for a go-ahead to do, from what Rowan's phone was last told of the
  // table. Nothing if it waits for none.
  std::string awaited() {
    static const std::string key = "\"gate\":{\"what\":\"";
    const std::string &table = last(rowan, "table");
    const size_t at = table.find(key);
    return at == std::string::npos ? "" : table.substr(at + key.size(), table.find('"', at + key.size()) - at - key.size());
  }
  // What moves the game on: the go-ahead, from Rowan, the marshal, with the others ready,
  // where the game waits for one, and a tap on the knob where it does not.
  // A passed knob is taken by holding the glass until its ring is full (engine/passing.h).
  void tap() {
    if (told(ash, "\"passing\":true")) return board.touch(Gesture::hold, {180, 180}, {180, 180}), board.advance(700);
    if (awaited().empty()) return board.tap(180, 180);
    board.say(hazel, "ready 1"), board.say(ash, "ready 1");
    board.say(rowan, "go");
  }
  void hold() { board.touch(Gesture::hold, {180, 180}, {180, 180}); }
  // From the sides, or a marked round, to the writing of the next: the knob is passed, whoever
  // has it says so and spins, and the letter is counted in. The round's letter.
  std::string spin() {
    tap(), tap();
    assert(phase("spin") && told(ash, "\"passing\":false"));
    board.turn(3);
    board.advance(whirl_ms + count_ms);
    assert(phase("writing"));
    return value(ash, "letter").substr(1, 1);
  }
  // Everyone says the answers to the question being marked look fine, so the knob may go on.
  void fine() {
    for (const int phone : {rowan, hazel, ash}) board.say(phone, "game fine " + value(ash, "question"));
  }
  // Everyone calls fine whatever is left of the marking, with nothing doubted.
  void mark_the_rest() {
    while (!phase("marked")) fine();
  }
};

void the_room_counts_fresh_answers() {
  Knob k({}, true, false);
  k.board.turn(1);
  k.board.advance(startswith::countdown_ms);
  assert(k.told(k.screen, R"("prompt":)"));
  k.tap();
  k.board.turn(-1);  // Duplicate.
  k.tap();
  k.board.turn(-1);
  k.board.turn(1);   // The room accepts the disputed answer.
  k.tap();
  k.board.advance(startswith::spoken_ms);
  assert(k.told(k.screen, R"("phase":"finished")") && k.told(k.screen, R"("total":2)"));
  k.tap();
  assert(k.told(k.screen, R"("phase":"spin")") && k.told(k.screen, R"("total":0)"));
  k.board.turn(-1);
  k.board.advance(startswith::countdown_ms);
  for (int i = 0; i < 12; ++i) k.tap();
  assert(k.told(k.screen, R"("phase":"finished")") && k.told(k.screen, R"("total":12)"));
  k.board.abandon();
  assert(k.board.serving == "console.pack");
}

void the_sides_and_the_length_are_chosen_on_the_phones() {
  Knob knob;
  assert(knob.told(knob.ash, R"({"phase":"sides","passing":false,"missing":false,"can_start":true,"rounds":8,"boxes":12,"round":0,"spinner":0,"sides":[0,0,0],"points":0})"));
  assert(knob.last(knob.screen, "game").find("\"points\"") == std::string::npos);

  // Anyone puts themselves in a side, and only the marshal puts anyone else in one.
  knob.board.say(knob.ash, "game side 2 1");
  knob.board.say(knob.ash, "game side 1 1");
  assert(knob.told(knob.hazel, R"("sides":[0,0,1])"));
  knob.board.say(knob.rowan, "game side 1 2");
  assert(knob.told(knob.hazel, R"("sides":[0,2,1])"));

  // The length is the marshal's as well, and so is the go-ahead that starts the game: a tap
  // on the knob gives none while the marshal is there. Given before Hazel and Ash are ready,
  // it nudges them, and given again it starts.
  knob.board.say(knob.hazel, "game length 0");
  knob.board.say(knob.hazel, "go");
  knob.board.tap(180, 180);
  assert(knob.told(knob.hazel, R"("rounds":8,"boxes":12)") && knob.phase("sides") && knob.awaited() == "Start the game");
  knob.board.say(knob.rowan, "game length 0");
  assert(knob.told(knob.hazel, R"("rounds":12,"boxes":18)"));
  knob.board.say(knob.rowan, "go");
  assert(knob.phase("sides"));
  knob.board.say(knob.rowan, "go");
  assert(knob.logged("A new long game for 3, starting on set 1") && knob.said("The knob is to go to Rowan"));
  assert(knob.phase("spin") && knob.told(knob.ash, "\"passing\":true"));

  // Once the game has begun its length is settled, and a side may still be changed.
  knob.board.say(knob.rowan, "game length 1");
  knob.board.say(knob.hazel, "game side 1 3");
  assert(knob.told(knob.ash, R"("rounds":12,"boxes":18)") && knob.told(knob.ash, R"("sides":[0,3,1])"));
}

void a_pack_with_no_questions_cannot_be_played() {
  Knob knob({}, false);
  assert(knob.logged("The pack has 0 questions and the game needs 216, so it can't be played"));
  knob.board.tap(180, 180);
  knob.board.say(knob.rowan, "go");
  assert(knob.phase("sides") && knob.told(knob.ash, "\"missing\":true") && knob.awaited().empty());
  knob.board.abandon();
  assert(knob.board.serving != "games/startswith.pack");
}

void a_round_is_spun_written_and_marked_on_the_dial() {
  Knob knob;

  // A tap starts the game, and the knob goes to the first to spin. A tap doesn't spin it.
  knob.tap();
  assert(knob.logged("A new short game for 3, starting on set 1") && knob.said("The knob is to go to Rowan"));
  knob.tap();
  assert(knob.said("Rowan has the knob") && knob.phase("spin") && knob.told(knob.ash, "\"passing\":false"));
  knob.tap();
  assert(knob.phase("spin"));

  // A twist does. Nobody is told the letter while the letters whirl, and each one is felt.
  const size_t clicks = knob.board.clicks.size();
  knob.board.turn(-2);
  assert(knob.phase("countdown") && knob.value(knob.ash, "letter").empty() && knob.told(knob.ash, R"("asks":["A boy's name","A country",)"));
  knob.board.advance(whirl_ms - 1);
  assert(knob.value(knob.ash, "letter").empty() && knob.board.clicks.size() > clicks + 10);
  knob.board.advance(1);
  const std::string letter = knob.value(knob.ash, "letter").substr(1, 1);
  assert(std::string("ABCDEFGHIJKLMNOPRSTW").find(letter) != std::string::npos);
  assert(knob.logged("Round 1 starts with " + letter + ", spun by Rowan"));
  knob.board.advance(count_ms - 1);
  knob.board.say(knob.rowan, "game answer 0 Too soon");
  assert(knob.phase("countdown"));
  knob.board.advance(1);
  assert(knob.phase("writing") && knob.told(knob.ash, R"("mine":["","","")"));
  // The time is the engine's to tell, to phones and big screens alike (engine/countdown.h).
  for (const int phone : {knob.ash, knob.screen}) assert(knob.last(phone, "countdown") == R"({"countdown":{"starts":0,"left":180000,"total":180000}})");

  // A phone is told its own boxes, with a hint where one is off the letter. Nobody else is
  // told what is in them, and the big screen only who has written against each question.
  knob.board.say(knob.rowan, "game answer 0  " + letter + "ob ");
  assert(knob.told(knob.rowan, "\"mine\":[\"" + letter + "ob\",\"\"") && knob.told(knob.rowan, "\"off\":[]"));
  knob.board.say(knob.rowan, "game answer 1 Zebra");
  assert(knob.told(knob.rowan, "\"off\":[1]"));
  knob.board.say(knob.hazel, "game answer 0 " + letter + "OB");
  knob.board.say(knob.ash, "game answer 0 " + letter + "ill");
  assert(knob.told(knob.screen, R"("who":[[0,1,2],[0],[],)"));
  for (const int phone : {knob.hazel, knob.ash, knob.screen}) assert(!knob.told(phone, "Zebra") && !knob.told(phone, letter + "ob\""));

  // The last ten seconds tick, and then the time is up. Every page is told the time each
  // second, and a page that loads part way is told what is left then, not what was left when
  // the game last spoke: a big screen loaded again showed 1:18 with 25 seconds to go
  // (2026-12-15).
  knob.board.advance(writing_ms - 10500);
  assert(knob.last(knob.hazel, "countdown") == R"({"countdown":{"starts":0,"left":11000,"total":180000}})");
  const int late = knob.board.connect();
  assert(knob.last(late, "countdown") == R"({"countdown":{"starts":0,"left":10500,"total":180000}})");
  knob.board.disconnect(late);
  const size_t before = knob.board.clicks.size();
  knob.board.advance(3000);
  assert(knob.board.clicks.size() == before + 3 && knob.phase("writing"));
  knob.board.advance(7500);
  assert(knob.logged("Round 1 was written, with 4 boxes filled") && knob.phase("marking"));
  // The time is now the wait to read the first question's answers.
  assert(knob.last(knob.ash, "countdown").find(R"("total":15000)") != std::string::npos);
  knob.board.say(knob.rowan, "game answer 2 Too late");
  assert(knob.told(knob.rowan, R"("mine":[")" + letter + R"(ob","Zebra","",)"));

  // Everyone, the big screen too, is told every answer to the first question and to no
  // other. Rowan's and Hazel's are the same but for their capitals, and are paired at once.
  const std::string rowans = "{\"who\":0,\"answer\":\"" + letter + "ob\",\"mark\":\"s\",\"group\":0}", hazels = "{\"who\":1,\"answer\":\"" + letter + "OB\",\"mark\":\"s\",\"group\":0}";
  const auto ashs = [&](const char *mark) { return "{\"who\":2,\"answer\":\"" + letter + "ill\",\"mark\":\"" + mark + "\",\"group\":2}"; };
  assert(knob.told(knob.screen, "\"question\":0,\"shown\":[" + rowans + "," + hazels + "," + ashs("v") + "],"));
  assert(!knob.told(knob.screen, "Zebra") && !knob.told(knob.hazel, "Zebra"));

  // Each phone is told what it may raise: Hazel may doubt either of the others, and may say
  // hers is the same as Ash's, but not as Rowan's, which it already is.
  assert(knob.told(knob.hazel, R"("can":[{"who":0,"doubt":true,"same":false},{"who":2,"doubt":true,"same":true}])"));

  // Hazel doubts Ash's answer, and the table votes on its phones, everyone but Ash, with
  // Hazel's vote against it already given. Until it is decided a tap goes nowhere on.
  knob.board.say(knob.hazel, "game challenge 1 2");  // Not for a question the knob is not on.
  assert(knob.value(knob.screen, "dispute").empty());
  const size_t clicked = knob.board.clicks.size();
  knob.board.say(knob.hazel, "game challenge 0 2");
  assert(knob.board.clicks.size() == clicked + 1);  // Whoever holds the knob is told to look.
  assert(knob.told(knob.screen, R"("dispute":{"same":false,"by":1,"about":2,"spotted":false,"votes":[0,-1,0],"voter":false,"queued":0})"));
  assert(knob.told(knob.rowan, R"("voter":true)") && knob.told(knob.ash, R"("voter":false)"));
  assert(knob.last(knob.ash, "countdown").find(R"("total":20000)") != std::string::npos);
  knob.board.say(knob.ash, "game vote 0 1");  // Not Ash's to vote on.
  knob.tap();
  assert(knob.told(knob.screen, "\"question\":0") && !knob.value(knob.screen, "dispute").empty());

  // Rowan allows it. One each, so it stands, and that is final: nobody may doubt it again.
  knob.board.say(knob.rowan, "game vote 0 1");
  assert(knob.value(knob.screen, "dispute").empty() && knob.told(knob.screen, ashs("v")));
  assert(knob.logged("Ash's \"" + letter + "ill\" is allowed, the table voted"));
  knob.board.say(knob.rowan, "game challenge 0 2");
  assert(knob.value(knob.screen, "dispute").empty() && knob.told(knob.rowan, R"("can":[{"who":1,"doubt":true,"same":false},{"who":2,"doubt":false,"same":true}])"));

  // A tap does nothing until there has been time to read, or everyone has said the answers
  // look fine. Those who have are told to everyone.
  knob.tap();
  assert(knob.told(knob.screen, "\"question\":0"));
  knob.board.say(knob.rowan, "game fine 0");
  assert(knob.told(knob.screen, R"("fine":[0])"));
  knob.fine();

  // A point is a player's once the question has been passed, and only they are told.
  knob.tap();
  assert(knob.told(knob.ash, "\"points\":1") && knob.told(knob.rowan, "\"points\":0") && knob.last(knob.screen, "game").find("\"points\"") == std::string::npos);
  assert(knob.told(knob.screen, R"("question":1,"shown":[{"who":0,"answer":"Zebra","mark":"v","group":0}],)") && knob.told(knob.rowan, R"("marks":"swwwwwwwwwww")"));
  knob.mark_the_rest();
  assert(knob.told(knob.rowan, R"("points":1)") && knob.told(knob.rowan, R"("marks":"svnnnnnnnnnn")") && knob.told(knob.ash, R"("marks":"vnnnnnnnnnnn")"));

  // Nobody has been shown a leaderboard, and the knob goes on to Hazel for the next spin.
  assert(knob.last(knob.rowan, "leaderboard").find("\"board\":[]") != std::string::npos);
  knob.tap();
  assert(knob.said("The knob is to go to Hazel") && knob.phase("spin"));
  knob.tap();
  knob.board.turn(1);
  assert(knob.phase("countdown") && knob.told(knob.ash, R"("round":2)") && knob.told(knob.ash, R"("asks":["A girl's name",)"));
}

void owning_up_is_done_on_a_phone_and_the_table_votes() {
  Knob knob;
  knob.spin();
  knob.board.say(knob.rowan, "game answer 0 Tom");
  knob.board.say(knob.hazel, "game answer 0 Thomas");
  knob.board.say(knob.ash, "game answer 0 Dan");
  knob.board.advance(writing_ms);

  // Rowan says his "Tom" is the same as Hazel's "Thomas", and Ash, the only other, agrees.
  knob.board.say(knob.rowan, "game same 0 1");
  assert(knob.told(knob.screen, R"("dispute":{"same":true,"by":0,"about":1,"spotted":false,"votes":[0,0,0],)"));
  knob.board.say(knob.ash, "game vote 0 1");
  assert(knob.told(knob.screen, R"({"who":0,"answer":"Tom","mark":"s","group":0},{"who":1,"answer":"Thomas","mark":"s","group":0})"));
  assert(knob.logged("Rowan's \"Tom\" is the same as Hazel's \"Thomas\", the table voted"));

  // Ash says the same of his "Dan" for mischief, and Hazel will not have it.
  knob.board.say(knob.ash, "game same 0 0");
  knob.board.say(knob.hazel, "game vote 0 0");
  assert(knob.logged("Ash's \"Dan\" is not the same as Rowan's \"Tom\", the table voted") && knob.told(knob.screen, R"({"who":2,"answer":"Dan","mark":"v","group":2})"));

  // "Dan" is the only point.
  knob.fine();
  assert(knob.phase("marked") && knob.told(knob.rowan, "\"points\":0") && knob.told(knob.hazel, "\"points\":0") && knob.told(knob.ash, "\"points\":1"));
  // Everyone, the big screen too, is told what each got in the round.
  assert(knob.told(knob.screen, R"("round_points":[0,0,1])") && knob.told(knob.rowan, R"("round_points":[0,0,1])"));
}

// Where not everyone says the answers look fine, the marshal moves the table on from their
// phone once there has been time to read them, and no tap on the knob does.
void the_marshal_moves_on_a_table_that_has_not_said_fine() {
  Knob knob;
  knob.spin();
  knob.board.say(knob.ash, "game answer 0 Ant");
  knob.board.say(knob.ash, "game answer 1 Asp");
  knob.board.advance(startswith::writing_ms);
  assert(knob.phase("marking") && knob.awaited().empty());

  knob.board.tap(180, 180);
  knob.board.advance(startswith::review_ms);
  assert(knob.told(knob.screen, "\"question\":0") && knob.awaited() == "Next question");

  knob.board.tap(180, 180);  // Rowan, the marshal, has a page open, so the knob gives nothing.
  assert(knob.told(knob.screen, "\"question\":0"));
  knob.board.say(knob.rowan, "go");
  assert(knob.told(knob.screen, "\"question\":1") && knob.awaited().empty());
}

void a_hold_opens_the_menu_and_the_scores_come_at_the_end() {
  Knob knob;
  knob.board.say(knob.rowan, "game side 0 1");
  knob.board.say(knob.rowan, "game side 1 1");
  knob.spin();
  knob.board.say(knob.ash, "game answer 0 Ant");
  knob.board.say(knob.ash, "game answer 1 Asp");
  knob.board.say(knob.hazel, "game answer 0 Ape");

  // A hold ends nothing. It opens the menu, where a second hold or "Carry on" shuts it.
  knob.hold();
  assert(knob.phase("writing") && knob.board.serving == "games/startswith.pack");
  knob.hold();
  knob.hold(), knob.tap();
  assert(knob.phase("writing"));

  // The second line ends the round, with what has been written.
  knob.hold();
  knob.board.turn(1);
  knob.tap();
  assert(knob.phase("marking"));
  knob.mark_the_rest();

  // A menu left open while the clock ends the writing is shut, so its last line, which was
  // "Leave", is not looked for in a shorter list.
  {
    Knob late;
    late.spin();
    late.board.say(late.ash, "game answer 0 Ant");
    late.hold();
    late.board.turn(1), late.board.turn(1), late.board.turn(1);
    late.board.advance(startswith::writing_ms);
    assert(late.phase("marking"));
    late.tap();
    assert(late.board.serving == "games/startswith.pack" && !late.logged("The game was ended in round 1"));
  }

  // Once the writing is over that line is gone, and the second ends the game. Only now is
  // anyone shown the scores: everyone's points, each side's average, and the medals.
  knob.hold();
  knob.board.turn(1);
  knob.tap();
  assert(knob.logged("The game was ended in round 1") && knob.phase("finished"));
  assert(knob.told(knob.screen, R"("scores":[0,1,2],"side_scores":[{"side":1,"tenths":5}])"));
  assert(knob.last(knob.rowan, "leaderboard").find(R"("board":[{"who":2,"name":"Ash","points":2},{"who":1,"name":"Hazel","points":1},{"who":0,"name":"Rowan","points":0}],"final":true)") != std::string::npos);

  // The next game starts on the next set of questions, here and on a knob started later.
  assert(knob.board.files.at("state/startswith/set") == std::vector<uint8_t>{1});
  knob.tap();
  assert(knob.phase("sides") && knob.told(knob.ash, R"("sides":[1,1,0])"));
  knob.tap();
  assert(knob.logged("A new short game for 3, starting on set 2"));
  Knob later({{"state/startswith/set", {11}}});
  later.tap();
  assert(later.logged("A new short game for 3, starting on set 12"));

  // The last line of the menu leaves for the knob's own pages.
  later.tap();
  later.hold();
  later.board.turn(1), later.board.turn(1);
  later.tap();
  assert(later.board.serving != "games/startswith.pack");
}

void someone_sits_down_while_a_round_is_written() {
  Knob knob;
  knob.spin();
  const int fern = knob.join("Fern");
  assert(knob.told(fern, R"("phase":"writing")") && knob.told(fern, R"("sides":[0,0,0,0])"));
  knob.board.say(fern, "game answer 3 Fig");
  assert(knob.told(fern, R"("mine":["","","","Fig",)") && knob.told(knob.screen, R"("who":[[],[],[],[3],)"));
}

}  // namespace

// A round started too soon is taken back by the marshal, until its writing is over.
void the_marshal_takes_a_round_back() {
  Knob knob;
  // From the spin, with the knob on its way: back to the sides.
  knob.tap();
  assert(knob.phase("spin") && knob.awaited().empty());
  knob.board.say(knob.hazel, "back");
  assert(knob.phase("spin"));
  knob.board.say(knob.rowan, "back");
  assert(knob.said("The marshal took the game back a step") && knob.phase("sides") && knob.awaited() == "Start the game");

  // From the writing, with an answer in: back to the sides, and the answer is lost. Ash, who
  // sat down in the round, is still in the game.
  const std::string letter = knob.spin();
  knob.board.say(knob.rowan, "game answer 0 " + letter + "ob");
  const int elm = knob.join("Elm");
  knob.board.say(knob.rowan, "back");
  assert(knob.phase("sides") && knob.told(elm, R"("sides":[0,0,0,0])"));
  knob.board.advance(writing_ms + 10000);
  assert(knob.phase("sides"));

  // A round whose writing is over stays written.
  knob.board.say(elm, "ready 1");
  knob.spin();
  knob.board.advance(writing_ms);
  assert(!knob.phase("writing") && !knob.phase("sides"));
  knob.board.say(knob.rowan, "back");
  assert(knob.said("The marshal asked for a step back, and the game can't go back from here") && !knob.phase("sides"));
}

int main(int count, char **arguments) {
  assert(count == 2);
  module = file_bytes(std::string(arguments[1]) + "/startswith.wasm");
  assert(!module.empty());

  the_room_counts_fresh_answers();
  the_sides_and_the_length_are_chosen_on_the_phones();
  a_pack_with_no_questions_cannot_be_played();
  a_round_is_spun_written_and_marked_on_the_dial();
  owning_up_is_done_on_a_phone_and_the_table_votes();
  the_marshal_moves_on_a_table_that_has_not_said_fine();
  a_hold_opens_the_menu_and_the_scores_come_at_the_end();
  someone_sits_down_while_a_round_is_written();
  the_marshal_takes_a_round_back();
}
