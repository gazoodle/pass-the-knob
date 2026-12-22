// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The navigator's round for tools/screens.cpp, which is too long to keep it: every page on a
// network, the factory reset's steps, and an update's page. Included inside that file's
// namespace.

// Twists through every page the navigator has on this network, saving each.
void walk(const std::string &folder, const std::string &name, const Network &network) {
  FakeBoard board;
  board.net = network;
  Navigator navigator;
  Engine engine(board, navigator);
  for (int page = 1, shown = 0; board.shown != shown; ++page) {
    shown = board.shown;
    save(*board.frame, folder + "/" + name + "-" + std::to_string(page) + ".bmp");
    std::printf("%s-%d %s\n", name.c_str(), page, navigator.code().c_str());
    board.turn(1);
  }

  // The last page is the About page, and the one before it the factory reset: its steps, then
  // a try that is cancelled.
  board.turn(-1);
  const auto step = [&](const char *called) { save(*board.frame, folder + "/" + name + "-reset-" + called + ".bmp"); };
  board.tap(180, 180), step("1-tapped");
  board.tap(180, 180), step("2-armed");
  board.turn(-1), step("3-left");
  board.tap(180, 180), step("4-cancelled");
}

// The About page with each thing a board can say of its power.
void powers(const std::string &folder) {
  FakeBoard board;
  board.net = {false, "", "http://192.168.1.50", 0, true};
  Navigator navigator;
  Engine engine(board, navigator);
  for (int shown = -1; board.shown != shown;) shown = board.shown, board.turn(1);

  const std::pair<const char *, Power> cases[] = {{"usb", {Power::Source::usb, 0}},     {"4", {Power::Source::battery, 4}},
                                                  {"3", {Power::Source::battery, 3}},   {"2", {Power::Source::battery, 2}},
                                                  {"1", {Power::Source::battery, 1}},   {"0", {Power::Source::battery, 0}},
                                                  {"unknown", {}}};
  for (const auto &[called, power] : cases) {
    board.power = power;
    board.turn(-1), board.turn(1);
    save(*board.frame, folder + "/about-power-" + called + ".bmp");
  }
}

// An update's page (board.h's Update), with the most the board can say is new, then its steps,
// an install under way, and one that failed.
void update(const std::string &folder) {
  FakeBoard board;
  board.net = {false, "", "http://192.168.1.50", 0, true};
  Navigator navigator;
  Engine engine(board, navigator);
  const auto shot = [&](const char *called) { save(*board.frame, folder + "/update-" + called + ".bmp"); };

  board.offer({"Knob OS, the second chip, the knob's pages and 12 games", "", false, "2026.12.10-b100", -1});
  board.turn(1), shot("1-all");
  board.offer({"1 game", "", false, "2026.12.2", -1}), shot("2-one-game");
  board.tap(180, 180), board.tap(180, 180), shot("3-armed");
  board.turn(1), shot("4-cancelled");
  board.tap(180, 180), board.tap(180, 180), board.turn(-1), board.turn(1), shot("5-begun");
  board.offer({"1 game", "Downloading", true, "2026.12.2", 0}), shot("6-downloading-0");
  board.offer({"1 game", "Downloading", true, "2026.12.2", 47}), shot("6-downloading-47");
  board.offer({"1 game", "Installing", true, "2026.12.2", 100}), shot("6-installing-100");
  board.offer({"1 game", "Restarting", true, "2026.12.2", -1}), shot("6-restarting");
  board.offer({"1 game", "Not updated: the release couldn't be reached. Nothing was changed.", false, "2026.12.2", -1}), shot("7-failed");

  // Another knob on a cable, to be made a clone of this one (os/main/clone.cpp has the words).
  const std::string other = "Another Knob is on the cable. Everything on it will be replaced";
  board.offer({other, "", false, "", -1, true}), shot("8-clone");
  board.tap(180, 180), board.tap(180, 180), board.turn(-1), board.turn(1), shot("8-clone-begun");
  board.offer({other, "Waiting for the new Knob to start", true, "", -1, true}), shot("8-clone-waiting");
  board.offer({other, "Filling the card", true, "", 47, true}), shot("8-clone-filling-47");
  board.offer({other, "Cloned. Unplug the new Knob", false, "", -1, true}), shot("8-cloned");
  board.offer({other, "Not cloned: the other Knob's card hasn't room for what is on this one", false, "", -1, true}), shot("8-clone-failed");
}
