// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Draws every page of the navigator, and every screen of the games, into a folder
// as .bmp pictures, to look at without a knob. What is outside the round glass is painted
// grey. Run it with tools/screens.
#include <cstdio>
#include <string>
#include "../engine/engine.h"
#include "../engine/fake_board.h"
#include "../engine/navigator.h"
#include "../engine/test_pack.h"
#include "picture.h"

using namespace engine;

namespace {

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
      for (int phone = 1; phone <= 12; ++phone) board.say(phone, "game go lr");
      if (ridden) board.turn(2), board.turn(-2);
      board.advance(200);
    }
  };

  for (const char *name : {"Rowan", "Hazel", "Ash", "Bramble", "Cedar", "Elder", "Fern", "Gorse", "Holly", "Ivy", "Juniper", "Maximilian-Alexander"}) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, std::string("join ") + name);
  }
  while (navigator.page() != Navigator::Page::directory) board.turn(1);
  board.tap(180, 180);
  shot("00-page");
  board.tap(180, 180);
  shot("01-lineup");
  board.say(1, "game name Wilhelmina Woods");
  shot("02-lineup-named");
  board.tap(180, 180), shot("03-countdown");
  board.advance(3000), shot("04-off");
  board.turn(2), shot("05-twist-left");
  for (int swing = 0; swing < 20; ++swing) board.turn(-2), board.turn(2);
  board.advance(200), shot("06-leading");
  run(true), shot("07-result-won");
  board.tap(180, 180), board.advance(3000);
  for (int phone = 1; phone <= 12; ++phone) board.say(phone, "game go lr");
  board.advance(200), shot("08-last");
  run(false), shot("09-result-last");
  board.tap(180, 180), board.advance(3000);
  run(true), shot("10-cup");
}

// The welcome a knob was given: words alone, longer words, and words on a picture. Then the
// round once someone is at the table, and a game the first at the table picked.
void modes(const std::string &folder) {
  const auto welcome = [&](const std::string &name, const std::string &words, bool pictured) {
    FakeBoard board;
    board.files[welcome_words_path] = bytes_of(words);
    if (pictured) placeholder("a gift", board.files[welcome_art_path]);
    Navigator navigator;
    Engine engine(board, navigator);
    save(*board.frame, folder + "/welcome-" + name + ".bmp");
  };
  welcome("short", "Merry Christmas, Ann!", false);
  welcome("long", "Happy Christmas to Ann and Bob, with love from all of us at number twelve. Pass it round, and enjoy!", false);
  welcome("pictured", "Merry Christmas, Ann!", true);
  welcome("pictured-long", "Happy Christmas to Ann and Bob, with love from all of us at number twelve.", true);

  FakeBoard board;
  board.net = {true, "Pass the Knob", "http://192.168.4.1", 2, false};
  board.files["games/tictactoe.pack"] = make_pack({{"title", file_bytes("games/tictactoe/title")},
                                                   {"description", file_bytes("games/tictactoe/description")},
                                                   {"players", file_bytes("games/tictactoe/players")},
                                                   {"game.wasm", bytes_of("x")}});
  Navigator navigator;
  Engine engine(board, navigator);
  const int rowan = board.connect();
  board.say(rowan, "hello");
  board.say(rowan, "join Rowan");
  for (int twist = 0; twist < 6; ++twist) board.turn(-1);
  for (int page = 1, shown = 0; board.shown != shown; ++page) {
    shown = board.shown;
    save(*board.frame, folder + "/gathering-" + std::to_string(page) + ".bmp");
    board.turn(1);
  }
  board.say(rowan, "game pick tictactoe");
  save(*board.frame, folder + "/gathering-picked.bmp");
  board.tap(180, 180);
  save(*board.frame, folder + "/gathering-picked-objection.bmp");
}

}  // namespace

int main(int count, char **arguments) {
  if (count != 3) return std::fprintf(stderr, "usage: screens <folder> <folder the modules were built into>\n"), 2;
  walk(arguments[1], "own", {true, "Pass the Knob", "http://192.168.4.1", 0, false});
  walk(arguments[1], "own-joined", {true, "Pass the Knob", "http://192.168.4.1", 3, false});
  walk(arguments[1], "home", {false, "", "http://192.168.1.50", 0, true});
  yule(arguments[1], arguments[2]);
  tictactoe(arguments[1], arguments[2]);
  horserace(arguments[1], arguments[2]);
  modes(arguments[1]);
}
