// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Trivia played as the knob plays it: the real module (main.cpp) in a pack with the real
// questions, started from the navigator on the fake board, with three phones and a big screen.
// The rules have their own test (game_test.cpp). This one is about the pick, who is told what
// and when, the dial and a controller answering, the clock, the break, the scores and what is
// kept on the card. Prints nothing and exits 0 when it passes. tools/test runs it from the
// repository's root, with the folder the module and the pack's questions were built into.
#undef NDEBUG
#include <algorithm>
#include <cassert>
#include <set>
#include "../../engine/answers.h"
#include "../../engine/engine.h"
#include "../../engine/fake_board.h"
#include "../../engine/navigator.h"
#include "../../engine/test_pack.h"

using namespace engine;
using Page = Navigator::Page;

namespace {

std::map<std::string, std::vector<uint8_t>> pack;  // The game's pack, file by file.
std::string every_question;                         // The questions' files, one after another.
constexpr uint64_t ready_ms = 3000, answer_ms = 20000, reveal_ms = 8000;  // As game.h has them.

struct Knob {
  FakeBoard board;
  Navigator navigator;
  std::unique_ptr<Engine> engine;
  int rowan = 0, hazel = 0, ash = 0;  // Their phones, in seats 0, 1 and 2.
  int screen = 0;                     // A big screen.

  // The game is open. `card` is what a game before left on the card.
  explicit Knob(std::map<std::string, std::vector<uint8_t>> card = {}, bool questions = true, bool phones = true) {
    board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
    for (auto &[path, bytes] : card) board.files[path] = std::move(bytes);
    board.files["games/trivia.pack"] = make_pack(questions ? pack : std::map<std::string, std::vector<uint8_t>>{{"title", pack["title"]}, {"game.wasm", pack["game.wasm"]}});
    engine = std::make_unique<Engine>(board, navigator);
    // A knob that starts with a table asks whether it is the same one, and a tap says it is.
    if (board.files.count("tmp/table")) board.tap(180, 222);
    if (phones) {
      rowan = join("Rowan"), hazel = join("Hazel"), ash = join("Ash");
      board.say(rowan, "marshal");
      board.tap(180, 222);
    }
    screen = board.connect();
    board.say(screen, "display");
    assert(navigator.page() == Page::game);
    board.tap(180, 222);
    assert(board.serving == "games/trivia.pack");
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
  // The answers as they are shown, in order.
  std::vector<std::string> answers() {
    std::vector<std::string> found;
    const std::string list = value(screen, "answers");
    for (size_t at = list.find('"'); at != std::string::npos; at = list.find('"', at + 1)) {
      const size_t end = list.find('"', at + 1);
      found.push_back(list.substr(at + 1, end - at - 1));
      at = end;
    }
    return found;
  }
  // Which of them is right, from the pack's own files: the answer kept straight after the question.
  int right() {
    const std::string asked = value(screen, "question") + "\t";
    const size_t at = every_question.find(asked);
    assert(at != std::string::npos);
    const size_t from = at + asked.size();
    const std::string answer = every_question.substr(from, every_question.find('\t', from) - from);
    const std::vector<std::string> shown = answers();
    const auto found = std::find(shown.begin(), shown.end(), answer);
    assert(found != shown.end());
    return static_cast<int>(found - shown.begin());
  }
  std::string number() { return value(screen, "number"); }
  void answer(int phone, int which) { board.say(phone, "game answer " + number() + " " + std::to_string(which)); }

  // What the game waits for a go-ahead to do, from what Rowan's phone was last told of the
  // table. Nothing if it waits for none.
  std::string awaited() {
    static const std::string key = "\"gate\":{\"what\":\"";
    const std::string &table = last(rowan, "table");
    const size_t at = table.find(key);
    return at == std::string::npos ? "" : table.substr(at + key.size(), table.find('"', at + key.size()) - at - key.size());
  }
  // Whether a question is being asked, once its Get Ready has gone by if it is still on.
  bool asking() {
    if (phase("ready")) board.advance(ready_ms);
    return phase("asking");
  }
  // The go-ahead, from Rowan, the marshal, with the others ready.
  void go() {
    board.say(hazel, "ready 1"), board.say(ash, "ready 1");
    board.say(rowan, "go");
  }
  // A game of ten, started, with the first round's pick waited for.
  void begin() {
    board.say(rowan, "game length 10");
    go();
    assert(phase("picking"));
  }
};

void the_dial_plays_without_a_phone() {
  Knob knob({}, true, false);
  auto &board = knob.board;
  const auto tap = [&] { board.tap(180, 222); };
  assert(knob.phase("picking") && knob.value(knob.screen, "length") == "10");
  for (int number = 1; number <= 10; ++number) {
    if (number == 1 || number == 6) {
      assert(knob.value(knob.screen, "picker") == "-1");
      board.turn(1);
      tap();
    }
    assert(knob.asking() && knob.number() == std::to_string(number));
    if (number == 1) {
      // A hold while a question is out opens the knob's menu, as it does everywhere, and
      // "Carry on" there leaves the question as it was, with all of the time it had.
      board.advance(answer_ms / 2);
      board.touch(Gesture::hold, {180, 180}, {180, 180});
      assert(knob.logged("A hold opened the menu"));
      board.advance(answer_ms * 3);
      board.tap(180, 190);
      assert(knob.asking());
      board.advance(answer_ms / 2 - 100);
      assert(knob.asking());
      board.advance(100);
    } else {
      // The answers are all on the screen, a row each, and the engine works them
      // (engine/answers.h). On even questions the right one is twisted to and a tap beside
      // the answers gives it. On odd ones a tap on the answer below is a mis-hit, and a
      // tap on the right one changes it. The question ends once the answer has stood.
      if (number % 2 == 0) {
        for (int i = knob.right(); i > 0; --i) board.turn(1);
        if (knob.right() > 0) board.tap(180, 130);
        else board.tap(180, 164);
      } else {
        board.tap(180, 164 + 38 * ((knob.right() + 1) % 2));
        board.advance(engine::Answers::grace_ms - 1);
        board.tap(180, 164 + 38 * knob.right());
      }
      board.advance(engine::Answers::grace_ms - 1);
      assert(knob.asking());
      board.advance(1);
    }
    assert(knob.phase("reveal"));
    // The answer stays until its time is up, or until a tap, with nobody else playing.
    if (number == 2) tap();
    else board.advance(reveal_ms);
  }
  assert(knob.phase("finished"));
  assert(knob.last(knob.screen, "leaderboard").find(R"("points":9)") != std::string::npos);
  tap();
  assert(knob.phase("picking") && knob.number() == "0");
  board.touch(Gesture::long_hold, {180, 180}, {180, 180});
  board.turn(1), board.turn(1), board.tap(180, 196);  // The menu's "Abandon game", and then its "Sure?".
  board.tap(180, 196);
  assert(board.serving == "console.pack" && knob.navigator.page() == Page::game);
}

void a_phone_can_join_the_dial_between_questions() {
  Knob knob({}, true, false);
  auto &board = knob.board;
  const auto tap = [&] { board.tap(180, 222); };
  const auto hold = [&] { board.touch(Gesture::hold, {180, 180}, {180, 180}); };
  tap();
  assert(knob.asking());
  const int late = knob.join("Late");
  assert(knob.told(late, R"("watching":true)") && !knob.told(late, R"("right":)"));
  knob.answer(late, knob.right());
  assert(knob.told(late, R"("mine":-1)"));
  board.say(late, "pause");
  tap(), board.advance(engine::Answers::grace_ms);
  assert(knob.phase("reveal") && knob.told(late, R"("points":0)"));
  const int friend_phone = knob.join("Friend");
  assert(knob.told(friend_phone, R"("watching":true)"));
  board.advance(reveal_ms);
  assert(knob.phase("resting"));
  const Frame break_screen = *board.frame;
  hold();
  assert(*board.frame != break_screen);
  const Frame wifi = *board.frame;
  board.turn(1);
  assert(*board.frame != wifi && knob.phase("resting"));
  tap();
  assert(*board.frame == break_screen);
  board.say(late, "ready 1");
  board.say(friend_phone, "ready 1");
  tap();
  assert(knob.asking() && knob.number() == "2" && !knob.told(late, "watching"));
  knob.answer(late, knob.right());
  knob.answer(friend_phone, knob.right());
  assert(knob.phase("asking"));
  tap(), board.advance(engine::Answers::grace_ms);
  assert(knob.phase("reveal") && knob.told(late, R"("points":1)"));
  board.disconnect(late);
  const int back = knob.join("Late");
  assert(knob.told(back, R"("points":1)") && knob.logged("Late took seat 0 back"));
  board.advance(reveal_ms);
  assert(knob.asking());
  tap();
  assert(knob.phase("asking"));
  board.disconnect(back);
  board.disconnect(friend_phone);
  board.advance(engine::Answers::grace_ms);
  assert(knob.phase("reveal"));
}

// Someone who sits down during a game begun with no phones asks to be the marshal. The knob asks
// about it at the next break and not over a question, where the holder's answer would be taken for it.
void a_late_phone_asks_to_be_the_marshal_at_a_break() {
  Knob knob({}, true, false);
  auto &board = knob.board;
  const auto tap = [&] { board.tap(180, 222); };
  const auto is_marshal = [&](int phone) { return knob.last(phone, "table").find(R"("marshal":0)") != std::string::npos; };
  tap();
  assert(knob.asking());
  const int late = knob.join("Late");
  const Frame question = *board.frame;
  board.say(late, "marshal");
  assert(*board.frame == question && knob.last(late, "table").find(R"("asking":0)") != std::string::npos);
  board.say(late, "pause");
  tap(), board.advance(engine::Answers::grace_ms);
  assert(knob.phase("reveal") && !is_marshal(late));

  board.advance(reveal_ms);
  assert(knob.phase("resting"));
  tap();
  assert(is_marshal(late) && knob.phase("resting"));
}

void a_remembered_table_without_phones_can_play() {
  Knob before;
  Knob knob({{"tmp/table", before.board.files.at("tmp/table")}}, true, false);
  assert(knob.phase("picking") && knob.value(knob.screen, "picker") == "-1");
  knob.board.tap(180, 222);
  assert(knob.asking());
  knob.board.tap(180, 222), knob.board.advance(engine::Answers::grace_ms);
  assert(knob.phase("reveal"));
}

void the_marshal_sets_the_length_and_the_first_at_the_table_picks() {
  Knob knob;
  assert(knob.told(knob.ash, R"({"phase":"lobby","missing":false,"length":20,"number":0,"holder":false,"points":0})"));
  assert(knob.last(knob.screen, "game").find("\"points\"") == std::string::npos && knob.awaited() == "Start the game");

  // The length is the marshal's, on their phone, and so not the dial's.
  knob.board.say(knob.hazel, "game length 10");
  knob.board.turn(1);
  assert(knob.told(knob.ash, R"("length":20)"));
  knob.board.say(knob.rowan, "game length 15");
  assert(knob.told(knob.ash, R"("length":20)"));
  knob.begin();
  assert(knob.told(knob.ash, R"("length":10)") && knob.logged("A new game of 10 questions for 3"));

  // Every category is offered, and only whoever's pick it is may pick on a phone.
  const std::string offer = knob.value(knob.screen, "offer");
  const long all = std::count(pack["categories"].begin(), pack["categories"].end(), '\n');
  assert(all > 6 && std::count(offer.begin(), offer.end(), ',') == all - 1 && knob.value(knob.screen, "picker") == "0");
  // Nobody is told where the knob is until it is twisted, and then everyone is.
  assert(knob.last(knob.screen, "game").find("\"dial\"") == std::string::npos);
  knob.board.turn(1);
  assert(knob.value(knob.screen, "dial") == "1" && knob.told(knob.hazel, R"("dial":1)"));
  knob.board.say(knob.hazel, "game pick 0 2");
  knob.board.say(knob.rowan, "game pick 0 " + std::to_string(all));  // One past the last.
  knob.board.say(knob.rowan, "game pick 1 2");  // Said at another question.
  assert(knob.phase("picking"));

  // Whoever picked on a phone may change their mind there until the question is out, and
  // nobody else may, the dial included.
  knob.board.say(knob.rowan, "game pick 0 2");
  assert(knob.phase("ready") && knob.told(knob.rowan, R"("undo":true)") && !knob.told(knob.hazel, "\"undo\""));
  knob.board.say(knob.hazel, "game unpick");
  knob.board.touch(Gesture::east, {120, 180}, {240, 180});
  assert(knob.phase("ready"));
  knob.board.say(knob.rowan, "game unpick");
  assert(knob.phase("picking") && !knob.told(knob.rowan, "\"undo\""));

  knob.board.say(knob.rowan, "game pick 0 2");
  assert(knob.asking() && knob.number() == "1" && knob.answers().size() >= 2);
  assert(offer.find("\"" + knob.value(knob.screen, "category") + "\"") != std::string::npos);
}

void nobody_is_told_the_answer_until_the_time_is_up() {
  Knob knob;
  knob.begin();
  knob.board.tap(180, 222);  // The dial picks what it shows, whoever's pick it is.
  assert(knob.asking() && knob.last(knob.screen, "countdown") == R"({"countdown":{"starts":0,"left":20000,"total":20000,"ready":3000},"go":true})");
  const int right = knob.right(), wrong = (right + 1) % static_cast<int>(knob.answers().size());

  // Rowan is right and Hazel wrong. Everyone is told who has answered, and nobody what.
  knob.answer(knob.rowan, right);
  knob.answer(knob.hazel, wrong);
  knob.answer(knob.hazel, right);  // An answer can't be changed.
  assert(knob.told(knob.screen, R"("answered":[0,1])") && knob.told(knob.rowan, "\"mine\":" + std::to_string(right)));
  assert(knob.told(knob.hazel, "\"mine\":" + std::to_string(wrong)) && knob.told(knob.ash, R"("mine":-1)"));
  for (const int phone : {knob.rowan, knob.hazel, knob.ash, knob.screen})
    assert(knob.last(phone, "game").find("\"right\"") == std::string::npos && knob.last(phone, "game").find("\"chose\"") == std::string::npos);

  // The last one waited for ends the time early, and then everyone is told.
  knob.board.advance(4000);
  knob.answer(knob.ash, right);
  // Everyone is under the answer they chose.
  std::vector<std::string> under(knob.answers().size(), "[]");
  under[right] = "[0,2]", under[wrong] = "[1]";
  std::string chose = "\"right\":" + std::to_string(right) + ",\"chose\":[";
  for (size_t which = 0; which < under.size(); ++which) chose += (which ? "," : "") + under[which];
  assert(knob.phase("reveal") && knob.told(knob.screen, chose + "]"));
  assert(knob.told(knob.rowan, R"("points":1)") && knob.told(knob.hazel, R"("points":0)") && knob.last(knob.screen, "countdown") == R"({"countdown":null})");
  assert(knob.last(knob.screen, "leaderboard").find(R"("final":false)") != std::string::npos);

  // The next question comes by itself. With nobody answering it runs to the clock.
  knob.board.advance(reveal_ms);
  assert(knob.asking() && knob.number() == "2");
  knob.answer(knob.rowan, 9);
  knob.board.say(knob.rowan, "game answer 1 0");  // Meant for the question before.
  assert(knob.told(knob.screen, R"("answered":[])"));
  knob.board.advance(answer_ms - 1);
  assert(knob.asking());
  knob.board.advance(1);
  assert(knob.phase("reveal") && knob.told(knob.screen, R"("chose":[[],[])") && !knob.told(knob.screen, "[0"));
}

void the_dial_and_a_controller_answer_too() {
  Knob knob;
  knob.begin();
  knob.board.tap(180, 222);
  assert(knob.phase("ready") && knob.answers().empty());  // Nobody is shown the question during its Get Ready.
  assert(knob.asking());
  const int right = knob.right();

  // Whoever holds the knob taps an answer, and is in the game from then. A tap on the
  // wrong one can be put right, and the question waits a moment for that (engine/answers.h).
  knob.board.tap(180, 164 + 38 * ((right + 1) % 2));
  knob.board.tap(180, 164 + 38 * right);
  knob.board.advance(engine::Answers::grace_ms);
  assert(knob.told(knob.screen, R"("holder":true)") && knob.told(knob.screen, R"("answered":[-1])"));

  // Rowan gives Ash a controller, whose A, B, X and Y are the four answers. Ash's phone is
  // put away, and the question still waits for Ash.
  Pad pressed;
  pressed.connected = true;
  knob.board.pad(0, pressed);
  knob.board.say(knob.rowan, "pad 2 0");
  knob.board.disconnect(knob.ash);
  static constexpr uint32_t buttons[] = {1, 2, 8, 16};
  pressed.buttons = buttons[right];
  knob.board.pad(0, pressed);
  assert(knob.asking() && knob.told(knob.screen, R"("answered":[-1,2])"));
  knob.answer(knob.rowan, right), knob.answer(knob.hazel, right);
  assert(knob.phase("reveal") && knob.told(knob.screen, R"("chose":[)") && knob.told(knob.screen, R"([-1,0,1,2])"));
  assert(knob.last(knob.screen, "leaderboard").find("The Knob") != std::string::npos);

  // The next question waits for the dial too, as it answered the last. It lets this one go,
  // and so the one after is over when the others have answered.
  const auto others_answer = [&] {
    assert(knob.asking());
    const int now = knob.right();
    knob.answer(knob.rowan, now), knob.answer(knob.hazel, now);
    pressed.buttons = 0, knob.board.pad(0, pressed);
    pressed.buttons = buttons[now], knob.board.pad(0, pressed);
  };
  knob.board.advance(reveal_ms);
  others_answer();
  assert(knob.asking() && knob.number() == "2");
  knob.board.advance(answer_ms);
  assert(knob.phase("reveal"));
  knob.board.advance(reveal_ms);
  others_answer();
  assert(knob.phase("reveal") && knob.number() == "3");
}

// Everything pauses under the menu (docs/style/knob.md, "Hold"): every page is told, and
// the marshal's "Carry on" shuts it from a phone.
void every_page_is_told_of_a_pause() {
  Knob knob;
  knob.begin();
  knob.board.tap(180, 222);
  const auto told = [&](const char *said) {
    const auto &all = knob.board.sent.at(knob.rowan);
    return std::count(all.begin(), all.end(), std::string(said));
  };
  assert(knob.asking());
  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  assert(knob.asking() && told("{\"paused\":true}") == 1 && told("{\"paused\":false}") == 0);
  knob.board.advance(answer_ms * 3);
  assert(knob.asking());
  knob.board.say(knob.rowan, "resume");  // Rowan is the marshal.
  assert(knob.asking() && told("{\"paused\":false}") == 1 && knob.logged("The marshal shut the menu"));
  knob.board.advance(answer_ms - 100);
  assert(knob.asking());

  // A game that is stopped takes its time with it, and no page goes on showing it.
  knob.board.say(knob.rowan, "abandon");
  assert(knob.last(knob.rowan, "countdown") == "{\"countdown\":null}");
}

void a_break_is_taken_after_the_question() {
  Knob knob;
  knob.begin();
  knob.board.tap(180, 222);
  knob.board.say(knob.hazel, "pause");
  assert(knob.asking());  // Not during a question, which could be looked up.
  knob.board.advance(answer_ms + reveal_ms);
  assert(knob.phase("resting") && knob.awaited() == "Carry on" && knob.logged("The game is resting, because a break was asked for"));
  knob.board.advance(600000);
  assert(knob.phase("resting"));
  knob.go();
  assert(knob.asking() && knob.number() == "2" && knob.last(knob.rowan, "table").find("\"pause\"") == std::string::npos);

}

void a_low_battery_is_warned_of_between_two_questions() {
  Knob knob;
  knob.begin();
  knob.board.tap(180, 222);

  // The warning waits for the question to be over, where the game rests as for a break.
  knob.board.power_is(Power::Source::battery, 1);
  assert(knob.asking() && knob.logged("The knob warns that its battery is low: Battery low"));
  const Frame during = *knob.board.frame;
  knob.board.tap(180, 222);  // Not the warning's tap: the question is still on the dial.
  knob.board.advance(answer_ms + reveal_ms);
  assert(knob.phase("resting") && knob.awaited() == "Carry on");
  const Frame warning = *knob.board.frame;
  assert((warning)[0] == rgb(10, 22, 58) && during != warning);

  // A tap puts it away, and the game is carried on as after any break.
  knob.board.tap(180, 222);
  assert(*knob.board.frame != warning && knob.phase("resting"));
  knob.go();
  assert(knob.asking() && knob.number() == "2");
}

void a_game_asks_each_question_once_and_keeps_what_it_asked() {
  Knob knob;
  knob.begin();
  std::set<std::string> asked;
  std::string first;
  for (int question = 1; question <= 10; ++question) {
    if (question == 1) {
      knob.board.say(knob.rowan, "game pick 0 0");
      first = knob.value(knob.screen, "category");
    } else if (knob.phase("picking")) {
      // The second round is Hazel's pick. The first round's category is still offered, as it
      // has questions not yet asked, and Hazel picks it again.
      assert(question == 6 && knob.value(knob.screen, "picker") == "1");
      const std::string &offer = knob.last(knob.screen, "game");
      const size_t from = offer.find("\"offer\":["), at = offer.find("\"" + first + "\"", from);
      assert(from != std::string::npos && at != std::string::npos);
      knob.board.say(knob.hazel, "game pick 5 " + std::to_string(std::count(offer.begin() + from, offer.begin() + at, ',')));
      assert(knob.value(knob.screen, "category") == first);
    }
    assert(knob.asking() && knob.number() == std::to_string(question));
    asked.insert(knob.value(knob.screen, "question"));
    assert(!knob.told(knob.rowan, "\"young\""));  // Nobody here is a child, so none is a child's question.
    knob.answer(knob.rowan, knob.right());
    knob.board.advance(answer_ms + reveal_ms);
  }
  assert(asked.size() == 10 && knob.phase("finished") && knob.awaited() == "Play again");
  assert(knob.told(knob.rowan, R"("points":10)") && knob.last(knob.screen, "leaderboard").find(R"("final":true)") != std::string::npos);
  assert(knob.logged("The game is over after 10 questions"));

  // The one category's deck is on the card, with ten dealt: no question came twice.
  int decks = 0;
  for (const auto &[path, bytes] : knob.board.files)
    if (path.find("state/trivia/deck-") == 0) ++decks, assert(bytes[2] == 10 && bytes[3] == 0);
  assert(decks == 1);
  // And so is which ten they were, where Pub Quiz and Christmas Cracker find them (asked.h).
  int marked = 0;
  for (const auto &[path, bytes] : knob.board.files)
    if (path.find("state/shared/shared-q-") == 0)
      for (const uint8_t byte : bytes) marked += __builtin_popcount(byte);
  assert(marked == 10);

  // Played again, the length is as it was, and the table starts from nothing.
  knob.board.say(knob.rowan, "go");
  assert(knob.phase("lobby") && knob.told(knob.rowan, R"("length":10)"));
}

// With a child at the table three of a round's five are ones a child can answer, and the
// phones of those who are no child say so. The child's phone and the big screen don't.
// A category picked on the dial is undone with a swipe to the right until its question is
// asked (engine/back.h): the table picks again, and nothing was dealt from the one undone.
void a_pick_on_the_dial_is_undone_with_a_swipe_to_the_right() {
  Knob knob({}, true, false);
  auto &board = knob.board;
  const auto dealt = [&] {
    int all = 0;
    for (const auto &[path, bytes] : board.files)
      if (path.find("state/trivia/deck-") == 0) all += bytes[2];
    return all;
  };
  assert(knob.phase("picking"));
  board.touch(Gesture::east, {120, 180}, {240, 180});  // Nothing to undo yet, and the game hears it as any swipe.
  assert(knob.phase("picking"));
  board.tap(180, 222);
  assert(knob.phase("ready") && dealt() == 5);
  board.advance(500);
  board.touch(Gesture::east, {120, 180}, {240, 180});
  assert(knob.phase("picking") && dealt() == 0 && knob.logged("A swipe to the right took the game back a choice"));
  board.advance(10000);
  assert(knob.phase("picking"));  // The question that was coming doesn't.

  // Once the question is out it is a reveal, and stays.
  board.tap(180, 222);
  assert(!knob.told(knob.screen, "\"undo\""));
  board.advance(ready_ms);
  assert(knob.asking());
  board.touch(Gesture::east, {120, 180}, {240, 180});
  assert(knob.asking() && dealt() == 5);
}

void a_childs_question_is_called_one_on_the_others_phones() {
  Knob knob;
  knob.board.say(knob.hazel, "age 1 8");
  knob.begin();
  const std::string &offer = knob.last(knob.screen, "game");
  const size_t from = offer.find("\"offer\":["), at = offer.find("\"Science and nature\"", from);
  assert(from != std::string::npos && at != std::string::npos);
  knob.board.say(knob.rowan, "game pick 0 " + std::to_string(std::count(offer.begin() + from, offer.begin() + at, ',')));

  int easy = 0;
  for (int question = 1; question <= 5; ++question) {
    assert(knob.asking() && knob.number() == std::to_string(question));
    assert(!knob.told(knob.hazel, "\"young\"") && !knob.told(knob.screen, "\"young\""));
    easy += knob.told(knob.rowan, R"("young":true)");
    knob.board.advance(answer_ms + reveal_ms);
  }
  assert(easy == 3);
}

void a_pack_with_no_questions_says_so() {
  Knob knob({}, false);
  assert(knob.told(knob.ash, R"("missing":true)") && knob.awaited().empty());
  assert(knob.logged("The pack has no questions, so the game can't be played"));
}

}  // namespace

int main(int count, char **arguments) {
  assert(count == 2);
  const std::string built = arguments[1];
  pack = {{"title", bytes_of("Trivia\n")}, {"players", bytes_of("0-12\n")}, {"game.wasm", file_bytes(built + "/trivia.wasm")}, {"categories", file_bytes(built + "/trivia/categories")}};
  assert(!pack["game.wasm"].empty() && !pack["categories"].empty());
  const std::string categories(pack["categories"].begin(), pack["categories"].end());
  for (size_t at = 0; at < categories.size(); at = categories.find('\n', at) + 1) {
    const std::string name = "q-" + categories.substr(at, categories.find('\t', at) - at);
    pack[name] = file_bytes(built + "/trivia/" + name);
    assert(!pack[name].empty());
    every_question.append(pack[name].begin(), pack[name].end());
  }

  the_dial_plays_without_a_phone();
  a_phone_can_join_the_dial_between_questions();
  a_late_phone_asks_to_be_the_marshal_at_a_break();
  a_remembered_table_without_phones_can_play();
  the_marshal_sets_the_length_and_the_first_at_the_table_picks();
  nobody_is_told_the_answer_until_the_time_is_up();
  the_dial_and_a_controller_answer_too();
  every_page_is_told_of_a_pause();
  a_break_is_taken_after_the_question();
  a_low_battery_is_warned_of_between_two_questions();
  a_game_asks_each_question_once_and_keeps_what_it_asked();
  a_pick_on_the_dial_is_undone_with_a_swipe_to_the_right();
  a_childs_question_is_called_one_on_the_others_phones();
  a_pack_with_no_questions_says_so();
}
