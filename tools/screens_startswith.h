// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Starts With...'s screens for tools/screens.cpp, which is too long to keep them. Included
// inside that file's namespace.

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
  const char *const names[] = {"Bartholomew Fogg", "Hazel", "Ash", "Bramble", "Cedar", "Elder", "Fern", "Gorse", "Holly", "Ivy", "Rowan", "Maximilian Smyth"};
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
  take(board);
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
