// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Safecracker's screens for tools/screens.cpp, which is too long to take them: three with the
// longest names play a safe that is pocketed and its thief named, one that is shared, one
// that the alarm ends, and the scores, and then a thief who gets away. Included inside that
// file's namespace.

uint32_t safecracker_counter = 0;
uint32_t safecracker_dice() { return safecracker_counter++; }

void safecracker_screens(const std::string &folder, const std::string &built) {
  using safecracker::numbers;
  int number = 0;
  const auto shot = [&](FakeBoard &board, const std::string &name) {
    char file[64];
    std::snprintf(file, sizeof file, "/safecracker-%02d-%s.bmp", ++number, name.c_str());
    save(*board.frame, folder + file);
  };

  struct Table {
    FakeBoard board;
    Navigator navigator;
    Engine engine;
    safecracker::Game safe;  // The safe the module makes, worked out from the board's numbers.
    int at = 0;

    // The game is on the card before the engine first looks at it.
    explicit Table(std::vector<uint8_t> pack) : engine(carded(std::move(pack)), navigator) {}
    FakeBoard &carded(std::vector<uint8_t> pack) {
      board.net = {true, "Pass the Knob", "http://192.168.4.1", 1, false};
      board.files["games/safecracker.pack"] = std::move(pack);
      return board;
    }
    void join(const char *name) {
      const int phone = board.connect();
      board.say(phone, "hello");
      board.say(phone, std::string("join ") + name);
    }
    void expect() {
      safecracker_counter = board.next_random;
      safe.begin(3, 0, safecracker_dice);
      at = 0;
    }
    void tap() { board.tap(180, 300); }
    // Dials the wheels from one up to another.
    void dial(int wheels, int from = 0) {
      for (int wheel = from; wheel < wheels; ++wheel) {
        const int way = safecracker::Dial::way(wheel), far = ((safe.combination[wheel] - at) * way % numbers + numbers) % numbers;
        for (int step = 0; step < (far ? far : numbers); ++step) board.turn(way);
        at = safe.combination[wheel];
      }
    }
    void idle() { tap(), board.advance(safecracker::turn_ms); }
  };
  const auto pack = [&] {
    return make_pack({{"title", file_bytes("games/safecracker/title")},
                      {"description", file_bytes("games/safecracker/description")},
                      {"players", file_bytes("games/safecracker/players")},
                      {"game.wasm", file_bytes(built + "/safecracker.wasm")}});
  };
  const auto set_up = [&](Table &table) {
    table.join("Wolfeschlegelste"), table.join("Maximilienne-Zoë"), table.join("Bo");
    table.board.tap(180, 180);
    table.board.turn(1), table.board.advance(3600);
    table.expect();
    table.tap();
  };

  {
    Table table(pack());
    set_up(table);
    shot(table.board, "ready");
    table.tap(), shot(table.board, "cracking");
    table.tap(), shot(table.board, "locked");
    table.dial(2), table.board.turn(1), table.at = (table.at + 1) % numbers, shot(table.board, "third-wheel");
    table.dial(3, 2), table.tap(), shot(table.board, "choosing");
    table.board.turn(1), shot(table.board, "choosing-pocket");
    table.board.turn(1), shot(table.board, "choosing-share");
    table.board.turn(1), table.board.advance(700), table.tap(), shot(table.board, "pocketed");
    table.board.advance(safecracker::turn_ms), shot(table.board, "pass");

    take(table.board), table.tap();
    table.dial(3), table.tap(), shot(table.board, "empty");
    table.tap(), shot(table.board, "empty-sure");
    table.tap(), shot(table.board, "caught");

    table.expect(), table.tap(), shot(table.board, "pass-next-safe");
    take(table.board), table.tap();
    table.dial(3), table.tap(), table.board.advance(700), table.board.tap(108, 214), shot(table.board, "opened");

    table.expect(), table.tap();
    for (int turn = 0; turn < 9; ++turn) take(table.board), table.idle();
    shot(table.board, "alarm");
    table.tap(), shot(table.board, "over");
  }
  {
    Table table(pack());
    set_up(table);
    table.tap(), table.dial(3), table.tap();
    table.board.turn(1), table.board.advance(700), table.tap();
    table.board.advance(safecracker::turn_ms);
    for (int turn = 0; turn < 3; ++turn) take(table.board), table.idle();
    shot(table.board, "alarm-and-gone");
    table.board.turn(1), table.tap(), table.tap(), shot(table.board, "got-away");
  }
}
