// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Shove Off's screens for tools/screens.cpp, which is too long to take them: its start, the
// first level as it begins, with its piece held, and done, and then the last and busiest level, walked
// to, held and with a move to take back. Included inside that file's namespace.

void shoveoff_screens(const std::string &folder, const std::string &built) {
  int number = 0;
  const auto shot = [&](FakeBoard &board, const std::string &name) {
    char file[64];
    std::snprintf(file, sizeof file, "/shoveoff-%02d-%s.bmp", ++number, name.c_str());
    save(*board.frame, folder + file);
  };
  // With its pictures for the dial, as make-art made them (tools/screens).
  std::map<std::string, std::vector<uint8_t>> files{{"title", file_bytes("games/shoveoff/title")},
                                                     {"description", file_bytes("games/shoveoff/description")},
                                                     {"players", file_bytes("games/shoveoff/players")},
                                                     {"game.wasm", file_bytes(built + "/shoveoff.wasm")}};
  // Not <filesystem>, whose std::quoted is taken for the engine's quoted() in its headers.
  const std::unique_ptr<DIR, int (*)(DIR *)> folder_of(opendir((built + "/shoveoff").c_str()), closedir);
  for (const dirent *entry = folder_of ? readdir(folder_of.get()) : nullptr; entry; entry = readdir(folder_of.get())) {
    const std::string name = entry->d_name;
    if (name.size() > 4 && name.compare(name.size() - 4, 4, ".565") == 0) files[name] = file_bytes(built + "/shoveoff/" + name);
  }
  const auto pack = make_pack(files);

  for (const char *const reached : {"", "39"}) {
    FakeBoard board;
    Navigator navigator;
    board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
    board.files["games/shoveoff.pack"] = pack;
    if (*reached) board.files["state/shoveoff/reached"] = bytes_of(reached);
    Engine engine(board, navigator);
    board.tap(180, 180);
    if (!*reached) shot(board, "ready");
    board.tap(180, 180);

    if (!*reached) {
      shot(board, "first");
      board.tap(134, 180);
      shot(board, "first-held");
      board.turn(4);
      shot(board, "first-done");
      continue;
    }
    shot(board, "last");
    board.tap(180, 30);
    shot(board, "last-held");
    board.tap(180, 30);
    shot(board, "last-held-turned");
    board.turn(1), board.turn(-1);
    shot(board, "last-moved");
  }
}
