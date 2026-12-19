// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Round the Houses played as the knob plays it: the real module (main.cpp) in a pack with a few words,
// started from the navigator on the fake board. Three have phones and the fourth was seated by
// the marshal, who may also sit them out, and then the three play each for themselves. The rules have their own test (game_test.cpp). This one is about choosing
// partners, the knob going from hand to hand, the dial, the clock, who is told the word, the
// scores and the words kept on the card. Prints nothing and exits 0 when it passes. tools/test
// runs it with the folder the module was built into.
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
const char *const easy[] = {"Cat", "Park", "Ball"};

std::vector<uint8_t> pack() {
  return make_pack({{"title", bytes_of("Round the Houses\n")}, {"players", bytes_of("0-12\n")}, {"game.wasm", module},
                    {"people", bytes_of("Ada\nBabbage\n")}, {"places", bytes_of("Rome\nOslo\n")}, {"things", bytes_of("Kettle\nLadder\n")},
                    {"easy-people", bytes_of("Cat\n")}, {"easy-places", bytes_of("Park\n")}, {"easy-things", bytes_of("Ball\n")}});
}

struct Knob {
  FakeBoard board;
  Navigator navigator;
  std::unique_ptr<Engine> engine;
  int rowan = 0, hazel = 0, ash = 0;  // Their phones, in seats 0, 1 and 2. Pip, in seat 3, has none.

  // The game is open, with nobody paired yet. `card` is what a game before left on the card.
  explicit Knob(std::map<std::string, std::vector<uint8_t>> card = {}) {
    board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
    for (auto &[path, bytes] : card) board.files[path] = std::move(bytes);
    board.files["games/describe.pack"] = pack();
    engine = std::make_unique<Engine>(board, navigator);
    rowan = join("Rowan"), hazel = join("Hazel"), ash = join("Ash");
    board.say(rowan, "marshal");  // Whoever holds the knob agrees that Rowan is the marshal.
    board.tap(180, 180);
    board.say(rowan, "seat Pip");
    assert(navigator.page() == Page::game);
    board.tap(180, 180);
    assert(board.serving == "games/describe.pack");
  }
  int join(const std::string &name) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, "join " + name);
    return phone;
  }
  bool logged(const std::string &sentence) const { return std::find(board.logged.begin(), board.logged.end(), sentence) != board.logged.end(); }
  bool said(const std::string &sentence) const { return board.logged.back() == sentence; }
  // The last thing a phone was told by the game, or about the scores or the time.
  const std::string &last(int phone, const std::string &kind) {
    static const std::string nothing;
    const auto &sent = board.sent[phone];
    const auto found = std::find_if(sent.rbegin(), sent.rend(), [&](const std::string &message) { return message.rfind("{\"" + kind + "\"", 0) == 0; });
    return found == sent.rend() ? nothing : *found;
  }
  const std::string &game(int phone) { return last(phone, "game"); }
  bool told(int phone, const std::string &part) { return game(phone).find(part) != std::string::npos; }
  std::string scores(int phone) { return last(phone, "leaderboard"); }
  // What follows a name in what the phone was last told, up to the next comma or bracket.
  std::string value(int phone, const std::string &name) {
    const std::string &all = game(phone);
    const size_t at = all.find("\"" + name + "\":");
    if (at == std::string::npos) return "";
    const size_t from = at + name.size() + 3;
    return all.substr(from, all.find_first_of(",}", from) - from);
  }

  // What the game waits for a go-ahead to do, from what Rowan's phone was last told of the
  // table. Nothing if it waits for none.
  std::string awaited() {
    static const std::string key = "\"gate\":{\"what\":\"";
    const auto &sent = board.sent[rowan];
    const auto last = std::find_if(sent.rbegin(), sent.rend(), [](const std::string &message) { return message.rfind("{\"table\"", 0) == 0; });
    const size_t at = last == sent.rend() ? std::string::npos : last->find(key);
    return at == std::string::npos ? "" : last->substr(at + key.size(), last->find('"', at + key.size()) - at - key.size());
  }
  // What moves the game on: the go-ahead, from Rowan, the marshal, with the others ready,
  // where the game waits for one, and a tap on the knob where it does not.
  // The describer's tap starts a turn's Get Ready, which is waited out here: the turn begins
  // when it is over.
  // Whether the knob is on its way to someone, by the log: it was sent and has not been taken.
  bool passing() const {
    for (auto line = board.logged.rbegin(); line != board.logged.rend(); ++line) {
      if (line->rfind("The knob is to go to ", 0) == 0) return true;
      if (line->find(" has the knob") != std::string::npos || *line == "The turn was taken back" || line->find("its medals are given") != std::string::npos) return false;
    }
    return false;
  }
  // A passed knob is taken by holding the glass until its ring is full.
  // A tap in a turn waits out the moment after a new word in which one counts for nothing.
  void tap() {
    if (passing()) {
      board.touch(Gesture::hold, {180, 180}, {180, 180});
      board.advance(700);
      return;
    }
    if (awaited().empty()) {
      if (told(rowan, "\"phase\":\"playing\"")) board.advance(700);
      board.tap(180, 180);
      const std::string time = last(ash, "countdown");
      if (time.find("\"ready\"") != std::string::npos && time.find("\"starts\":0") == std::string::npos) board.advance(5000);
      return;
    }
    board.say(hazel, "ready 1"), board.say(ash, "ready 1");
    board.say(rowan, "go");
  }
  // Rowan and Hazel choose each other, and Rowan, who was first, pairs Ash with Pip.
  void pair_up() {
    board.say(hazel, "game ask 0");
    board.say(rowan, "game ask 1");
    board.say(rowan, "game pair 2 3");
  }
  // From the pairing, or the end of a turn, to the start of the next: the knob is passed,
  // and whoever has it taps twice, to say so and to begin.
  void start_turn() {
    tap();
    tap();
    tap();
    assert(told(rowan, "\"phase\":\"playing\""));
  }
  void swipe() { board.touch(Gesture::west, {250, 180}, {100, 180}); }
};

void two_share_the_knob() {
  FakeBoard board;
  board.files["games/describe.pack"] = pack();
  Navigator navigator;
  Engine engine(board, navigator);
  const auto tap = [&] { board.tap(180, 180); };
  tap();
  assert(board.serving == "games/describe.pack");
  const int tv = board.connect();
  board.say(tv, "display");
  const auto state = [&]() {
    const auto &sent = board.sent[tv];
    const auto last = std::find_if(sent.rbegin(), sent.rend(), [](const auto &s) { return s.rfind("{\"game\"", 0) == 0; });
    assert(last != sent.rend());
    return *last;
  };
  for (int turn = 1; turn <= 2; ++turn) {
    board.advance(10000);
    assert(state().find(R"("phase":"ready","shared":true)") != std::string::npos);
    tap();
    board.advance(6000);
    const Frame clue = *board.frame;
    board.touch(Gesture::west, {250,180}, {100,180});
    assert(*board.frame != clue && state().find(R"("right":0)") != std::string::npos);
    board.advance(1000);
    tap();
    tap();
    assert(state().find(R"("right":1)") != std::string::npos);
    board.advance(58000);
    assert(state().find(R"("phase":"over")") != std::string::npos);
    assert(state().find("\"total\":" + std::to_string(turn)) != std::string::npos);
    if (turn == 1) tap();
  }
  for (const auto &message : board.sent[tv]) assert(message.find("\"word\"") == std::string::npos);
  board.touch(Gesture::hold, {180,180}, {180,180});
  assert(board.serving == "console.pack");
}

void people_choose_their_partners_and_the_first_pairs_the_rest() {
  Knob knob;
  assert(knob.logged("order: 6 words, 0 dealt before") && knob.logged("easy-order: 3 words, 0 dealt before"));
  // Four with no partners could play each for themselves.
  assert(knob.told(knob.ash, R"("phase":"pairing","partners":[-1,-1,-1,-1],"asked":[-1,-1,-1,-1],"pairs":[],"can_start":true)"));
  assert(knob.told(knob.ash, R"("solo":true,"in":[true,true,true,true])"));

  // One asking is seen by everyone, and is a pair when the other asks back.
  knob.board.say(knob.hazel, "game ask 0");
  assert(knob.told(knob.rowan, R"("asked":[-1,0,-1,-1])"));
  knob.board.say(knob.rowan, "game ask 1");
  assert(knob.told(knob.ash, R"("partners":[1,0,-1,-1],"asked":[-1,-1,-1,-1],"pairs":[{"one":0,"other":1,"points":0}],"can_start":true)"));

  // Only the marshal pairs others, which is how Pip, with no phone, gets a partner.
  // Until everyone has one, the game would be each for themselves.
  knob.board.say(knob.ash, "game pair 2 3");
  assert(knob.told(knob.ash, R"("partners":[1,0,-1,-1])") && knob.told(knob.ash, "\"solo\":true"));
  knob.board.say(knob.rowan, "game pair 2 3");
  assert(knob.told(knob.hazel, R"("pairs":[{"one":0,"other":1,"points":0},{"one":2,"other":3,"points":0}],"can_start":true)"));
  assert(knob.told(knob.hazel, R"("solo":false,"in":[true,true,true,true])"));

  // A pair is split by one of the two, or by the marshal, and by nobody else.
  knob.board.say(knob.ash, "game split 0");
  assert(knob.told(knob.hazel, "\"can_start\":true"));
  knob.board.say(knob.ash, "game split 2");
  assert(knob.told(knob.hazel, R"("partners":[1,0,-1,-1])"));
  knob.board.say(knob.rowan, "game split 1");
  assert(knob.told(knob.hazel, R"("partners":[-1,-1,-1,-1])"));
}

void with_an_odd_one_it_is_each_for_themselves_and_a_quizmaster_keeps_the_knob() {
  Knob knob;
  // Pip was seated by mistake. Anyone sits themselves out, and only the marshal sits another
  // out. That leaves three. Two of them could play, and one can't, so they come back.
  knob.board.say(knob.ash, "game out 3 1");
  assert(knob.told(knob.ash, R"("in":[true,true,true,true])"));
  knob.board.say(knob.rowan, "game out 3 1");
  knob.board.say(knob.hazel, "game out 1 1");
  assert(knob.told(knob.ash, R"("can_start":true)") && knob.told(knob.ash, R"("in":[true,false,true,false])"));
  knob.board.say(knob.ash, "game out 2 1");
  assert(knob.told(knob.ash, R"("can_start":false)"));
  knob.tap();
  assert(knob.told(knob.ash, "\"phase\":\"pairing\""));
  knob.board.say(knob.hazel, "game out 1 0"), knob.board.say(knob.ash, "game out 2 0");

  // Rowan is quizmaster first, and describes to Hazel and then to Ash without the knob moving.
  knob.tap();
  assert(knob.logged("A new game, each for themselves, with 3 playing") && knob.said("The knob is to go to Rowan"));
  assert(knob.told(knob.ash, R"("solo":true,"in":[true,true,true,false])"));
  knob.tap(), knob.tap();
  assert(knob.said("Rowan describes to Hazel"));
  for (int right = 0; right < 3; ++right) knob.tap();
  knob.board.advance(60000);
  assert(knob.said("Hazel got 3 in Rowan's turn"));
  knob.tap();
  assert(knob.told(knob.ash, R"("phase":"ready")") && knob.told(knob.ash, R"("round":1,"describer":0,"guesser":2)"));
  knob.tap();
  assert(knob.said("Rowan describes to Ash"));
  knob.tap();
  knob.board.advance(60000);

  // Each guesser has their own, and Rowan the average of the two. Then Hazel is quizmaster.
  assert(knob.scores(knob.ash).find(R"("board":[{"who":1,"name":"Hazel","points":3},{"who":0,"name":"Rowan","points":2},{"who":2,"name":"Ash","points":1}],"final":false)") != std::string::npos);
  // Rowan is the marshal, who could finish the game from a phone, so the knob goes straight
  // to Hazel, and her taking it is the next turn.
  assert(knob.said("The knob is to go to Hazel") && knob.told(knob.ash, R"("phase":"over")") && knob.told(knob.ash, "\"next\":1"));
  knob.tap();
  assert(knob.said("Hazel has the knob") && knob.told(knob.ash, R"("phase":"ready")") && knob.told(knob.ash, R"("round":2,"describer":1,"guesser":2)"));

  // The medals are each person's own.
  knob.tap();
  knob.board.advance(60000);
  knob.board.say(knob.rowan, "game finish");
  assert(knob.scores(knob.ash).find(R"("final":true,"evening":[{"who":1,"name":"Hazel","gold":1,"silver":0,"bronze":0},{"who":0,"name":"Rowan","gold":0,"silver":1,"bronze":0},{"who":2,"name":"Ash","gold":0,"silver":0,"bronze":1}])") != std::string::npos);
}

void two_play_each_for_themselves_and_the_room_sees_what_was_guessed() {
  Knob knob;
  knob.board.say(knob.rowan, "game out 2 1"), knob.board.say(knob.rowan, "game out 3 1");
  knob.tap();
  assert(knob.logged("A new game, each for themselves, with 2 playing") && knob.said("The knob is to go to Rowan"));
  knob.tap(), knob.tap();
  assert(knob.said("Rowan describes to Hazel") && knob.told(knob.hazel, "\"got\":[]"));

  // Ash is not in the turn, and so is told the word, and Hazel when she has guessed it.
  const std::string first = knob.value(knob.ash, "word");
  knob.tap();
  assert(knob.told(knob.hazel, "\"got\":[" + first + "]") && !knob.told(knob.hazel, "\"word\""));
  knob.board.advance(60000);

  // Only whoever guesses scores, or the two would always be level. Then it is Hazel's knob.
  assert(knob.scores(knob.ash).find(R"("board":[{"who":1,"name":"Hazel","points":1},{"who":0,"name":"Rowan","points":0}],"final":false)") != std::string::npos);
  assert(knob.said("The knob is to go to Hazel"));
  knob.tap();
  assert(knob.said("Hazel has the knob") && knob.told(knob.ash, R"("round":2,"describer":1,"guesser":0)"));
}

void the_knob_is_passed_and_a_turn_is_played_on_the_dial() {
  Knob knob;
  knob.pair_up();

  // The game starts with a tap, and the engine asks for the knob to go to the first describer.
  knob.tap();
  assert(knob.logged("A new game, with 2 pairs") && knob.said("The knob is to go to Rowan"));
  assert(knob.told(knob.hazel, R"("phase":"passing")") && knob.told(knob.hazel, R"("round":1,"describer":0,"guesser":1,"easier":false,"seconds":60)"));
  knob.tap();
  assert(knob.said("Rowan has the knob") && knob.told(knob.hazel, "\"phase\":\"ready\""));

  // The turn: Hazel, who guesses, is not told the word, and the others with a seat are.
  knob.tap();
  assert(knob.said("Rowan describes to Hazel"));
  assert(knob.told(knob.hazel, R"("adjudicator":-1,"right":0,"fouls":0,"skipped":0,"got":[]})"));
  // The time is the engine's to tell, to phones and big screens alike (engine/countdown.h).
  assert(knob.last(knob.ash, "countdown") == R"({"countdown":{"starts":0,"left":60000,"total":60000,"ready":5000},"go":true})");
  assert(knob.told(knob.rowan, "\"word\"") && !knob.told(knob.hazel, "\"word\"") && knob.told(knob.ash, "\"word\""));

  // A tap is a point, felt in the hand, but not one that comes at once after a new word,
  // which is a slip. A swipe skips a word, as often as is wanted, and it will come again.
  const size_t clicks = knob.board.clicks.size();
  knob.board.tap(180, 180);
  assert(knob.told(knob.ash, "\"right\":0") && knob.board.clicks.size() == clicks);
  knob.tap();
  assert(knob.told(knob.ash, "\"right\":1") && knob.board.clicks.size() == clicks + 1);
  const std::string skipped = knob.value(knob.ash, "word");
  knob.swipe();
  assert(knob.told(knob.ash, "\"right\":1,\"fouls\":0,\"skipped\":1") && knob.value(knob.ash, "word") != skipped && knob.board.clicks.size() == clicks + 2);
  knob.swipe();
  assert(knob.board.clicks.size() == clicks + 3);

  // The phones are told the time each second, and nothing else when nothing else has changed.
  // A hold on the glass doesn't end the turn or the game.
  const size_t told = knob.board.sent[knob.ash].size();
  knob.board.advance(300);
  assert(knob.last(knob.ash, "countdown") == R"({"countdown":{"starts":0,"left":59000,"total":60000,"ready":5000}})" && knob.board.sent[knob.ash].size() == told + 1);
  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  knob.board.turn(1);
  assert(knob.board.serving == "games/describe.pack" && knob.told(knob.ash, "\"phase\":\"playing\""));
  // The time running down is felt, twice a second in its last five seconds: at 5, 4.5, 4,
  // 3.5, 3 and 2.5 here. That is the engine's doing (engine/countdown.h).
  knob.board.advance(53500);
  const size_t before = knob.board.clicks.size();
  knob.board.advance(3000);
  assert(knob.board.clicks.size() == before + 6 && knob.board.clicks.back() == Click::tick && knob.last(knob.ash, "countdown") == R"({"countdown":{"starts":0,"left":3000,"total":60000,"ready":5000}})");

  // Time is up: the pair's point is the engine's leaderboard, nobody is told the word that
  // was showing, which will come again, and a tap after it scores nothing.
  knob.board.advance(2500);
  assert(knob.board.clicks.size() == before + 6 + 1 + 7 + 1 && knob.board.clicks.back() == Click::tap);  // At 2, four a second after it, and the end.
  assert(knob.logged("Rowan & Hazel got 1 in Rowan's turn") && knob.told(knob.ash, "\"phase\":\"over\"") && !knob.told(knob.ash, "\"word\""));
  assert(knob.last(knob.ash, "countdown") == R"({"countdown":null})");
  assert(knob.scores(knob.ash).find(R"("board":[{"who":0,"also":1,"name":"Rowan & Hazel","points":1},{"who":2,"also":3,"name":"Ash & Pip","points":0}],"final":false)") != std::string::npos);

  // The knob goes to the partner, and then to the next pair, where Pip has no phone. Each
  // takes it with a hold, which is the next turn, and starts with a tap.
  for (const char *next : {"Hazel", "Ash", "Pip", "Rowan"}) {
    assert(knob.said(std::string("The knob is to go to ") + next));
    knob.tap();
    assert(knob.said(std::string(next) + " has the knob") && knob.told(knob.rowan, "\"phase\":\"ready\""));
    knob.tap();
    knob.board.advance(60000);
    assert(knob.told(knob.rowan, "\"phase\":\"over\""));
  }
  assert(knob.told(knob.rowan, "\"round\":2"));
}

void the_words_dealt_are_kept_on_the_card() {
  Knob knob;
  knob.pair_up();
  knob.start_turn();
  knob.tap(), knob.tap();
  knob.board.advance(60000);

  // Two are out, one for each tap. The third, showing when the time ran out, will come
  // again. A knob started later takes up there.
  const auto &kept = knob.board.files.at("state/describe/order");
  assert(kept.size() == 16 && kept[0] == 6 && kept[2] == 2);
  Knob later({{"state/describe/order", kept}, {"state/describe/easy-order", bytes_of("nonsense")}});
  assert(later.logged("order: 6 words, 2 dealt before") && later.logged("easy-order: 3 words, 0 dealt before"));
}

void every_word_is_out_once_before_any_comes_again() {
  Knob knob;
  knob.pair_up();
  knob.board.say(knob.rowan, "game adjudicate 1");
  knob.start_turn();

  // Ash adjudicates, and so is told each word. The six in the pack come out once each, in
  // whatever order, and only then is there one that has been out before.
  std::vector<std::string> out;
  for (int word = 0; word < 7; ++word) {
    out.push_back(knob.value(knob.ash, "word"));
    knob.tap();
  }
  std::vector<std::string> first(out.begin(), out.begin() + 6);
  std::sort(first.begin(), first.end());
  assert(std::adjacent_find(first.begin(), first.end()) == first.end());
  assert(std::binary_search(first.begin(), first.end(), out[6]));
}

void an_adjudicator_sees_the_word_and_says_what_became_of_it() {
  Knob knob;
  knob.pair_up();
  knob.board.say(knob.ash, "game adjudicate 1");
  assert(knob.told(knob.ash, "\"adjudicated\":false"));
  knob.board.say(knob.rowan, "game adjudicate 1");
  assert(knob.told(knob.ash, "\"adjudicated\":true"));

  // Rowan describes to Hazel. Ash is the only other with a phone, so Ash adjudicates. Hazel
  // is never told the word.
  knob.start_turn();
  assert(knob.told(knob.ash, "\"adjudicator\":2") && knob.told(knob.ash, "\"word\":\"") && knob.told(knob.ash, "\"kind\":\""));
  assert(!knob.told(knob.hazel, "\"word\""));

  // Right is a point, and the word changes. A press that was for the last word is too late,
  // and nobody else's counts.
  const std::string first = knob.value(knob.ash, "number"), word = knob.value(knob.ash, "word");
  knob.board.say(knob.ash, "game right " + first);
  assert(knob.told(knob.hazel, "\"right\":1") && knob.value(knob.ash, "number") != first && knob.value(knob.ash, "word") != word);
  knob.board.say(knob.ash, "game right " + first);
  knob.board.say(knob.hazel, "game right " + knob.value(knob.ash, "number"));
  assert(knob.told(knob.hazel, "\"right\":1"));
  // A foul loses the word. The describer's own tap still counts.
  knob.board.say(knob.ash, "game foul " + knob.value(knob.ash, "number"));
  assert(knob.told(knob.hazel, "\"right\":1,\"fouls\":1"));
  knob.tap();
  assert(knob.told(knob.hazel, "\"right\":2,\"fouls\":1"));
}

void a_pair_with_a_child_has_the_easier_words() {
  Knob knob;
  knob.pair_up();
  knob.board.say(knob.rowan, "game adjudicate 1");
  knob.board.say(knob.hazel, "age 1 9");

  knob.tap();
  assert(knob.told(knob.ash, "\"easier\":true"));
  knob.tap(), knob.tap();
  assert(knob.said("Rowan describes to Hazel, with the easier words"));
  const std::string word = knob.value(knob.ash, "word");
  assert(std::any_of(std::begin(easy), std::end(easy), [&](const char *one) { return word == "\"" + std::string(one) + "\""; }));
}

void the_table_finishes_the_game_and_the_pairs_get_medals() {
  Knob knob;
  knob.pair_up();
  knob.start_turn();
  knob.tap();
  knob.board.advance(60000);

  // With a marshal the knob is already on its way to Hazel, with no go-ahead to wait for. Its
  // twist chooses nothing, and the marshal finishes the game on their phone. Each of the
  // pair has a gold.
  knob.board.turn(1);
  assert(knob.awaited().empty() && knob.said("The knob is to go to Hazel"));
  knob.board.say(knob.rowan, "game finish");
  assert(knob.logged("Round the Houses is over, and its medals are given") && knob.told(knob.ash, "\"phase\":\"finished\""));
  assert(knob.scores(knob.ash).find(R"("final":true,"evening":[{"who":0,"name":"Rowan","gold":1,"silver":0,"bronze":0},{"who":1,"name":"Hazel","gold":1,"silver":0,"bronze":0}])") != std::string::npos);

  // The go-ahead plays again with the same pairs, and a hold leaves for the knob's menu.
  knob.tap();
  assert(knob.told(knob.ash, R"("phase":"pairing","partners":[1,0,3,2])") && knob.told(knob.ash, "\"can_start\":true"));
  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  assert(knob.board.serving == "console.pack");
}

// A turn started too soon is taken back by the marshal, until its points are given.
void the_marshal_takes_a_turn_back() {
  Knob knob;
  knob.pair_up();
  assert(knob.awaited() == "Start the game");
  // Hazel and Ash are not ready, so the first go-ahead only nudges them.
  knob.board.say(knob.rowan, "go");
  assert(knob.told(knob.ash, "\"phase\":\"pairing\""));
  knob.board.say(knob.rowan, "go");
  assert(knob.told(knob.ash, "\"phase\":\"passing\"") && knob.awaited().empty());

  // Taken back while the knob is on its way: the pairing again, and the knob is the game's.
  knob.board.say(knob.hazel, "back");
  assert(knob.told(knob.ash, "\"phase\":\"passing\""));
  knob.board.say(knob.rowan, "back");
  assert(knob.said("The marshal took the game back a step") && knob.told(knob.ash, "\"phase\":\"pairing\"") && knob.awaited() == "Start the game");

  // And from the middle of a turn, with a point won: the points go with it.
  knob.start_turn();
  knob.tap();
  assert(knob.told(knob.ash, "\"right\":1"));
  knob.board.say(knob.rowan, "back");
  assert(knob.told(knob.ash, "\"phase\":\"pairing\""));
  knob.board.advance(61000);
  assert(knob.told(knob.ash, "\"phase\":\"pairing\""));

  // A turn that has ended stays played.
  knob.start_turn();
  knob.board.advance(60000);
  knob.board.say(knob.rowan, "back");
  assert(knob.said("The marshal asked for a step back, and the game can't go back from here") && knob.told(knob.ash, "\"phase\":\"over\""));
}

void with_no_marshal_about_the_dial_goes_on_or_finishes() {
  Knob knob;
  knob.pair_up();
  knob.start_turn();
  knob.board.disconnect(knob.rowan);
  knob.board.advance(60000);

  // The dial waits with the turn's result. A tap sends the knob on, with nothing on a phone.
  assert(!knob.passing() && knob.told(knob.ash, "\"phase\":\"over\"") && knob.told(knob.ash, "\"next\":1"));
  knob.board.tap(180, 180);
  assert(knob.said("The knob is to go to Hazel") && knob.told(knob.ash, "\"phase\":\"passing\""));
  knob.tap(), knob.tap();
  knob.board.advance(60000);

  // A twist chooses to finish, and a tap does.
  knob.board.turn(1);
  knob.board.tap(180, 180);
  assert(knob.told(knob.ash, "\"phase\":\"finished\""));
}

void the_marshal_starts_and_finishes_from_their_phone() {
  Knob knob;
  knob.pair_up();
  // The go-ahead is the marshal's: not another phone's, and not a tap's on the knob.
  knob.board.say(knob.hazel, "go");
  knob.board.tap(180, 180);
  assert(knob.told(knob.ash, "\"phase\":\"pairing\""));
  knob.tap();
  assert(knob.told(knob.ash, "\"phase\":\"passing\""));
  knob.tap(), knob.tap();
  knob.board.advance(60000);
  knob.board.say(knob.hazel, "game finish");
  assert(knob.told(knob.ash, "\"phase\":\"over\""));
  knob.board.say(knob.rowan, "game finish");
  assert(knob.told(knob.ash, "\"phase\":\"finished\""));
}

}  // namespace

int main(int count, char **arguments) {
  assert(count == 2);
  module = file_bytes(std::string(arguments[1]) + "/describe.wasm");
  assert(!module.empty());

  two_share_the_knob();
  people_choose_their_partners_and_the_first_pairs_the_rest();
  with_an_odd_one_it_is_each_for_themselves_and_a_quizmaster_keeps_the_knob();
  two_play_each_for_themselves_and_the_room_sees_what_was_guessed();
  the_knob_is_passed_and_a_turn_is_played_on_the_dial();
  the_words_dealt_are_kept_on_the_card();
  every_word_is_out_once_before_any_comes_again();
  an_adjudicator_sees_the_word_and_says_what_became_of_it();
  a_pair_with_a_child_has_the_easier_words();
  the_table_finishes_the_game_and_the_pairs_get_medals();
  the_marshal_takes_a_turn_back();
  with_no_marshal_about_the_dial_goes_on_or_finishes();
  the_marshal_starts_and_finishes_from_their_phone();
}
