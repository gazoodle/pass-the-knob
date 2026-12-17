// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Pub Quiz's screens for tools/screens.cpp, which is too long to take them: two rounds for
// three teams, with answers for the quizmaster to rule on, and the game ended from the dial.
// Included inside that file's namespace.

void pubquiz(const std::string &folder, const std::string &built) {
  FakeBoard board;
  board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
  std::map<std::string, std::vector<uint8_t>> files = {{"title", file_bytes("games/pubquiz/title")},
                                                       {"description", file_bytes("games/pubquiz/description")},
                                                       {"players", file_bytes("games/pubquiz/players")},
                                                       {"game.wasm", file_bytes(built + "/pubquiz.wasm")},
                                                       {"categories", file_bytes(built + "/pubquiz/categories")}};
  const std::vector<uint8_t> &list = files["categories"];
  for (auto line = list.begin(); line != list.end(); line = std::find(line, list.end(), '\n') + 1) {
    const std::string name = "q-" + std::string(line, std::find(line, list.end(), '\t'));
    files[name] = file_bytes(built + "/pubquiz/" + name);
  }
  board.files["games/pubquiz.pack"] = make_pack(files);
  Navigator navigator;
  Engine engine(board, navigator);
  int number = 0, asked = 0;
  const auto shot = [&](const std::string &name) {
    char file[64];
    std::snprintf(file, sizeof file, "/pubquiz-%02d-%s.bmp", ++number, name.c_str());
    save(*board.frame, folder + file);
  };
  const auto tap = [&] { board.tap(180, 180); };
  const auto answer = [&](int phone, const std::string &words) { board.say(phone, "game answer " + std::to_string(asked) + " " + words); };

  // Nobody is the marshal, so the knob gives the go-aheads.
  for (const char *name : {"Wolfeschlegelste", "Quizzy Rascals", "Ash"}) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, std::string("join ") + name);
  }
  while (navigator.page() != Navigator::Page::directory) board.turn(1);
  tap();
  shot("page");
  tap();
  shot("lobby");
  board.turn(1);
  shot("lobby-longer");
  board.turn(-1);
  for (int phone = 1; phone <= 3; ++phone) board.say(phone, "ready 1");
  tap();

  for (int round = 0; round < 2; ++round) {
    shot("pass");
    take(board);
    shot("picking");
    board.turn(1 + round * 3);
    shot("picking-twisted");
    tap();
    for (int question = 0; question < 3; ++question) {
      const std::string which = std::to_string(++asked);
      shot("reading-" + which);
      tap();
      shot("huddle-" + which);
      // The first question has the longest answer a phone can send and a short one, both
      // for the quizmaster to rule on. The second runs to its last seconds.
      if (asked == 1) answer(1, "Wolfeschlegelsteinhausen in the snow, I think"), answer(2, "Um"), shot("huddle-two-in");
      if (asked == 2) board.advance(56000), shot("huddle-last-seconds");
      board.advance(60000);
      shot("clue-" + which);
      if (asked == 1) answer(2, "A second go");
      board.advance(45000);
      if (asked == 1) {
        shot("marking");
        board.turn(1);
        shot("marking-right");
        tap();
        shot("marking-second");
        tap();
        shot("marking-after-the-clue");
        tap();
      }
      shot("reveal-" + which);
      tap();
    }
  }
  shot("pass-on");
  take(board);
  for (int twist = 0; twist < 40; ++twist) board.turn(1);
  shot("picking-end");
  tap();
  shot("finished");
}
