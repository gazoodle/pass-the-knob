// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Well, Somebody Did's screens for tools/screens.cpp: too few at the table, then a round for
// three with the longest question, through every screen it shows, a reveal of each kind and the
// summary. Included inside that file's namespace.

void somebody(const std::string &folder, const std::string &built) {
  FakeBoard board;
  board.net = {true, "Pass the Knob", "http://192.168.4.1", 3, false};
  board.files["games/somebody.pack"] = make_pack({{"title", file_bytes("games/somebody/title")},
                                                  {"description", file_bytes("games/somebody/description")},
                                                  {"players", file_bytes("games/somebody/players")},
                                                  {"game.wasm", file_bytes(built + "/somebody.wasm")},
                                                  {"questions", bytes_of("answered a quiz question aloud at the television, wrongly, with great confidence\n")}});
  Navigator navigator;
  Engine engine(board, navigator);
  int number = 0;
  const auto shot = [&](const std::string &name) {
    char file[64];
    std::snprintf(file, sizeof file, "/somebody-%02d-%s.bmp", ++number, name.c_str());
    save(*board.frame, folder + file);
  };
  std::vector<int> phones;
  for (const char *name : {"Wolfeschlegelste", "Maximilienne-Zoë"}) {
    phones.push_back(board.connect());
    board.say(phones.back(), "hello");
    board.say(phones.back(), std::string("join ") + name);
  }
  for (int taps = 0; taps < 4 && board.serving != "games/somebody.pack"; ++taps) board.tap(180, 180);
  shot("waiting");

  phones.push_back(board.connect());
  board.say(phones.back(), "hello");
  board.say(phones.back(), "join Bartholomew Rex");
  shot("lobby");
  board.tap(180, 180), shot("asking");
  board.say(phones[0], "game yes");
  board.say(phones[1], "game no");
  shot("asking-two-in");
  board.say(phones[2], "game yes");
  shot("guessing");
  board.turn(2), shot("guessing-two");
  board.tap(180, 180), shot("reveal-spot-on");

  // The rest of the round, with a reveal of nobody and one of everybody, and the summary.
  for (int question = 1; question < 8; ++question) {
    board.tap(180, 180);
    for (const int phone : phones) board.say(phone, question == 1 ? "game no" : "game yes");
    board.turn(question == 1 ? 2 : 0);
    board.tap(180, 180);
    if (question == 1) shot("reveal-nobody");
    if (question == 2) shot("reveal-everybody");
  }
  board.tap(180, 180), shot("summary");
}
