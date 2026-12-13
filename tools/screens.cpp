// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Draws every page of the navigator into a folder as .bmp pictures, to look at without a knob.
// What is outside the round glass is painted grey. Run it with tools/screens.
#include <cstdio>
#include <string>
#include "../engine/engine.h"
#include "../engine/fake_board.h"
#include "../engine/navigator.h"

using namespace engine;

namespace {

void save(const Frame &frame, const std::string &path) {
  const int size = screen_size, bytes = size * size * 3;
  unsigned char header[54] = {'B', 'M'};
  const auto put = [&](int at, int value) {
    for (int byte = 0; byte < 4; ++byte) header[at + byte] = static_cast<unsigned char>(value >> (8 * byte));
  };
  put(2, 54 + bytes), put(10, 54), put(14, 40), put(18, size), put(22, -size), put(34, bytes);
  header[26] = 1, header[28] = 24;

  std::FILE *file = std::fopen(path.c_str(), "wb");
  if (!file) {
    std::perror(path.c_str());
    return;
  }
  std::fwrite(header, 1, sizeof header, file);
  for (int y = 0; y < size; ++y)
    for (int x = 0; x < size; ++x) {
      const uint16_t pixel = frame[y * size + x];
      const int dx = 2 * x - (size - 1), dy = 2 * y - (size - 1);
      const bool glass = dx * dx + dy * dy <= size * size;
      const unsigned char bgr[3] = {static_cast<unsigned char>(glass ? (pixel & 0x1F) << 3 : 128),
                                    static_cast<unsigned char>(glass ? ((pixel >> 5) & 0x3F) << 2 : 128),
                                    static_cast<unsigned char>(glass ? (pixel >> 11) << 3 : 128)};
      std::fwrite(bgr, 1, 3, file);
    }
  std::fclose(file);
}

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

  // The last page is the factory reset: its steps, then a try that is cancelled.
  const auto step = [&](const char *called) { save(*board.frame, folder + "/" + name + "-reset-" + called + ".bmp"); };
  board.tap(180, 180), step("1-tapped");
  board.tap(180, 180), step("2-armed");
  board.turn(-1), step("3-left");
  board.tap(180, 180), step("4-cancelled");
}

}  // namespace

int main(int count, char **arguments) {
  if (count != 2) return std::fprintf(stderr, "usage: screens <folder>\n"), 2;
  walk(arguments[1], "own", {true, "Pass the Knob", "http://192.168.4.1", 0, false});
  walk(arguments[1], "own-joined", {true, "Pass the Knob", "http://192.168.4.1", 3, false});
  walk(arguments[1], "home", {false, "Example Wi-Fi", "http://192.168.1.50", 0, true});
}
