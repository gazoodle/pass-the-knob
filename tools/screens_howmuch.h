// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// How Much of a Knob?'s screens for tools/screens.cpp, which is too long to take them: a round
// for two with the longest names, begun with the spin for who scores first, the shortest behaviour and the longest, and the screens for
// too few people. Included inside that file's namespace.

void howmuch(const std::string &folder, const std::string &built) {
  const auto with = [&](const char *behaviours) {
    return make_pack({{"title", file_bytes("games/howmuch/title")},
                      {"description", file_bytes("games/howmuch/description")},
                      {"players", file_bytes("games/howmuch/players")},
                      {"game.wasm", file_bytes(built + "/howmuch.wasm")},
                      {"behaviours", bytes_of(behaviours)}});
  };
  int number = 0;
  const auto shot = [&](FakeBoard &board, const std::string &name) {
    char file[64];
    std::snprintf(file, sizeof file, "/howmuch-%02d-%s.bmp", ++number, name.c_str());
    save(*board.frame, folder + file);
  };
  const auto join = [](FakeBoard &board, const char *name) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, std::string("join ") + name);
  };
  const auto open = [](FakeBoard &board, Navigator &navigator) {
    while (navigator.page() != Navigator::Page::directory) board.turn(1);
    board.tap(180, 180);
  };

  // Nobody at the table: the game's page, the knob's objection, and the game waiting.
  {
    FakeBoard board;
    board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
    board.files["games/howmuch.pack"] = with("Hums\n");
    Navigator navigator;
    Engine engine(board, navigator);
    join(board, "Ash");
    open(board, navigator);
    shot(board, "page");
    board.tap(180, 180), shot(board, "objection");
    board.tap(180, 180), shot(board, "waiting");
  }

  // Two play a round: the shortest behaviour there is, then the longest a pack takes.
  for (const char *behaviours : {"Hums\n", "Starts the second layer of chocolates before the first is finished, WWWWWWWWWWWW\n"}) {
    const std::string length = behaviours[4] == '\n' ? "short" : "long";
    FakeBoard board;
    board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
    board.files["games/howmuch.pack"] = with(behaviours);
    Navigator navigator;
    Engine engine(board, navigator);
    join(board, length == "short" ? "Ash" : "Wolfeschlegelste");
    join(board, length == "short" ? "Fern" : "Maximilienne-Zoë");
    open(board, navigator);
    board.tap(180, 180);

    shot(board, length + "-spin");
    board.turn(1), board.advance(3600), shot(board, length + "-stopped");
    board.tap(180, 180), shot(board, length + "-reading");
    board.tap(180, 180), shot(board, length + "-rating");
    board.turn(length == "short" ? 5 : -5), shot(board, length + "-rating-at-an-end");
    board.tap(180, 180), shot(board, length + "-pass-to-guess");
    take(board), shot(board, length + "-guessing");
    board.turn(length == "short" ? 5 : -2), board.tap(180, 180), shot(board, length + "-reveal");
    board.tap(180, 180), board.tap(180, 180), board.tap(180, 180), take(board);
    board.turn(3), board.tap(180, 180), shot(board, length + "-reveal-last");
    board.tap(180, 180), shot(board, length + "-summary");
  }
}
