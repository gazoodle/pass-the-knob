// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Colossal Cave's screens for tools/screens.cpp, which is too long to keep them. Included
// inside that file's namespace.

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
