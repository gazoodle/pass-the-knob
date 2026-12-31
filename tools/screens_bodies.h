// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Heads, Bodies and Legs' screens for tools/screens.cpp: a round for three with the longest
// names, through every screen the dial shows, with a doodle on the wall. Included inside
// that file's namespace.

void bodies_screens(const std::string &folder, const std::string &built) {
  FakeBoard board;
  board.net = {true, "Pass the Knob", "http://192.168.4.1", 3, false};
  board.files["games/bodies.pack"] = make_pack({{"title", file_bytes("games/bodies/title")},
                                                {"description", file_bytes("games/bodies/description")},
                                                {"players", file_bytes("games/bodies/players")},
                                                {"game.wasm", file_bytes(built + "/bodies.wasm")}});
  Navigator navigator;
  Engine engine(board, navigator);
  int number = 0;
  const auto shot = [&](const std::string &name) {
    char file[64];
    std::snprintf(file, sizeof file, "/bodies-%02d-%s.bmp", ++number, name.c_str());
    save(*board.frame, folder + file);
  };
  // A sketch (games/bodies/game.h): an oval in this ink, and two lines down from it.
  const auto sketch = [](int ink) {
    static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    const auto point = [](double x, double y) {
      const int both = static_cast<int>(x) << 9 | static_cast<int>(y);
      return std::string{alphabet[both >> 12], alphabet[both >> 6 & 63], alphabet[both & 63]};
    };
    std::string all = std::to_string(ink);
    for (int step = 0; step <= 26; ++step) all += point(256 + 150 * std::cos(step / 4.0), 170 + 120 * std::sin(step / 4.0));
    all += "." + std::to_string(ink) + point(210, 280) + point(210, 383);
    return all + "." + std::to_string(ink) + point(300, 280) + point(300, 383);
  };
  std::vector<int> phones;
  for (const char *name : {"Wolfeschlegelste", "Maximilienne-Zoë", "WWWWWWWWWWWWWWWW"}) {
    phones.push_back(board.connect());
    board.say(phones.back(), "hello");
    board.say(phones.back(), std::string("join ") + name);
  }
  for (int taps = 0; taps < 4 && board.serving != "games/bodies.pack"; ++taps) board.tap(180, 180);
  shot("lobby");
  const auto go = [&] {
    for (const int phone : phones) board.say(phone, "ready 1");
    board.tap(180, 180);
  };
  go();
  board.advance(3600), shot("drawing");  // Past the Get Ready and its "Go".
  board.say(phones[2], "game draw " + sketch(1));
  board.say(phones[2], "game post " + sketch(4)), shot("drawing-doodle");
  for (int part = 0; part < 3; ++part) {
    for (size_t who = 0; who < phones.size(); ++who) board.say(phones[who], "game draw " + sketch(static_cast<int>(who) + part));
    if (part < 2) board.advance(3600);
  }
  shot("reveal-head");
  board.advance(2500), board.advance(2500), shot("reveal-legs");
  for (int paper = 1; paper < 3; ++paper) go(), board.advance(2500), board.advance(2500);
  go(), shot("voting");
  board.say(phones[0], "game vote 1"), shot("voting-one-in");
  board.say(phones[1], "game vote 2");
  board.say(phones[2], "game vote 1"), shot("result");
  board.say(phones[0], "game end"), shot("over");
}
