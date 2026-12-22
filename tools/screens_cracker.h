// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Christmas Cracker's screens for tools/screens.cpp: the question of charades, then crackers
// are pulled until each kind has been out, with the longest of each that a pack takes, and
// each is drawn with its second half where it has one, then the joke that ends every
// cracker, and then the knob being passed on. Included inside that file's namespace.

void cracker(const std::string &folder, const std::string &built) {
  const auto question = [](std::string line) { return line.resize(255, ' '), line + "\n"; };
  FakeBoard board;
  board.net = {false, "", "http://192.168.1.50", 0, true};
  board.files["games/cracker.pack"] = make_pack(
      {{"title", file_bytes("games/cracker/title")},
       {"description", file_bytes("games/cracker/description")},
       {"players", file_bytes("games/cracker/players")},
       {"game.wasm", file_bytes(built + "/cracker.wasm")},
       {"categories", bytes_of("general\tGeneral knowledge\t1\n")},
       {"q-general", bytes_of(question("In which year did the first Christmas card go on sale in London, printed for Sir Henry Cole and sold at a shilling?\tEighteen forty-three, so\tSeventeen ninety-nine, so\tNineteen hundred and one\tEighteen sixty-six, then"))},
       {"charades", bytes_of("play|Joseph and the Amazing Technicolor Dreamcoat\n")},
       {"words", bytes_of("Buckingham Palace\n")},
       {"jokes", bytes_of("What do you get if you cross a snowman with a vampire who has lost his scarf in the wind?|Frostbite, and a very cold neck, and no scarf to speak of.\n")},
       {"decrees", bytes_of("Thank the person who passes you the knob as if you’ve won an award.\n")},
       {"votes", bytes_of("Snow on Christmas Day|Sunshine on Christmas Day\n")}});
  Navigator navigator;
  Engine engine(board, navigator);
  for (int taps = 0; taps < 4 && board.serving != "games/cracker.pack"; ++taps) board.tap(180, 180);
  save(*board.frame, folder + "/cracker-charades.bmp");
  board.turn(1);
  save(*board.frame, folder + "/cracker-charades-in.bmp");
  board.tap(180, 180);

  for (int pulled = 0; pulled < 6; ++pulled) {
    std::string kind;
    for (const std::string &line : board.logged)
      if (line.rfind("Cracker ", 0) == 0) kind = line.substr(line.rfind(' ') + 1);
    save(*board.frame, folder + "/cracker-" + kind + ".bmp");
    if (kind == "trivia" || kind == "fish") {
      if (kind == "fish") board.turn(1); else board.tap(180, 180);
      save(*board.frame, folder + "/cracker-" + kind + "-second.bmp");
    }
    if (kind == "charade" || kind == "describe") {
      board.advance(3000);  // Half of the time it is shown for, so the ring is half gone.
      save(*board.frame, folder + "/cracker-" + kind + "-reading.bmp");
      board.advance(4000);  // The blind is down.
      save(*board.frame, folder + "/cracker-" + kind + "-hidden.bmp");
    }
    board.tap(180, 180);
    if (!pulled) save(*board.frame, folder + "/cracker-joke.bmp");
    board.tap(180, 180);
    if (!pulled) save(*board.frame, folder + "/cracker-joke-second.bmp");
    board.tap(180, 180);
    if (!pulled) save(*board.frame, folder + "/cracker-pass-on.bmp");
    board.touch(Gesture::hold, {180, 180}, {180, 180});
    board.advance(take_ms / 2);
    if (!pulled) save(*board.frame, folder + "/cracker-pass-on-taking.bmp");
    board.advance(take_ms);
    board.touch(Gesture::released, {180, 180}, {180, 180});
  }
}
