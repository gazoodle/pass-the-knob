// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Hot Potato's screens for tools/screens.cpp, which is too long to take them: one person
// alone through every kind of task, two with the longest names from the spin for who goes
// first to the scores, and a table of twelve. Included inside that file's namespace, which
// has included the game's rules, so that each task can be done to reach the next.

void hotpotato_screens(const std::string &folder, const std::string &built) {
  using hotpotato::Kind;
  using hotpotato::Task;
  const auto pack = [&] {
    return make_pack({{"title", file_bytes("games/hotpotato/title")},
                      {"description", file_bytes("games/hotpotato/description")},
                      {"players", file_bytes("games/hotpotato/players")},
                      {"game.wasm", file_bytes(built + "/hotpotato.wasm")}});
  };
  int number = 0;
  const auto shot = [&](FakeBoard &board, const std::string &name) {
    char file[64];
    std::snprintf(file, sizeof file, "/hotpotato-%02d-%s.bmp", ++number, name.c_str());
    save(*board.frame, folder + file);
  };
  const auto join = [](FakeBoard &board, const std::string &name) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, "join " + name);
  };
  const auto tap = [](FakeBoard &board) { board.tap(180, 180); };
  // How many lines of the log say this: a fuse going off, or the game being over.
  const auto logged = [](const FakeBoard &board, const std::string &part) {
    return std::count_if(board.logged.begin(), board.logged.end(), [&](const std::string &line) { return line.find(part) != std::string::npos; });
  };
  // Time passes until the next fuse goes off, however many hands the knob goes through.
  const auto bang = [&](FakeBoard &board) {
    const auto before = logged(board, "The fuse went off");
    for (int step = 0; step < 2000 && logged(board, "The fuse went off") == before; ++step) board.advance(100);
  };
  const char *const kinds[] = {"dial", "taps", "swipes", "spots", "wind", "hands-off"};
  // Does one step of a task, or all that is left of it.
  const auto work = [&](FakeBoard &board, Task &task, bool all) {
    if (task.kind == Kind::dial) task.need = 1;
    do {
      if (task.kind == Kind::dial) {
        if (task.at != task.to) board.turn(task.to - task.at), task.at = task.to;
        else tap(board), task.done = 1;
      } else if (task.kind == Kind::taps) {
        tap(board), ++task.done;
      } else if (task.kind == Kind::swipes) {
        board.touch(static_cast<Gesture>(static_cast<int>(Gesture::north) + task.step[task.done]), {180, 180}, {180, 180}), ++task.done;
      } else if (task.kind == Kind::spots) {
        board.tap(180 + hotpotato::spot_across[task.step[task.done]], 180 + hotpotato::spot_down[task.step[task.done]]), ++task.done;
      } else if (task.kind == Kind::wind && !all) {
        board.turn(task.way * (task.need / 2)), task.done = task.need / 2;
      } else if (task.kind == Kind::wind) {
        // Exactly the clicks that are left, back if it turns back, and a rest on the last.
        board.turn(task.way * (task.need - task.done));
        if (task.then > 0) board.turn(-task.way * task.then);
        board.advance(hotpotato::rest_ms), task.done = task.need;
      } else {
        board.advance(all ? hotpotato::hands_off_ms : hotpotato::hands_off_ms / 2), task.done = task.need = all;
      }
    } while (all && task.done < task.need);
  };

  // One person alone, with nobody at the table: the game's page, then each kind of task as it
  // is set and part done, the time running out, and the best kept.
  {
    FakeBoard board;
    board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
    board.files["games/hotpotato.pack"] = pack();
    Navigator navigator;
    Engine engine(board, navigator);
    shot(board, "page");
    tap(board), shot(board, "alone");

    int last = -1;
    uint32_t scattered = 0;
    const auto next = [&] {
      Task task = Task::dealt(board.next_random, last, 0);
      last = static_cast<int>(task.kind);
      return task;
    };
    Task task = next();
    tap(board);
    for (int done = 0; done < 14; ++done) {
      const std::string kind = kinds[static_cast<int>(task.kind)];
      shot(board, "alone-" + kind);
      work(board, task, false), shot(board, "alone-" + kind + "-part-done");
      board.next_random = ++scattered * 2654435761u;
      Task after = next();
      if (task.kind == Kind::wind) {
        // A click too far, then every click of it, with the turn back where there is one.
        const std::string twist = task.then > 0 ? "alone-wind-and-back" : "alone-wind";
        board.turn(task.way * (task.need - task.done + 1)), shot(board, twist + "-too-far");
        board.turn(task.way * task.need), shot(board, twist + (task.then > 0 ? "-now-back" : "-hold-it"));
        if (task.then > 0) board.turn(-task.way * task.then), shot(board, twist + "-hold-it");
        board.advance(hotpotato::rest_ms);
      } else {
        work(board, task, true);
      }
      task = after;
    }
    board.advance(hotpotato::solo_ms), shot(board, "alone-best-yet");
    tap(board), shot(board, "alone-again");
    tap(board), board.advance(hotpotato::solo_ms + hotpotato::hands_off_ms), shot(board, "alone-not-the-best");
    tap(board);
    board.turn(1);
    shot(board, "pass-ready");
    Task first = Task::dealt(board.next_random + 1, -1, 0);
    tap(board);
    work(board, first, true);
    shot(board, "pass-count");
    board.advance(hotpotato::beats * hotpotato::beat_ms + hotpotato::fuse_longest_ms + hotpotato::settle_ms);
    shot(board, "pass-bang");
  }

  // Two with the longest names there can be: the spin, the names, a fuse, the count as the
  // knob changes hands, and bangs until one of them has no lives.
  {
    FakeBoard board;
    board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
    board.files["games/hotpotato.pack"] = pack();
    Navigator navigator;
    Engine engine(board, navigator);
    join(board, "Wolfeschlegelste"), join(board, "Maximilienne-Zoë");
    tap(board), shot(board, "spin");
    board.turn(1), board.advance(700), shot(board, "spinning");
    board.advance(3600), shot(board, "stopped");
    board.turn(1), shot(board, "stopped-next-name");
    tap(board), shot(board, "light-the-fuse");

    Task task = Task::dealt(board.next_random + 1, -1, 0);
    tap(board), shot(board, "task");
    work(board, task, true), shot(board, "hand-it-on-3");
    board.advance(hotpotato::beat_ms), shot(board, "hand-it-on-2");
    board.advance(hotpotato::beat_ms), shot(board, "hand-it-on-1");
    while (!logged(board, "so the game is over")) {
      bang(board), shot(board, "bang");
      board.advance(hotpotato::settle_ms), shot(board, "bang-settled");
      tap(board), shot(board, "after-bang");
      tap(board);
    }
  }

  // Twelve at the table: the shortest name is chosen, and the scores once someone is out.
  {
    FakeBoard board;
    board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
    board.files["games/hotpotato.pack"] = pack();
    Navigator navigator;
    Engine engine(board, navigator);
    for (const char *name : {"Al", "Wolfeschlegelste", "Bo", "Maximilienne-Zoë", "Cy", "Di", "Ed", "Flo", "Gus", "Hal", "Ivy", "Jo"}) join(board, name);
    tap(board);
    board.turn(1), board.advance(3600), shot(board, "twelve-stopped");
    tap(board), shot(board, "twelve-light-the-fuse");
    while (!logged(board, "so the game is over")) {
      tap(board);
      bang(board);
      board.advance(hotpotato::settle_ms);
      tap(board);
    }
    shot(board, "twelve-scores");
  }
}
