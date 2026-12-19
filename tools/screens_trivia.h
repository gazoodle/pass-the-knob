// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Trivia's screens for tools/screens.cpp, which is too long to take them: a game of ten
// questions with whoever holds the knob playing on it, and a break. Included inside that
// file's namespace.

void trivia(const std::string &folder, const std::string &built) {
  FakeBoard board;
  board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
  std::map<std::string, std::vector<uint8_t>> files = {{"title", file_bytes("games/trivia/title")},
                                                       {"description", file_bytes("games/trivia/description")},
                                                       {"players", file_bytes("games/trivia/players")},
                                                       {"game.wasm", file_bytes(built + "/trivia.wasm")},
                                                       {"categories", file_bytes(built + "/trivia/categories")}};
  const std::vector<uint8_t> &list = files["categories"];
  for (auto line = list.begin(); line != list.end(); line = std::find(line, list.end(), '\n') + 1) {
    const std::string name = "q-" + std::string(line, std::find(line, list.end(), '\t'));
    files[name] = file_bytes(built + "/trivia/" + name);
  }
  board.files["games/trivia.pack"] = make_pack(files);
  board.files["games/alpha.pack"] = make_pack({{"title", bytes_of("Alpha")}, {"game.wasm", bytes_of("x")}});
  Navigator navigator;
  Engine engine(board, navigator);
  save(*board.frame, folder + "/carousel-trivia.bmp");
  int number = 0;
  const auto shot = [&](const std::string &name) {
    char file[64];
    std::snprintf(file, sizeof file, "/trivia-%02d-%s.bmp", ++number, name.c_str());
    save(*board.frame, folder + file);
  };
  const auto tap = [&] { board.tap(180, 180); };

  // Nobody is the marshal, so the knob gives the go-aheads.
  for (const char *name : {"Wolfeschlegelste", "Hazel", "Ash"}) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, std::string("join ") + name);
  }
  shot("page");
  tap();
  shot("lobby");
  board.turn(-1);
  shot("lobby-ten");
  for (int phone = 1; phone <= 3; ++phone) board.say(phone, "ready 1");
  tap();

  for (int round = 0; round < 2; ++round) {
    shot("picking");
    board.turn(1 + round * 3);
    shot("picking-twisted");
    tap();
    for (int question = 0; question < 5; ++question) {
      const std::string which = std::to_string(round * 5 + question + 1);
      // Each question has its Get Ready, the engine's, and its "Go".
      if (round == 0 && question == 0) shot("get-ready"), board.advance(200), shot("get-ready-settled"), board.advance(2800), shot("go"), board.advance(500);
      else board.advance(3500);
      shot("asking-" + which);
      board.turn(1 + question);
      if (question == 1) board.advance(16000), shot("asking-last-seconds");
      if (question != 2) tap(), shot("answered-" + which);
      if (round == 0 && question == 3) board.touch(Gesture::hold, {180, 180}, {180, 180});
      board.advance(19500);
      shot("reveal-" + which);
      board.advance(6000);
      if (round == 0 && question == 3) {
        shot("break");
        for (int phone = 1; phone <= 3; ++phone) board.say(phone, "ready 1");
        tap();
      }
    }
  }
  shot("finished");
}
