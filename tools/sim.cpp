// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The engine on this computer, standing in for a knob: tools/sim runs it under tools/sim.mjs,
// which is its web server. The card is a folder of packs. What people do comes in as lines on
// the standard input, and what the engine does to the board goes out as lines:
//   in   time <ms> | turn <detents> | tap <x> <y> | hold <x> <y> | open | say <phone> <text> | close <phone>
//        | put <path on the card> <the file on this computer>
//   out  opened <phone> | send <phone> <text> | drop <phone> | frame | serve <pack> | click
//        | wake <ms or never> | log <sentence>
#include <iostream>
#include <random>
#include <sstream>
#include "../engine/engine.h"
#include "../engine/fake_board.h"
#include "../engine/navigator.h"
#include "../engine/test_pack.h"
#include "picture.h"

using namespace engine;

namespace {

struct SimBoard : FakeBoard {
  std::string picture;  // Where each frame is saved.

  void show(const Frame &frame) override {
    save(frame, picture);
    std::cout << "frame\n";
  }
  void click(Click) override { std::cout << "click\n"; }
  bool send(int phone, std::string_view message) override {
    if (!FakeBoard::send(phone, message)) return false;
    sent[phone].clear();  // Nothing here looks back at them.
    std::cout << "send " << phone << ' ' << message << '\n';
    return true;
  }
  void drop(int phone) override {
    FakeBoard::drop(phone);
    std::cout << "drop " << phone << '\n';
  }
  void serve(std::string_view pack) override { std::cout << "serve " << pack << '\n'; }
  void wake_at(uint64_t time) override {
    FakeBoard::wake_at(time);
    if (time == never) std::cout << "wake never\n";
    else std::cout << "wake " << time << '\n';
  }
  void log(std::string_view sentence) override { std::cout << "log " << sentence << '\n'; }
  // The fake board's numbers count up, which would make every seat's token guessable.
  uint32_t random() override { return device_(); }

 private:
  std::random_device device_;
};

}  // namespace

int main(int count, char **arguments) {
  if (count < 3) return std::fprintf(stderr, "usage: sim <picture to save frames as> <path on the card>=<file> ...\n"), 2;
  SimBoard board;
  board.picture = arguments[1];
  board.net = {false, "", "http://localhost", 0, true};
  for (int argument = 2; argument < count; ++argument) {
    const std::string pair = arguments[argument];
    const size_t equals = pair.find('=');
    board.files[pair.substr(0, equals)] = file_bytes(pair.substr(equals + 1));
  }

  Navigator navigator;
  Engine engine(board, navigator, true);  // Hidden games too: this is where they are mended.
  std::cout << std::flush;

  for (std::string line; std::getline(std::cin, line); std::cout << std::flush) {
    std::istringstream words(line);
    std::string word;
    words >> word;
    if (word == "time") {
      uint64_t time = 0;
      words >> time;
      if (time > board.now()) board.advance(time - board.now());
    } else if (word == "turn") {
      int detents = 0;
      words >> detents;
      if (detents != 0) board.turn(detents);
    } else if (word == "tap" || word == "hold") {
      int x = 0, y = 0;
      words >> x >> y;
      if (word == "tap") board.tap(x, y);
      else board.touch(Gesture::hold, {x, y}, {x, y});
    } else if (word == "swipe") {
      // A drag across the dial, told as the swipe it would be on the glass: the way it mostly went.
      Point down{}, up{};
      words >> down.x >> down.y >> up.x >> up.y;
      const int across = up.x - down.x, along = up.y - down.y;
      const bool sideways = std::abs(across) > std::abs(along);
      board.touch(sideways ? (across > 0 ? Gesture::east : Gesture::west) : (along > 0 ? Gesture::south : Gesture::north), down, up);
    } else if (word == "open") {
      // Said before the engine hears of it, so the server knows the number when messages come.
      // The fake board numbers its phones from 1 in the order they connect.
      static int next = 1;
      std::cout << "opened " << next++ << '\n' << std::flush;
      board.connect();
    } else if (word == "say" || word == "close") {
      int phone = 0;
      words >> phone;
      if (board.sent.count(phone) == 0) continue;  // The engine dropped it.
      std::string text;
      std::getline(words, text);
      if (word == "say") board.say(phone, text.substr(std::min<size_t>(1, text.size())));
      else board.disconnect(phone);
    } else if (word == "put") {
      std::string path, file;
      words >> path >> file;
      board.put(path, file_bytes(file));
    }
  }
}
