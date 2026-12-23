// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Draws every page of the navigator, and every screen of the games, into a folder
// as .bmp pictures, to look at without a knob. What is outside the round glass is painted
// grey. Run it with tools/screens.
#include <cstdio>
#include <string>
#include "../engine/guide.h"
#include "../engine/engine.h"
#include "../engine/fake_board.h"
#include "../engine/navigator.h"
#include "../engine/test_pack.h"
#include "../games/hotpotato/game.h"
#include "../games/safecracker/game.h"
#include "picture.h"

using namespace engine;

namespace {

// The marshal, at the first phone, gives the table's go-ahead once every phone has said it is
// ready. A tap on the knob gives none while the marshal has a page open.
void go(FakeBoard &board, int phones) {
  for (int phone = 1; phone <= phones; ++phone) board.say(phone, "ready 1");
  board.say(1, "go");
}

// Takes a passed knob: a hold on the glass until its ring is full (engine/passing.h).
void take(FakeBoard &board) {
  board.touch(Gesture::hold, {180, 180}, {180, 180});
  board.advance(700);
}

// The navigator's pages for a game and for passing the knob on, then an evening of Yule with
// each of its screens saved as it comes.
void yule(const std::string &folder, const std::string &built) {
  FakeBoard board;
  board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
  board.files["games/yule.pack"] = make_pack({{"title", file_bytes("games/yule/title")},
                                              {"description", file_bytes("games/yule/description")},
                                              {"players", file_bytes("games/yule/players")},
                                              {"game.wasm", file_bytes(built + "/yule.wasm")}});
  Navigator navigator;
  Engine engine(board, navigator);
  const auto shot = [&](const std::string &name) { save(*board.frame, folder + "/" + name + ".bmp"); };
  const auto join = [&](const std::string &name) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, "join " + name);
    return phone;
  };
  const auto tap = [&] {
    board.advance(700);
    board.tap(180, 180);
  };

  board.touch(Gesture::hold, {180, 180}, {180, 180});
  join("Rowan");
  shot("console-passed-on");
  join("Hazel");
  while (navigator.page() != Navigator::Page::directory) board.turn(1);
  shot("console-games");
  board.tap(180, 180);
  shot("console-game");
  board.tap(180, 180);
  shot("console-objection");
  board.tap(180, 180);

  shot("yule-01-lobby-two");
  for (const char *name : {"Ash", "Bramble", "Cedar"}) join(name);
  shot("yule-02-lobby");
  board.turn(1), shot("yule-03-lobby-leave"), board.turn(-1);
  tap(), shot("yule-04-choose");
  board.turn(-1), shot("yule-05-choose-back"), board.turn(1);
  tap(), shot("yule-06-briefing");
  board.say(1, "game ready"), board.say(2, "game stuck"), shot("yule-07-briefing-stuck");
  board.turn(1), shot("yule-08-briefing-another"), board.turn(-1);
  tap(), shot("yule-09-briefing-nudged");
  tap(), shot("yule-10-speaker");
  board.turn(1), shot("yule-11-speaker-back"), board.turn(-1);
  for (int speaker = 1; speaker < 5; ++speaker) tap();
  shot("yule-12-last-speaker");
  board.turn(1), shot("yule-13-open-the-vote");
  tap(), shot("yule-14-voting");
  for (int phone = 1; phone <= 5; ++phone) board.say(phone, "game vote " + std::to_string(phone % 5));
  shot("yule-15-all-voted");
  board.turn(-1), shot("yule-16-voting-back"), board.turn(1);
  board.turn(1), shot("yule-17-reveal-choice");
  tap(), shot("yule-18-leaderboard");
  tap(), shot("yule-19-next-question");
  board.turn(-1), shot("yule-20-or-finish");
  tap(), shot("yule-21-final-scores");
  board.turn(1), shot("yule-22-new-game");
}

// A game's credits rolling up its page, with the most words a game has (Pub Quiz's).
void credits(const std::string &folder) {
  FakeBoard board;
  board.net = {false, "", "http://192.168.1.50", 0, true};
  board.files["games/pubquiz.pack"] = make_pack({{"title", file_bytes("games/pubquiz/title")},
                                                 {"description", file_bytes("games/pubquiz/description")},
                                                 {"web/how.txt", file_bytes("games/pubquiz/how")},
                                                 {"art", file_bytes("build/screens-art/pubquiz")},
                                                 {"game.wasm", bytes_of("x")}});
  Navigator navigator;
  Engine engine(board, navigator);
  board.advance(2000);
  for (int second : {3, 6, 9, 14}) {
    board.advance(second * 1000 - (board.now() - 2000));
    save(*board.frame, folder + "/credits-" + std::to_string(second) + "s.bmp");
  }
}

// The games level with tic-tac-toe on the card, then with nine games, eleven and fourteen,
// which are marked by two rows of dots, and fifteen, by a ring, and a game of tic-tac-toe
// with each of its screens.
void tictactoe(const std::string &folder, const std::string &built) {
  FakeBoard board;
  board.net = {false, "", "http://192.168.1.50", 0, true};
  board.files["games/tictactoe.pack"] = make_pack({{"title", file_bytes("games/tictactoe/title")},
                                                   {"description", file_bytes("games/tictactoe/description")},
                                                   {"players", file_bytes("games/tictactoe/players")},
                                                   {"game.wasm", file_bytes(built + "/tictactoe.wasm")}});
  Navigator navigator;
  Engine engine(board, navigator);
  const auto shot = [&](const std::string &name) { save(*board.frame, folder + "/" + name + ".bmp"); };
  const auto take = [&](int cell) {
    board.tap(112 + (cell % 3) * 68, 89 + (cell / 3) * 68);
    board.advance(450);
  };

  shot("tictactoe-00-page");
  board.tap(180, 180);
  shot("tictactoe-01-start");
  take(0), shot("tictactoe-02-first-go");
  for (int cell = 1; cell < 9 && board.logged.back().find(" won") == std::string::npos && board.logged.back() != "A draw"; ++cell) take(cell);
  shot("tictactoe-03-over");
  board.touch(Gesture::hold, {180, 180}, {180, 180});

  for (int game = 1; game <= 8; ++game) board.put("games/more" + std::to_string(game) + ".pack", make_pack({{"title", bytes_of("Game " + std::to_string(game) + "\n")}, {"game.wasm", bytes_of("x")}}));
  shot("console-two-rows-9-lower");
  for (int twist = 0; twist < 5; ++twist) board.turn(-1);
  shot("console-two-rows-9-upper");
  const auto more = [&](int game) { board.put("games/more" + std::to_string(game) + ".pack", make_pack({{"title", bytes_of("Game " + std::to_string(game) + "\n")}, {"game.wasm", bytes_of("x")}})); };
  more(9), shot("console-two-rows-10");
  more(10), shot("console-two-rows-11-upper");
  for (int twist = 0; twist < 3; ++twist) board.turn(1);
  shot("console-two-rows-11-lower");
  more(11), shot("console-two-rows-12");
  more(12), more(13), shot("console-two-rows-14");
  more(14);
  shot("console-ring-15");
}

// A cup of the horse race with a full table, the longest name the knob's rider can have, and
// each of its screens. The knob's horse is ridden in the first race and left at the start in
// the second, to show the best place and the worst.
void horserace(const std::string &folder, const std::string &built) {
  FakeBoard board;
  board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
  board.files["games/horserace.pack"] = make_pack({{"title", file_bytes("games/horserace/title")},
                                                   {"description", file_bytes("games/horserace/description")},
                                                   {"players", file_bytes("games/horserace/players")},
                                                   {"game.wasm", file_bytes(built + "/horserace.wasm")}});
  Navigator navigator;
  Engine engine(board, navigator);
  const auto shot = [&](const std::string &name) { save(*board.frame, folder + "/horserace-" + name + ".bmp"); };
  // Every phone gallops, and the knob is rocked if asked, until the race is over.
  const auto run = [&](bool ridden) {
    for (int batch = 0; batch < 300 && board.logged.back().find(" is off") != std::string::npos; ++batch) {
      for (int phone = 1; phone <= 12; ++phone) board.say(phone, "game go lrj");
      if (ridden) board.turn(2), board.turn(-2);
      board.advance(200);
    }
  };

  for (const char *name : {"Rowan", "Hazel", "Ash", "Bramble", "Cedar", "Elder", "Fern", "Gorse", "Holly", "Ivy", "Juniper", "Maximilian-Alexander"}) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, std::string("join ") + name);
  }
  board.say(1, "marshal"), board.tap(180, 180);  // The knob agrees that the first phone is the marshal.
  board.say(1, "knob Wilhelmina Woods");

  shot("00-page");
  board.tap(180, 180);
  shot("01-lineup");
  go(board, 12), shot("03-get-ready"), board.advance(2500), shot("03-get-ready-turning"), board.advance(2500), shot("03-go");
  board.advance(500), shot("04-off");
  board.turn(2), shot("05-twist-left");
  for (int swing = 0; swing < 20; ++swing) board.turn(-2), board.turn(2);
  board.advance(200), shot("06-leading");
  run(true), shot("07-result-won");
  go(board, 12), board.advance(5000);
  for (int phone = 1; phone <= 12; ++phone) board.say(phone, "game go lr");
  board.advance(200), shot("08-last");
  for (int swing = 0; swing < 14; ++swing) board.turn(-2), board.turn(2), board.advance(200);  // To the first hurdle.
  board.advance(200), shot("08-jump");
  run(false), shot("09-result-last");
  go(board, 12), board.advance(5000);
  run(true), shot("10-cup");

  // The cup gave its medals, so the evening's leaderboard follows the games in the round.
  board.touch(Gesture::hold, {180, 180}, {180, 180});
  board.touch(Gesture::hold, {180, 180}, {180, 180});
  board.turn(1);
  save(*board.frame, folder + "/evening.bmp");
}

// A round of Ravenous Raptors with a full pen, for the screens the dial shows. Everyone
// munches as often as they may, and whoever holds the knob has the longest name the table takes.
void raptors(const std::string &folder, const std::string &built) {
  FakeBoard board;
  board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
  board.files["games/raptors.pack"] = make_pack({{"title", file_bytes("games/raptors/title")},
                                                 {"description", file_bytes("games/raptors/description")},
                                                 {"players", file_bytes("games/raptors/players")},
                                                 {"game.wasm", file_bytes(built + "/raptors.wasm")}});
  Navigator navigator;
  Engine engine(board, navigator);
  const auto shot = [&](const std::string &name) { save(*board.frame, folder + "/raptors-" + name + ".bmp"); };

  for (const char *name : {"Rowan", "Hazel", "Ash", "Bramble", "Maximilian-Alexander"}) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, std::string("join ") + name);
  }
  board.say(1, "marshal"), board.tap(180, 180);  // The knob agrees that the first phone is the marshal.
  board.say(1, "knob Bartholomew Fotheringay-Phipps");
  board.tap(180, 180);
  shot("01-lineup");
  go(board, 5), shot("02-get-ready");
  board.advance(5500), shot("03-playing");
  // A tap after the round has ended would start the next, so each is looked at first.
  const auto over = [&] { return board.logged.back().find("medals") != std::string::npos; };
  for (int tick = 0; tick < 400 && !over(); ++tick) {
    for (int phone = 1; phone <= 5 && !over(); ++phone) board.say(phone, "game m");
    if (!over()) board.tap(180, 180);
    board.advance(200);
  }
  shot("04-result");
}

// Round the Houses with a full table of the longest names, and the longest words its lists have, each
// shown as the dial would show it. The marshal seats half of them with no phone.
void describe(const std::string &folder, const std::string &built) {
  FakeBoard board;
  board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
  board.files["games/describe.pack"] = make_pack({{"title", file_bytes("games/describe/title")},
                                                  {"description", file_bytes("games/describe/description")},
                                                  {"players", file_bytes("games/describe/players")},
                                                  {"game.wasm", file_bytes(built + "/describe.wasm")},
                                                  {"people", bytes_of("Catherine, Princess of Wales\nIsambard Kingdom Brunel\nElvis\n")},
                                                  {"places", bytes_of("The International Space Station\nStratford-upon-Avon\n")},
                                                  {"things", bytes_of("Encyclopaedia\nChristmas pudding\nElectric toothbrush\nDog\n")},
                                                  {"easy-things", bytes_of("The Very Hungry Caterpillar\n")}});
  Navigator navigator;
  Engine engine(board, navigator);
  int number = 0;
  const auto shot = [&](const std::string &name) {
    char file[64];
    std::snprintf(file, sizeof file, "/describe-%02d-%s.bmp", ++number, name.c_str());
    save(*board.frame, folder + file);
  };

  const char *const names[] = {"Rowan", "Hazel", "Ash", "Bramble", "Cedar", "Elder", "Fern", "Gorse", "Holly", "Ivy", "Bartholomew Fotheringay-Phipps", "Maximilian-Alexander"};
  for (int seat = 0; seat < 6; ++seat) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, std::string("join ") + names[seat]);
  }
  board.say(1, "marshal"), board.tap(180, 180);  // The knob agrees that the first phone is the marshal.
  for (int seat = 6; seat < 12; ++seat) board.say(1, std::string("seat ") + names[seat]);

  shot("page");
  board.tap(180, 180);
  shot("nobody-paired");
  board.say(1, "game pair 10 11");
  shot("one-pair");
  for (int seat = 0; seat < 8; seat += 2) board.say(1, "game pair " + std::to_string(seat) + " " + std::to_string(seat + 1));
  shot("five-pairs-two-alone");
  board.say(1, "game pair 8 9");
  shot("six-pairs");

  go(board, 6), shot("pass-longest-name");
  board.touch(Gesture::hold, {180, 180}, {180, 180}), board.advance(400), shot("pass-taking");
  board.advance(300), shot("ready-longest-name");
  board.tap(180, 180), shot("get-ready"), board.advance(5500);  // The turn begins after its Get Ready.
  // Every word in the lists, and the clock as it runs down.
  for (int word = 0; word < 9; ++word) {
    shot("word");
    board.advance(4000);  // A tap at once after a new word counts for nothing.
    board.tap(180, 180);
  }
  board.touch(Gesture::west, {250, 180}, {100, 180}), shot("skipped");
  // A word that has shown for ten seconds has its skip pointed out, in two colours by turns.
  board.advance(11000), shot("stuck");
  board.advance(6000), shot("stuck-last-seconds");
  // With a marshal about, the turn's end sends the knob straight on, with what was scored.
  board.advance(60000), shot("over-pass");
  take(board), shot("ready");
  board.say(2, "age 1 7");
  board.tap(180, 180), board.advance(65500);
  take(board), shot("ready-easier");
  board.tap(180, 180), board.advance(5500), shot("word-easier");
  board.advance(60000), board.say(1, "game finish"), shot("final-scores");

  // One sits out, which leaves the longest name with no partner, so it is each for themselves.
  go(board, 6);
  board.say(1, "game out 11 1"), shot("five-pairs-one-alone");
  // Two left in play each for themselves, and with one there is no game.
  for (int seat = 2; seat < 11; ++seat) board.say(1, "game out " + std::to_string(seat) + " 1");
  shot("two");
  board.say(1, "game out 1 1"), shot("too-few");
  for (int seat = 1; seat < 11; ++seat) board.say(1, "game out " + std::to_string(seat) + " 0");

  // The marshal's page closes, so the knob gives the go-ahead. Nobody has said they are
  // ready, and the first tap says who.
  board.disconnect(1);
  shot("knob-gives-the-go-ahead");
  board.tap(180, 180), shot("not-ready");
  board.tap(180, 180), take(board), shot("ready-quizmaster");
  board.tap(180, 180), board.tap(180, 180), board.tap(180, 180);
  board.advance(65500), shot("over-alone");
  board.turn(1), shot("over-finishing"), board.turn(-1);
  board.tap(180, 180), shot("ready-same-quizmaster");
  board.tap(180, 180), board.advance(65500), board.turn(1), board.tap(180, 180), shot("final-scores-alone");
}

// The two leaderboards the engine draws (engine/scores.h) at their longest: a full table and
// whoever holds the knob, the longest name the table takes, and medals of every kind.
void leaderboards(const std::string &folder) {
  Scores scores;
  const auto report = [&](int best) {
    scores.score(Scores::knob, "Bartholomew Fotheringay-Phipps \xC3\xA9", best == 12 ? 123456 : 5);
    for (int seat = 0; seat < 12; ++seat) scores.score(seat, seat % 3 ? "Seat " + std::to_string(seat) : "Maximilian-Alexander the " + std::to_string(seat), seat == best ? 99 : 60 - seat);
    scores.scored(true);
  };
  for (int game = 0; game <= 12; ++game) report(game % 5 == 0 ? 12 : game);

  const auto frame = std::make_unique<Frame>();
  Canvas canvas(*frame);
  canvas.fill(rgb(14, 70, 38));
  leaderboard::draw_board(canvas, scores, 66, 266, white, leaderboard::gold);
  save(*frame, folder + "/leaderboard-long.bmp");
  canvas.fill(rgb(10, 22, 58));
  leaderboard::draw_evening(canvas, scores, 106, 316, white);
  save(*frame, folder + "/evening-long.bmp");

  // Who a go-ahead waits for, where they are the longest names and too many to fit.
  const char *const slow = "Bartholomew Fotheringay-Phipps, Maximilian-Alexander, Wilhelmina Woods-Featherstonehaugh, Hazel, Ash, Bramble, Cedar, Elder, Fern";
  draw_waiting(canvas, slow, true);
  save(*frame, folder + "/not-ready-long.bmp");
  draw_waiting(canvas, slow, false);
  save(*frame, folder + "/not-ready-by-the-marshal.bmp");

  // Stopping a game part way: carrying on chosen, and abandoning it.
  draw_stopping(canvas, false);
  save(*frame, folder + "/stopping.bmp");
  draw_stopping(canvas, true);
  save(*frame, folder + "/stopping-chosen.bmp");

  // A table that came back when the knob was switched on, and the battery's warnings.
  draw_returned(canvas, 12, false);
  save(*frame, folder + "/table-came-back.bmp");
  draw_returned(canvas, 1, true);
  save(*frame, folder + "/table-came-back-one.bmp");
  draw_low(canvas, {Power::Source::battery, 1});
  save(*frame, folder + "/battery-low.bmp");
  draw_low(canvas, {Power::Source::battery, 0});
  save(*frame, folder + "/battery-empty.bmp");
  // And what stays at the top of the glass once each is tapped away, here over a table that came back.
  draw_returned(canvas, 12, false);
  draw_mark(canvas, {Power::Source::battery, 1});
  save(*frame, folder + "/battery-low-mark.bmp");
  draw_returned(canvas, 12, false);
  draw_mark(canvas, {Power::Source::battery, 0});
  save(*frame, folder + "/battery-empty-mark.bmp");
  // The practice round: its question each way, the shortest and the longest thing it may say,
  // what next, and its mark over a game's screen.
  practice::draw_asking(canvas, true);
  save(*frame, folder + "/practice-ask.bmp");
  practice::draw_asking(canvas, false);
  save(*frame, folder + "/practice-ask-no.bmp");
  practice::draw_coach(canvas, "Tap.");
  save(*frame, folder + "/practice-coach-short.bmp");
  practice::draw_coach(canvas, "Whoever has the knob reads the question out, and every team writes an answer on its phone before the time is up.");
  save(*frame, folder + "/practice-coach.bmp");
  std::string longest;
  while (longest.size() < Practice::longest_coach) longest += longest.size() % 10 ? "mmmm " : "WWWW ";
  practice::draw_coach(canvas, longest.substr(0, Practice::longest_coach));
  save(*frame, folder + "/practice-coach-longest.bmp");
  for (int choice = 0; choice < 3; ++choice) practice::draw_over(canvas, choice), save(*frame, folder + "/practice-over-" + std::to_string(choice) + ".bmp");
  draw_returned(canvas, 12, false);
  practice::draw_tag(canvas);
  save(*frame, folder + "/practice-tag.bmp");
  // The "<" of a choice that a swipe to the right undoes, bright and dim (engine/back.h).
  for (const bool bright : {true, false}) {
    draw_returned(canvas, 12, false);
    draw_back(canvas, bright);
    save(*frame, folder + (bright ? "/back.bmp" : "/back-dim.bmp"));
  }
  draw_spent(canvas);
  save(*frame, folder + "/battery-spent.bmp");
}

// The welcome a knob was given: words alone, longer words, and words on a picture. Then the
// round once someone is at the table, the knob's question when someone asks to be the
// marshal, the joining codes the marshal asks for, and a game the marshal picked.
void modes(const std::string &folder) {
  const auto welcome = [&](const std::string &name, const std::string &words, bool pictured, bool bare = false) {
    FakeBoard board;
    board.files[welcome_words_path] = bytes_of(words);
    if (bare) board.files[welcome_bare_path] = bytes_of("1");
    if (pictured) placeholder("a gift", board.files[welcome_art_path]);
    Navigator navigator;
    Engine engine(board, navigator);
    save(*board.frame, folder + "/welcome-" + name + ".bmp");
  };
  welcome("short", "Merry Christmas, Ann!", false);
  welcome("long", "Happy Christmas to Ann and Bob, with love from all of us at number twelve. Pass it round, and enjoy!", false);
  welcome("pictured", "Merry Christmas, Ann!", true);
  welcome("pictured-long", "Happy Christmas to Ann and Bob, with love from all of us at number twelve.", true);
  // With the knob's own words left off: the picture alone, words on it, and words alone.
  welcome("bare-picture", "", true, true);
  welcome("bare-pictured", "Merry Christmas, Ann!", true, true);
  welcome("bare-words", "Merry Christmas, Ann!", false, true);

  // A clean knob's first instructions, a step at a time.
  {
    FakeBoard clean;
    clean.files.erase(accepted_path);
    Navigator navigator;
    Engine engine(clean, navigator);
    for (size_t step = 0; step < std::size(what_next); ++step) clean.turn(1), save(*clean.frame, folder + "/what-next-" + std::to_string(step + 1) + ".bmp");
  }

  FakeBoard board;
  board.net = {true, "Pass the Knob", "http://192.168.4.1", 2, false};
  board.files["games/tictactoe.pack"] = make_pack({{"title", file_bytes("games/tictactoe/title")},
                                                   {"description", file_bytes("games/tictactoe/description")},
                                                   {"players", file_bytes("games/tictactoe/players")},
                                                   {"game.wasm", bytes_of("x")}});
  board.files["games/yule.pack"] = make_pack({{"title", file_bytes("games/yule/title")}, {"players", file_bytes("games/yule/players")}, {"game.wasm", bytes_of("x")}});
  Navigator navigator;
  Engine engine(board, navigator);
  const int rowan = board.connect();
  board.say(rowan, "hello");
  board.say(rowan, "join Rowan");
  // Two phones with the page open and no name given yet, which the page after the Wi-Fi code counts.
  for (int looking = 0; looking < 2; ++looking) board.say(board.connect(), "hello");
  board.touch(Gesture::hold, {180, 180}, {180, 180});
  for (int page = 1, shown = 0; page <= 12 && board.shown != shown; ++page) {
    shown = board.shown;
    save(*board.frame, folder + "/gathering-" + std::to_string(page) + ".bmp");
    board.turn(1);
  }
  // The longest name the table takes asks first, and is refused with a twist.
  const int longest = board.connect();
  board.say(longest, "hello");
  board.say(longest, "join Maximilian-Alexander Fotheringay");
  board.tap(180, 180);  // The pass-on page.
  board.say(longest, "marshal");
  save(*board.frame, folder + "/marshal-asked-longest.bmp");
  board.turn(1);
  board.say(rowan, "marshal");
  save(*board.frame, folder + "/marshal-asked.bmp");
  board.tap(180, 180);
  board.say(rowan, "codes");
  save(*board.frame, folder + "/marshal-codes-1.bmp");
  board.turn(1);
  save(*board.frame, folder + "/marshal-codes-2.bmp");
  board.tap(180, 180);
  // A game too big for the two at the table, picked, with the page of one of them closed.
  board.disconnect(longest);
  board.say(rowan, "game pick yule");
  save(*board.frame, folder + "/gathering-picked.bmp");
  board.tap(180, 180);
  save(*board.frame, folder + "/gathering-picked-objection.bmp");
}

#include "screens_round.h"
#include "screens_cave.h"
#include "screens_startswith.h"
#include "screens_trivia.h"
#include "screens_pubquiz.h"
#include "screens_howmuch.h"
#include "screens_hotpotato.h"
#include "screens_safecracker.h"
#include "screens_somebody.h"
#include "screens_cracker.h"

}  // namespace

int main(int count, char **arguments) {
  if (count != 3) return std::fprintf(stderr, "usage: screens <folder> <folder the modules were built into>\n"), 2;
  walk(arguments[1], "own", {true, "Pass the Knob", "http://192.168.4.1", 0, false});
  walk(arguments[1], "own-joined", {true, "Pass the Knob", "http://192.168.4.1", 3, false});
  walk(arguments[1], "home", {false, "", "http://192.168.1.50", 0, true});
  powers(arguments[1]);
  update(arguments[1]);
  yule(arguments[1], arguments[2]);
  tictactoe(arguments[1], arguments[2]);
  horserace(arguments[1], arguments[2]);
  raptors(arguments[1], arguments[2]);
  describe(arguments[1], arguments[2]);
  startswith(arguments[1], arguments[2]);
  trivia(arguments[1], arguments[2]);
  pubquiz(arguments[1], arguments[2]);
  howmuch(arguments[1], arguments[2]);
  hotpotato_screens(arguments[1], arguments[2]);
  safecracker_screens(arguments[1], arguments[2]);
  somebody(arguments[1], arguments[2]);
  cracker(arguments[1], arguments[2]);
  credits(arguments[1]);
  leaderboards(arguments[1]);
  colossal_cave(arguments[1]);
  modes(arguments[1]);
}
