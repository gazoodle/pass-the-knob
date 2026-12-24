// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Pub Quiz played as the knob plays it: the real module (main.cpp) in a pack with the real
// questions, started from the navigator on the fake board, with three teams' phones and a big
// screen. The rules have their own test (game_test.cpp). This one is about who is a team, who
// is told what and when, the quizmaster's taps and rulings on the dial, the knob going round,
// the scores and what is kept on the card. Prints nothing and exits 0 when it passes.
// tools/test runs it from the repository's root, with the folder the module and the pack's
// questions were built into.
#undef NDEBUG
#include <algorithm>
#include <cassert>
#include <set>
#include "../../engine/engine.h"
#include "../../engine/fake_board.h"
#include "../../engine/navigator.h"
#include "../../engine/test_pack.h"

using namespace engine;
using Page = Navigator::Page;

namespace {

std::map<std::string, std::vector<uint8_t>> pack;  // The game's pack, file by file.
std::string every_question;                         // The questions' files, one after another.
constexpr uint64_t huddle_ms = 60000, clue_ms = 45000;  // As game.h has them.

// Text as the game writes it into what it tells a phone.
std::string quoted(const std::string &text) {
  std::string out = "\"";
  for (const char letter : text) out += letter == '"' || letter == '\\' ? std::string("\\") + letter : std::string(1, letter);
  return out + "\"";
}

struct Knob {
  FakeBoard board;
  Navigator navigator;
  std::unique_ptr<Engine> engine;
  int rowan = 0, hazel = 0, ash = 0;  // The teams' phones, in seats 0, 1 and 2.
  int screen = 0;                     // A big screen.

  explicit Knob(bool questions = true, bool teams = true) {
    board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
    board.files["games/pubquiz.pack"] = make_pack(questions ? pack : std::map<std::string, std::vector<uint8_t>>{{"title", pack["title"]}, {"game.wasm", pack["game.wasm"]}});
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
    assert(board.serving == "games/pubquiz.pack");
  }
  int join(const std::string &name) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, "join " + name);
    return phone;
  }
  bool logged(const std::string &sentence) const { return std::find(board.logged.begin(), board.logged.end(), sentence) != board.logged.end(); }
  // The last thing a phone was told by the game, or about the table or the scores.
  const std::string &last(int phone, const std::string &kind) {
    static const std::string nothing;
    const auto &sent = board.sent[phone];
    const auto found = std::find_if(sent.rbegin(), sent.rend(), [&](const std::string &message) { return message.rfind("{\"" + kind + "\"", 0) == 0; });
    return found == sent.rend() ? nothing : *found;
  }
  bool told(int phone, const std::string &part) { return last(phone, "game").find(part) != std::string::npos; }
  bool phase(const std::string &name) { return told(screen, "\"phase\":\"" + name + "\""); }
  // What follows a name in what a phone was last told, up to its closing quote or bracket.
  std::string value(int phone, const std::string &name) {
    const std::string &all = last(phone, "game");
    const size_t at = all.find("\"" + name + "\":");
    if (at == std::string::npos) return "";
    const size_t from = at + name.size() + 3;
    const char first = all[from];
    if (first != '"') return all.substr(from, all.find_first_of(first == '[' ? "]" : ",}", from) - from);
    // A string, as it was before it was written: a question may have a quotation in it.
    std::string text;
    for (size_t at = from + 1; at < all.size() && all[at] != '"'; ++at) text += all[at] == '\\' ? all[++at] : all[at];
    return text;
  }
  // The answer to the question being asked, from the pack's own files: it is kept straight
  // after the question.
  std::string right() {
    const std::string asked = value(screen, "question") + "\t";
    const size_t at = every_question.find(asked);
    assert(asked.size() > 1 && at != std::string::npos);
    const size_t from = at + asked.size();
    return every_question.substr(from, every_question.find('\t', from) - from);
  }
  void answer(int phone, const std::string &words) { board.say(phone, "game answer " + value(screen, "asked") + " " + words); }
  void stick(int phone) { board.say(phone, "game stick " + value(screen, "asked")); }
  void tap() { board.tap(180, 180); }
  // A passed knob is taken by holding the glass until its ring is full.
  void take() {
    assert(phase("passing"));
    board.touch(Gesture::hold, {180, 180}, {180, 180});
    board.advance(700);
    assert(phase("picking"));
  }

  // What the game waits for a go-ahead to do, from what Rowan's phone was last told of the
  // table. Nothing if it waits for none.
  std::string awaited() {
    static const std::string key = "\"gate\":{\"what\":\"";
    const std::string &table = last(rowan, "table");
    const size_t at = table.find(key);
    return at == std::string::npos ? "" : table.substr(at + key.size(), table.find('"', at + key.size()) - at - key.size());
  }
  // The go-ahead, from Rowan, the marshal, with the others ready.
  void go() {
    board.say(hazel, "ready 1"), board.say(ash, "ready 1");
    board.say(rowan, "go");
  }
  // On from an answer, which is the marshal's go-ahead: a tap on the knob gives nothing then.
  void on() {
    tap();
    assert(phase("reveal"));
    board.say(rowan, "go");
  }
  // A question that nobody answers: read out, and both of its times run to the clock. Then
  // on from its answer.
  void unanswered() {
    assert(phase("reading"));
    tap();
    board.advance(huddle_ms);
    assert(phase("clue"));
    board.advance(clue_ms);
    assert(phase("reveal") && told(screen, "\"got\":0") && !told(screen, "\"got\":1") && !told(screen, "\"got\":2"));
    on();
  }
  // A round nobody answers, from the knob on its way to the next quizmaster.
  void idle_round() {
    take();
    tap();
    for (int question = 0; question < 3; ++question) unanswered();
  }
};

void a_team_is_a_seat_and_a_spare_phone_sits_out() {
  Knob knob;
  assert(knob.told(knob.ash, R"({"phase":"lobby","missing":false,"length":1,"size":3,"teams":[0,1,2],"round":1,"rounds":3,"quizmaster":-1,"asked":0,"nth":0,"points":0})"));
  assert(knob.last(knob.screen, "game").find("\"points\"") == std::string::npos && knob.awaited() == "Start the quiz");

  // Anyone sits themselves out, and only the marshal sits another out. One team is no quiz.
  knob.board.say(knob.hazel, "game out 1 1");
  knob.board.say(knob.ash, "game out 0 1");
  assert(knob.told(knob.screen, R"("teams":[0,2])") && !knob.told(knob.hazel, "\"points\""));
  knob.board.say(knob.rowan, "game out 2 1");
  assert(knob.told(knob.screen, R"("teams":[0])") && knob.awaited().empty());
  knob.board.say(knob.rowan, "game out 2 0");
  knob.board.say(knob.rowan, "game out 2 7"), knob.board.say(knob.rowan, "game out 9 1");
  assert(knob.told(knob.screen, R"("teams":[0,2])") && knob.awaited() == "Start the quiz");

  // The length is the marshal's, on their phone, and so not the dial's.
  knob.board.turn(1);
  knob.board.say(knob.hazel, "game length 2");
  knob.board.say(knob.rowan, "game length 5");
  assert(knob.told(knob.ash, R"("length":1)"));
  knob.board.say(knob.rowan, "game length 2");
  assert(knob.told(knob.ash, R"("length":2,"size":3,"teams":[0,2],"round":1,"rounds":4)"));

  // The knob goes to the first team, and reacts to nothing until it is taken.
  knob.go();
  assert(knob.phase("passing") && knob.value(knob.screen, "quizmaster") == "0" && knob.logged("A new game for 2 teams, of 4 rounds"));
  knob.tap();
  knob.board.say(knob.hazel, "game out 1 0");  // Not once the game is on.
  assert(knob.phase("passing") && knob.told(knob.screen, R"("teams":[0,2])") && knob.awaited().empty());
  knob.take();
}

void a_question_is_read_out_answered_clued_and_marked() {
  Knob knob;
  knob.go();
  knob.take();
  const std::string offer = knob.value(knob.screen, "offer");
  const long all = std::count(pack["categories"].begin(), pack["categories"].end(), '\n');
  assert(all > 6 && std::count(offer.begin(), offer.end(), ',') >= all - 1);

  // The quizmaster picks with a twist and a tap. Nobody is shown the question while it is
  // read out, and no answer is taken.
  knob.board.turn(1), knob.board.turn(1);
  knob.tap();
  assert(knob.phase("reading") && knob.value(knob.screen, "asked") == "1" && knob.value(knob.screen, "nth") == "1");
  assert(offer.find(quoted(knob.value(knob.screen, "category"))) != std::string::npos);
  for (const int phone : {knob.rowan, knob.hazel, knob.ash, knob.screen}) assert(!knob.told(phone, "\"question\""));
  knob.board.say(knob.hazel, "game answer 1 Too soon");
  knob.tap();
  assert(knob.phase("huddle") && knob.told(knob.screen, R"("thinking":[0,1,2])"));
  assert(knob.last(knob.screen, "countdown").find(R"("left":60000,"total":60000)") != std::string::npos);
  const std::string right = knob.right();

  // The quizmaster's own team is right and Hazel's wrong. Everyone is told who is still
  // thinking, and nobody the answer or another team's.
  knob.answer(knob.rowan, right);
  knob.answer(knob.hazel, "Something else");
  knob.answer(knob.hazel, right);                              // An answer is given once.
  knob.board.say(knob.ash, "game answer 2 " + right);         // Said at another question.
  knob.answer(knob.ash, " ?! ");                              // Nothing written.
  assert(knob.told(knob.screen, R"("thinking":[2])") && knob.told(knob.rowan, "\"mine\":" + quoted(right) + ",\"second\":\"\",\"settled\":true"));
  assert(knob.told(knob.hazel, R"("mine":"Something else")") && knob.told(knob.ash, R"("mine":"","second":"","settled":false)"));
  const auto kept_quiet = [&] {
    for (const int phone : {knob.rowan, knob.hazel, knob.ash, knob.screen})
      assert(!knob.told(phone, "\"right\"") && !knob.told(phone, "\"marks\"") && (phone == knob.hazel || !knob.told(phone, "Something else")));
  };
  kept_quiet();

  // The time runs out, and the clue is for every team but the quizmaster's.
  knob.board.advance(huddle_ms - 1);
  assert(knob.phase("huddle"));
  knob.board.advance(1);
  assert(knob.phase("clue") && knob.told(knob.screen, R"("thinking":[1,2])") && knob.logged("The clue for question 1, whose answer is " + right));
  assert(knob.told(knob.rowan, R"("again":false)") && knob.told(knob.hazel, R"("settled":false,"again":true)"));
  assert(knob.last(knob.screen, "countdown").find(R"("left":45000,"total":45000)") != std::string::npos);
  knob.answer(knob.rowan, "Another go");
  knob.stick(knob.rowan);
  assert(knob.told(knob.rowan, R"("second":"")"));
  kept_quiet();

  // Hazel answers again and Ash sticks, which ends the time. Hazel's first answer was not
  // plainly right or wrong, so it is the quizmaster's to rule on: a tap says wrong.
  knob.answer(knob.hazel, right);
  knob.tap();  // The quizmaster's taps do nothing while the teams answer.
  assert(knob.phase("clue") && knob.told(knob.screen, R"("thinking":[2])"));
  knob.stick(knob.ash);
  assert(knob.phase("marking") && knob.last(knob.screen, "countdown") == R"({"countdown":null})");
  kept_quiet();
  // A tap alone marks nothing: Right or Wrong is chosen with a twist first.
  knob.tap();
  assert(knob.phase("marking"));
  knob.board.turn(-1);
  knob.tap();
  assert(knob.phase("reveal") && knob.told(knob.screen, "\"right\":" + quoted(right)));
  assert(knob.told(knob.ash, "\"marks\":[{\"who\":0,\"first\":" + quoted(right) + ",\"second\":\"\",\"got\":2},{\"who\":1,\"first\":\"Something else\",\"second\":" + quoted(right) +
                                 ",\"got\":1},{\"who\":2,\"first\":\"\",\"second\":\"\",\"got\":0}]"));
  assert(knob.told(knob.rowan, R"("points":2)") && knob.told(knob.hazel, R"("points":1)") && knob.told(knob.ash, R"("points":0)"));
  assert(knob.last(knob.screen, "leaderboard").find(R"("final":false)") != std::string::npos && knob.last(knob.screen, "leaderboard").find(R"({"who":0,"name":"Rowan","points":2})") != std::string::npos);
  assert(knob.logged("Question 1: the answer was " + right + ", and 2 of 3 teams got it"));

  // The marshal's go-ahead goes on to the round's next question, which the quizmaster reads out.
  knob.on();
  assert(knob.phase("reading") && knob.value(knob.screen, "asked") == "2" && knob.value(knob.screen, "nth") == "2");
}

void the_quizmaster_allows_a_near_miss_and_the_knob_goes_round() {
  Knob knob;
  knob.go();
  knob.take();
  knob.tap(), knob.tap();
  const std::string right = knob.right();

  // Hazel's answer is nearly right. Every team has answered, so the time ends, and the clue
  // is given for Hazel's sake. The quizmaster then allows the answer with a twist and a tap.
  knob.answer(knob.rowan, "  " + right + "!");
  knob.answer(knob.hazel, right + " ish");
  knob.answer(knob.ash, right);
  assert(knob.phase("clue"));
  knob.stick(knob.hazel), knob.stick(knob.ash);
  assert(knob.phase("marking"));
  knob.board.turn(1);
  knob.tap();
  assert(knob.phase("reveal") && knob.told(knob.screen, "\"got\":2},{\"who\":1,\"first\":" + quoted(right + " ish") + ",\"second\":\"\",\"got\":2},{\"who\":2"));
  assert(knob.told(knob.hazel, R"("points":2)"));

  // While the answer shows, the marshal overrules a mark from their phone, and nobody else may.
  knob.board.say(knob.hazel, "game rule 1 0");
  assert(knob.told(knob.hazel, R"("points":2)"));
  knob.board.say(knob.rowan, "game rule 1 3");
  assert(knob.told(knob.hazel, R"("points":2)"));
  knob.board.say(knob.rowan, "game rule 1 1");
  assert(knob.told(knob.hazel, R"("points":1)") && knob.logged("Rowan overruled the mark for Hazel: 1 points"));
  knob.board.say(knob.rowan, "game rule 1 2");
  assert(knob.told(knob.hazel, R"("points":2)"));
  knob.on();

  // After the round's three questions the knob goes to the next team, and so on round.
  knob.unanswered(), knob.unanswered();
  assert(knob.phase("passing") && knob.value(knob.screen, "quizmaster") == "1" && knob.value(knob.screen, "round") == "2");
  knob.idle_round();
  assert(knob.phase("passing") && knob.value(knob.screen, "quizmaster") == "2");
  knob.idle_round();
  assert(knob.phase("finished") && knob.awaited() == "Rematch" && knob.logged("The game is over, with 9 asked"));
  assert(knob.last(knob.screen, "leaderboard").find(R"("final":true)") != std::string::npos);

  // A rematch is the same teams with no points, and the knob goes on round to the next.
  knob.board.say(knob.rowan, "go");
  assert(knob.phase("passing") && knob.value(knob.screen, "quizmaster") == "0" && knob.told(knob.hazel, R"("points":0)") && knob.logged("A rematch for 3 teams, of 3 rounds"));
  assert(knob.last(knob.screen, "leaderboard").find(R"("board":[])") != std::string::npos);
  knob.take();
}

// A hold the game has no use for asks whether to stop it (the engine's), and the long hold
// that the same finger becomes answers nothing.
void a_hold_part_way_asks_whether_to_stop() {
  Knob knob;
  knob.go();
  knob.take();
  knob.tap();
  assert(knob.phase("reading"));
  const Frame question = *knob.board.frame;
  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  const Frame asked = *knob.board.frame;
  assert(asked != question);
  knob.board.touch(Gesture::long_hold, {180, 180}, {180, 180});
  assert(*knob.board.frame == asked);
  knob.board.touch(Gesture::released, {180, 180}, {180, 180});
  knob.tap();  // "Carry on" is what a tap alone does.
  assert(*knob.board.frame == question && knob.phase("reading"));

  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  knob.board.touch(Gesture::released, {180, 180}, {180, 180});
  knob.board.turn(1), knob.board.turn(1), knob.board.tap(180, 196);  // The menu's "Abandon game", and then its "Sure?".
  knob.board.tap(180, 196);
  assert(knob.board.serving == "console.pack");
}

void a_game_can_be_ended_between_questions_and_a_latecomer_waits_for_the_next() {
  Knob knob;
  knob.go();
  knob.take();
  // Before a question has been asked the dial's list stops at its last category.
  for (int twist = 0; twist < 40; ++twist) knob.board.turn(1);
  knob.board.say(knob.rowan, "game end");
  knob.tap();
  assert(knob.phase("reading"));

  // Someone who sits down part way is nobody's team.
  const int fern = knob.join("Fern");
  assert(knob.told(fern, R"("teams":[0,1,2])") && !knob.told(fern, "\"points\""));

  // Only the marshal ends it from a phone, and not while a question is on.
  knob.board.say(knob.rowan, "game end");
  knob.tap();
  knob.board.say(knob.rowan, "game end");
  knob.answer(knob.rowan, knob.right());
  knob.board.advance(huddle_ms + clue_ms);
  assert(knob.phase("reveal"));
  knob.board.say(knob.hazel, "game end");
  assert(knob.phase("reveal"));
  knob.board.say(knob.rowan, "game end");
  assert(knob.phase("finished") && knob.logged("The marshal ended the game, with 1 asked") && knob.told(knob.rowan, R"("points":2)"));
  assert(knob.last(knob.screen, "leaderboard").find(R"("final":true)") != std::string::npos);

  // Between games Fern's phone becomes a team. In the rematch the quizmaster ends the game
  // from the dial, where that comes after the last category.
  knob.board.say(fern, "game out 3 0");
  assert(knob.told(knob.screen, R"("teams":[0,1,2,3])"));
  knob.board.say(knob.rowan, "go");
  assert(knob.phase("passing") && knob.value(knob.screen, "quizmaster") == "1" && knob.value(knob.screen, "rounds") == "4");
  knob.idle_round();
  knob.take();
  for (int twist = 0; twist < 40; ++twist) knob.board.turn(1);
  knob.tap();
  assert(knob.phase("finished") && knob.logged("The quizmaster ended the game, with 3 asked"));
}

void no_question_comes_twice_and_what_was_asked_is_kept() {
  // None of the pack's questions needs answers to choose from.
  assert(every_question.find(" of these ") == std::string::npos);

  Knob knob;
  knob.go();
  std::set<std::string> asked;
  for (int round = 0; round < 3; ++round) {
    knob.take();
    knob.tap();
    for (int question = 0; question < 3; ++question) {
      knob.tap();
      asked.insert(knob.value(knob.screen, "question"));
      knob.board.advance(huddle_ms + clue_ms);
      knob.on();
    }
  }
  assert(asked.size() == 9 && knob.phase("finished"));

  // Each category's deck is on the card, with three dealt for each round it was picked for.
  int dealt = 0;
  for (const auto &[path, bytes] : knob.board.files)
    if (path.find("state/pubquiz/deck-") == 0) dealt += bytes[2];
  assert(dealt == 9);
  // And so is which nine they were, by Trivia's numbers, where Trivia and Christmas Cracker
  // find them (asked.h).
  int marked = 0;
  for (const auto &[path, bytes] : knob.board.files)
    if (path.find("state/shared/shared-q-") == 0)
      for (const uint8_t byte : bytes) marked += __builtin_popcount(byte);
  assert(marked == 9);
}

// The quizmaster's pick is undone with a swipe to the right until the question has been read
// out (engine/back.h), and nothing was dealt from the category undone.
void the_quizmasters_pick_is_undone_with_a_swipe_to_the_right() {
  Knob knob;
  knob.go();
  knob.take();
  const auto dealt = [&] {
    int all = 0;
    for (const auto &[path, bytes] : knob.board.files)
      if (path.find("state/pubquiz/deck-") == 0) all += bytes[2];
    return all;
  };
  knob.tap();
  assert(knob.phase("reading") && dealt() == 3);
  knob.board.touch(Gesture::east, {120, 180}, {240, 180});
  assert(knob.phase("picking") && dealt() == 0 && knob.value(knob.screen, "asked") == "0");
  knob.tap();
  knob.tap();
  assert(knob.phase("huddle"));
  knob.board.touch(Gesture::east, {120, 180}, {240, 180});
  assert(knob.phase("huddle") && dealt() == 3);
}

void six_spoken_questions() {
  Knob k(true, false);
  assert(k.phase("picking"));
  k.board.turn(1);
  k.tap();
  for (int index = 0; index < 6; ++index) {
    assert(k.phase("reading") && !k.told(k.screen, R"("right":)"));
    k.tap();
    k.tap();
    assert(k.phase("reveal") && k.told(k.screen, R"("right":)"));
    k.board.turn(index % 2 ? 1 : -1);
    k.tap();
  }
  assert(k.phase("finished") && k.told(k.screen, R"("total":3)"));
  k.tap();
  assert(k.phase("picking") && k.told(k.screen, R"("total":0)"));
}

void a_pack_with_no_questions_says_so() {
  Knob knob(false);
  assert(knob.told(knob.ash, R"("missing":true)") && knob.awaited().empty());
  assert(knob.logged("The pack has no questions, so the game can't be played"));
}

}  // namespace

int main(int count, char **arguments) {
  assert(count == 2);
  const std::string built = arguments[1];
  pack = {{"title", bytes_of("Pub Quiz\n")}, {"players", bytes_of("0-12\n")}, {"game.wasm", file_bytes(built + "/pubquiz.wasm")}, {"categories", file_bytes(built + "/pubquiz/categories")}};
  assert(!pack["game.wasm"].empty() && !pack["categories"].empty());
  const std::string categories(pack["categories"].begin(), pack["categories"].end());
  for (size_t at = 0; at < categories.size(); at = categories.find('\n', at) + 1) {
    const std::string name = "q-" + categories.substr(at, categories.find('\t', at) - at);
    pack[name] = file_bytes(built + "/pubquiz/" + name);
    assert(!pack[name].empty());
    every_question.append(pack[name].begin(), pack[name].end());
    pack["n" + name.substr(1)] = file_bytes(built + "/pubquiz/n" + name.substr(1));
    assert(pack["n" + name.substr(1)].size() == 2 + pack[name].size() / 256 * 2);
  }

  a_team_is_a_seat_and_a_spare_phone_sits_out();
  a_question_is_read_out_answered_clued_and_marked();
  the_quizmaster_allows_a_near_miss_and_the_knob_goes_round();
  a_hold_part_way_asks_whether_to_stop();
  a_game_can_be_ended_between_questions_and_a_latecomer_waits_for_the_next();
  no_question_comes_twice_and_what_was_asked_is_kept();
  the_quizmasters_pick_is_undone_with_a_swipe_to_the_right();
  six_spoken_questions();
  a_pack_with_no_questions_says_so();
}
