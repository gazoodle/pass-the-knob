// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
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
#include "picture.h"

using namespace engine;

namespace {

// The marshal, at the first phone, gives the table's go-ahead once every phone has said it is
// ready. A tap on the knob gives none while the marshal has a page open.
void go(FakeBoard &board, int phones) {
  for (int phone = 1; phone <= phones; ++phone) board.say(phone, "ready 1");
  board.say(1, "go");
}

// Twists through every page the navigator has on this network, saving each.
void walk(const std::string &folder, const std::string &name, const Network &network) {
  FakeBoard board;
  board.net = network;
  Navigator navigator;
  Engine engine(board, navigator);
  for (int page = 1, shown = 0; board.shown != shown; ++page) {
    shown = board.shown;
    save(*board.frame, folder + "/" + name + "-" + std::to_string(page) + ".bmp");
    std::printf("%s-%d %s\n", name.c_str(), page, navigator.code().c_str());
    board.turn(1);
  }

  // The last page is the About page, and the one before it the factory reset: its steps, then
  // a try that is cancelled.
  board.turn(-1);
  const auto step = [&](const char *called) { save(*board.frame, folder + "/" + name + "-reset-" + called + ".bmp"); };
  board.tap(180, 180), step("1-tapped");
  board.tap(180, 180), step("2-armed");
  board.turn(-1), step("3-left");
  board.tap(180, 180), step("4-cancelled");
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

  for (int twist = 0; twist < 3; ++twist) board.turn(1);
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

// The games level with tic-tac-toe on the card and then with nine games, which are marked by
// a ring, and a game of tic-tac-toe with each of its screens.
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

  board.turn(1), board.turn(1);
  board.tap(180, 180);
  shot("tictactoe-00-page");
  board.tap(180, 180);
  shot("tictactoe-01-start");
  take(0), shot("tictactoe-02-first-go");
  for (int cell = 1; cell < 9 && board.logged.back().find(" won") == std::string::npos && board.logged.back() != "A draw"; ++cell) take(cell);
  shot("tictactoe-03-over");
  board.touch(Gesture::hold, {180, 180}, {180, 180});

  for (int game = 1; game <= 8; ++game) board.put("games/more" + std::to_string(game) + ".pack", make_pack({{"title", bytes_of("Game " + std::to_string(game) + "\n")}, {"game.wasm", bytes_of("x")}}));
  shot("console-ring-last");
  for (int twist = 0; twist < 5; ++twist) board.turn(-1);
  shot("console-ring-fourth");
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
  while (navigator.page() != Navigator::Page::directory) board.turn(1);
  board.tap(180, 180);
  shot("00-page");
  board.tap(180, 180);
  shot("01-lineup");
  go(board, 12), shot("03-get-ready"), board.advance(2500), shot("03-get-ready-turning"), board.advance(2500), shot("03-go");
  board.advance(500), shot("04-off");
  board.turn(2), shot("05-twist-left");
  for (int swing = 0; swing < 20; ++swing) board.turn(-2), board.turn(2);
  board.advance(200), shot("06-leading");
  run(true), shot("07-result-won");
  go(board, 12), board.advance(3000);
  for (int phone = 1; phone <= 12; ++phone) board.say(phone, "game go lr");
  board.advance(200), shot("08-last");
  for (int swing = 0; swing < 14; ++swing) board.turn(-2), board.turn(2), board.advance(200);  // To the first hurdle.
  board.advance(200), shot("08-jump");
  run(false), shot("09-result-last");
  go(board, 12), board.advance(3000);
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
  while (navigator.page() != Navigator::Page::directory) board.turn(1);
  board.tap(180, 180), board.tap(180, 180);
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
  while (navigator.page() != Navigator::Page::directory) board.turn(1);
  board.tap(180, 180);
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
  board.tap(180, 180), shot("ready-longest-name");
  board.tap(180, 180), shot("get-ready"), board.advance(5500);  // The turn begins after its Get Ready.
  // Every word in the lists, and the clock as it runs down.
  for (int word = 0; word < 9; ++word) {
    shot("word");
    board.tap(180, 180);
    board.advance(word == 6 ? 20000 : 5000);
  }
  board.touch(Gesture::west, {250, 180}, {100, 180}), shot("skipped");
  board.advance(5000), shot("last-seconds");
  board.advance(60000), shot("over");
  go(board, 6), shot("pass");
  board.tap(180, 180), shot("ready");
  board.say(2, "age 1 7");
  board.tap(180, 180), board.advance(65500);
  go(board, 6), board.tap(180, 180), shot("ready-easier");
  board.tap(180, 180), board.advance(5500), shot("word-easier");
  board.advance(60000), board.say(1, "game finish"), shot("final-scores");

  // One sits out, which leaves the longest name with no partner, so it is each for themselves.
  go(board, 6);
  board.say(1, "game out 11 1"), shot("five-pairs-one-alone");
  // With only two left in, there is no game.
  for (int seat = 2; seat < 11; ++seat) board.say(1, "game out " + std::to_string(seat) + " 1");
  shot("too-few");
  for (int seat = 2; seat < 11; ++seat) board.say(1, "game out " + std::to_string(seat) + " 0");

  // The marshal's page closes, so the knob gives the go-ahead. Nobody has said they are
  // ready, and the first tap says who.
  board.disconnect(1);
  shot("knob-gives-the-go-ahead");
  board.tap(180, 180), shot("not-ready");
  board.tap(180, 180), board.tap(180, 180), shot("ready-quizmaster");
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

  // Stopping a game part way: carrying on chosen, and stopping, with the longest title a pack may have.
  draw_stopping(canvas, "Starts With...", false);
  save(*frame, folder + "/stopping.bmp");
  draw_stopping(canvas, "Wilhelmina's Would I Lie to Yule, the Boxing Day Edition Again", true);
  save(*frame, folder + "/stopping-long.bmp");
}

// The Cave pack has its own build. Show its dial views when it is available.
void colossal_cave(const std::string &folder) {
  auto pack = file_bytes("build/packs/colossal-cave.pack");
  if (pack.empty()) return;
  FakeBoard board;
  board.net = {false, "", "http://192.168.1.50", 0, true};
  board.files["games/colossal-cave.pack"] = std::move(pack);
  Navigator navigator;
  Engine engine(board, navigator);
  int number = 0;
  const auto shot = [&](const std::string &name) {
    char file[64];
    std::snprintf(file, sizeof file, "/cave-%02d-%s.bmp", ++number, name.c_str());
    save(*board.frame, folder + file);
  };
  const auto tap = [&]() { board.tap(180, 320); };
  const auto hold = [&]() { board.touch(Gesture::hold, {180, 180}, {180, 180}); };
  const auto swipe = [&]() { board.touch(Gesture::west, {250, 180}, {100, 180}); };
  // From the Interact list: the other actions, the last of which but one is typing.
  const auto type = [&](const std::string &words) {
    static const std::string keys = "abcdefghijklmnopqrstuvwxyz0123456789 -'";
    board.turn(-1), tap(), board.turn(-2), tap();
    int at = 0;
    for (const char letter : words) {
      const int want = 2 + static_cast<int>(keys.find(letter));
      board.turn(want - at), at = want, tap();
    }
    shot("keyboard");
    board.turn(-at), tap();
  };

  // The question the game opens with, the first room, and the room with things in it.
  board.turn(1), board.turn(1);
  board.tap(180, 180), board.tap(180, 180);
  shot("question");
  tap(), shot("room");
  hold(), shot("reading"), hold();
  tap(), shot("room-with-things");

  // Interact: a thing chosen by turning, what can be done with it, and one taken.
  swipe(), shot("interact");
  tap(), shot("thing");
  tap(), shot("taken");
  tap(), tap(), board.tap(162, 250), tap(), shot("thing-tapped-and-taken");

  // What is carried, and what can be done with one of them.
  board.turn(-2), tap(), shot("inventory");
  board.turn(1), tap(), board.turn(3), shot("inventory-thing");
  hold(), hold();

  // A magic word typed a letter at a time, darkness, and the lamp lit where the word is written.
  type("xyzzy"), shot("dark");
  swipe(), tap(), shot("lit");
  board.turn(1), shot("second-way");
  swipe(), board.turn(-1), tap(), board.turn(1), shot("other-actions-with-a-word");
  hold(), hold(), shot("reading-long");
  board.touch(Gesture::north, {180, 250}, {180, 100}), shot("reading-next-page");
  hold();

  // Leaving, and coming back to the choice of going on. Then a card that can't be written.
  board.turn(-1), tap(), board.turn(-1), tap();
  board.tap(180, 180), shot("kept");
  tap(), board.advance(1000), shot("continued");
  board.writable = false;
  tap(), shot("not-saved");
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
  for (int twist = 0; twist < 6; ++twist) board.turn(-1);
  for (int page = 1, shown = 0; board.shown != shown; ++page) {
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

// Starts With... with a full table of the longest names, through a round and to the scores:
// each screen of the dial, with the longest answer a box takes and one read out and caught.
void startswith(const std::string &folder, const std::string &built) {
  FakeBoard board;
  board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
  board.files["games/startswith.pack"] = make_pack({{"title", file_bytes("games/startswith/title")},
                                                    {"description", file_bytes("games/startswith/description")},
                                                    {"players", file_bytes("games/startswith/players")},
                                                    {"game.wasm", file_bytes(built + "/startswith.wasm")},
                                                    {"questions", file_bytes("games/startswith/questions")}});
  Navigator navigator;
  Engine engine(board, navigator);
  int number = 0;
  const auto shot = [&](const std::string &name) {
    char file[64];
    std::snprintf(file, sizeof file, "/startswith-%02d-%s.bmp", ++number, name.c_str());
    save(*board.frame, folder + file);
  };
  const auto tap = [&] { board.tap(180, 180); };
  const auto hold = [&] { board.touch(Gesture::hold, {180, 180}, {180, 180}); };

  // Everyone has a phone, which is the seat's number and one more.
  const char *const names[] = {"Bartholomew Fotheringay-Phipps", "Hazel", "Ash", "Bramble", "Cedar", "Elder", "Fern", "Gorse", "Holly", "Ivy", "Rowan", "Maximilian-Alexander"};
  for (const char *name : names) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, std::string("join ") + name);
  }
  board.say(1, "marshal"), board.tap(180, 180);  // The knob agrees that the first phone is the marshal.
  while (navigator.page() != Navigator::Page::directory) board.turn(1);
  tap();
  shot("page");
  tap();
  shot("sides");
  board.say(1, "game length 0");  // The long game, which has the most on every screen after.
  shot("sides-long");
  go(board, 12);
  shot("passing");
  tap();
  shot("spin");
  board.turn(2);
  shot("whirl");
  board.advance(2000);
  shot("letter");
  board.advance(3000);
  shot("writing");

  board.say(1, "game answer 0 Brian");
  board.say(2, "game answer 0 Brian");
  board.say(3, "game answer 0 Bartholomew the Great of Little Snoring");
  board.say(12, "game answer 0 Bri");
  board.say(4, "game answer 0 Bob");
  board.advance(173000);  // Seven seconds of the three minutes are left.
  shot("writing-last-seconds");
  hold();
  shot("menu");
  board.turn(1);
  shot("menu-second-line");
  hold();
  board.advance(7000);

  // The question as it stands, with the two who wrote "Brian" paired. Then the longest name
  // doubts the longest answer, and the last name says theirs is the same as Hazel's.
  shot("marking");
  board.say(1, "game challenge 0 2");
  shot("challenge");
  board.turn(1);
  shot("challenge-not-valid");
  tap();
  board.say(12, "game same 0 1");
  shot("same");
  board.turn(1);
  shot("same-yes");
  tap();
  shot("marking-decided");
  tap();
  shot("marked");
  hold();
  board.turn(1);
  shot("menu-after-writing");
  tap();
  shot("finished");
}

#include "screens_trivia.h"

}  // namespace

int main(int count, char **arguments) {
  if (count != 3) return std::fprintf(stderr, "usage: screens <folder> <folder the modules were built into>\n"), 2;
  walk(arguments[1], "own", {true, "Pass the Knob", "http://192.168.4.1", 0, false});
  walk(arguments[1], "own-joined", {true, "Pass the Knob", "http://192.168.4.1", 3, false});
  walk(arguments[1], "home", {false, "", "http://192.168.1.50", 0, true});
  yule(arguments[1], arguments[2]);
  tictactoe(arguments[1], arguments[2]);
  horserace(arguments[1], arguments[2]);
  raptors(arguments[1], arguments[2]);
  describe(arguments[1], arguments[2]);
  startswith(arguments[1], arguments[2]);
  trivia(arguments[1], arguments[2]);
  leaderboards(arguments[1]);
  colossal_cave(arguments[1]);
  modes(arguments[1]);
}
