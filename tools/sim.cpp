// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The engine on this computer, standing in for a knob: tools/sim runs it under tools/sim.mjs,
// which is its web server, and tools/monkey and tools/playtest drive it too. The packs are
// files on this computer, and what the engine writes goes in a folder that stands for the
// rest of the card, so it is still there after a power cut. What people do comes in as lines
// on the standard input, and what the engine does to the board goes out as lines:
//   in   time <ms> | turn <detents> | tap <x> <y> | hold <x> <y> | longhold <x> <y> | swipe <x> <y> <x> <y> | open
//        | say <phone> <text> | close <phone> | put <path on the card> <the file on this computer>
//        | wifi <phones on it> | pad <n> [<buttons> <hat> <lx> <ly> <rx> <ry> <lt> <rt>] | cut | cut saving | sync
//   out  seed <n> | steps <JSON> | opened <phone> | send <phone> <text> | drop <phone> | frame | serve <pack>
//        | click | wake <ms or never> | log <sentence> | wrote <path on the card> | off | synced
//
// `cut` is the power going: the program says `off` and stops. `cut saving` is the power going
// while the last file written was still being written. The knob writes a file whole beside the
// old one and then renames it (os/main/board.cpp), so such a file is lost, not torn: the old one
// is put back. A driver sees `wrote` to know when that can happen.
//
// The knob is on a home network, unless `--wifi <name>` makes it its own Wi-Fi, as a knob out of
// the box is. Then `wifi <n>` says how many phones have joined it, as the scan of its Wi-Fi code
// does, and the knob shows its joining pages as it would.
//
// Hidden games are shown, as this is where they are mended, unless `--hidden no` leaves them out
// as a knob does.
//
// `sync` is answered with `synced` once everything before it is done, for a driver that has to
// keep in step with the engine through tools/sim.mjs.
//
// usage: sim [--seed <n>] [--card <folder>] [--wifi <name>] [--hidden no] <picture to save frames as, or -> <path on the card>=<file> ...
// The engine's headers come first: <filesystem> brings std::quoted, which argument-dependent
// lookup would otherwise choose over engine::quoted() inside them.
#include "../engine/engine.h"
#include "../engine/fake_board.h"
#include "../engine/guide.h"
#include "../engine/navigator.h"
#include "../engine/test_pack.h"
#include "picture.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <random>
#include <sstream>

using namespace engine;
namespace fs = std::filesystem;

namespace {

struct SimBoard : FakeBoard {
  std::string picture;  // Where each frame is saved, or "-" for nowhere.
  fs::path card;        // Where what the engine writes is kept, or nothing for nowhere.
  std::mt19937 dice;    // Seeded, so a driver can play a run again.

  // What the card held at startup: the packs, then whatever the engine wrote before a power cut.
  void load_card() {
    if (card.empty()) return;
    fs::create_directories(card);
    for (const auto &entry : fs::recursive_directory_iterator(card))
      if (entry.is_regular_file()) files[fs::relative(entry.path(), card).generic_string()] = file_bytes(entry.path().string());
  }

  // The power went while the last write was under way: what was there before it is back.
  void lose_last_write() {
    if (!last_) return;
    auto &[path, before] = *last_;
    if (before) files[path] = *before;
    else files.erase(path);
    keep(path);
    std::cout << "log The power went while " << path << " was being written, so it is as it was\n";
  }

  void show(const Frame &frame) override {
    if (picture != "-") save(frame, picture);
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
  bool write(std::string_view path, std::string_view bytes) override {
    const std::string name(path);
    const auto found = files.find(name);
    std::optional<std::vector<uint8_t>> before;
    if (found != files.end()) before = found->second;
    if (!FakeBoard::write(path, bytes)) return false;

    last_ = {name, std::move(before)};
    keep(name);
    std::cout << "wrote " << name << '\n';
    return true;
  }
  void serve(std::string_view pack) override { std::cout << "serve " << pack << '\n'; }
  void wake_at(uint64_t time) override {
    FakeBoard::wake_at(time);
    if (time == never) std::cout << "wake never\n";
    else std::cout << "wake " << time << '\n';
  }
  void log(std::string_view sentence) override { std::cout << "log " << sentence << '\n'; }
  uint32_t random() override { return dice(); }

 private:
  // The card's folder made to agree with the map for one file.
  void keep(const std::string &path) {
    if (card.empty()) return;
    const fs::path file = card / path;
    const auto found = files.find(path);
    if (found == files.end()) {
      fs::remove(file);
      return;
    }
    fs::create_directories(file.parent_path());
    std::ofstream(file, std::ios::binary).write(reinterpret_cast<const char *>(found->second.data()), static_cast<std::streamsize>(found->second.size()));
  }

  std::optional<std::pair<std::string, std::optional<std::vector<uint8_t>>>> last_;  // The last write, and what it replaced.
};

}  // namespace

int main(int count, char **arguments) {
  SimBoard board;
  uint32_t seed = std::random_device()();
  std::string wifi;  // The knob's own Wi-Fi, or nothing for a home network.
  bool hidden = true;
  int argument = 1;
  for (; argument + 1 < count && arguments[argument][0] == '-' && arguments[argument][1] == '-'; argument += 2) {
    const std::string option = arguments[argument];
    if (option == "--seed") seed = static_cast<uint32_t>(std::stoul(arguments[argument + 1]));
    else if (option == "--card") board.card = arguments[argument + 1];
    else if (option == "--wifi") wifi = arguments[argument + 1];
    else if (option == "--hidden") hidden = std::string(arguments[argument + 1]) != "no";
    else return std::fprintf(stderr, "sim: no such option as %s\n", option.c_str()), 2;
  }
  if (count - argument < 2) return std::fprintf(stderr, "usage: sim [--seed <n>] [--card <folder>] [--wifi <name>] [--hidden no] <picture to save frames as, or -> <path on the card>=<file> ...\n"), 2;

  board.dice.seed(seed);
  std::cout << "seed " << seed << '\n';

  // The knob's first instructions, which /help shows, as Knob OS sends them (os/main/settings.cpp).
  std::string steps = "[";
  for (const Step &step : what_next) steps += std::string(steps.size() > 1 ? "," : "") + "{\"heading\":" + quoted(step.heading) + ",\"words\":" + quoted(step.words) + "}";
  std::cout << "steps " << steps << "]\n";
  board.picture = arguments[argument++];
  board.net = wifi.empty() ? Network{false, "", "http://localhost", 0, true} : Network{true, wifi, "http://localhost", 0, false};
  for (; argument < count; ++argument) {
    const std::string pair = arguments[argument];
    const size_t equals = pair.find('=');
    board.files[pair.substr(0, equals)] = file_bytes(pair.substr(equals + 1));
  }
  board.load_card();

  Navigator navigator;
  Engine engine(board, navigator, hidden);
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
    } else if (word == "tap" || word == "hold" || word == "longhold") {
      int x = 0, y = 0;
      words >> x >> y;
      if (word == "tap") board.tap(x, y);
      else board.touch(word == "hold" ? Gesture::hold : Gesture::long_hold, {x, y}, {x, y});
    } else if (word == "swipe") {
      // A drag across the dial, told as the swipe it would be on the glass: the way it mostly went.
      Point down{}, up{};
      words >> down.x >> down.y >> up.x >> up.y;
      const int across = up.x - down.x, along = up.y - down.y;
      const bool sideways = std::abs(across) > std::abs(along);
      board.touch(sideways ? (across > 0 ? Gesture::east : Gesture::west) : (along > 0 ? Gesture::south : Gesture::north), down, up);
    } else if (word == "pad") {
      // A controller: its number, then its buttons, d-pad, sticks and triggers as board.h's Pad
      // has them. Its number alone is a controller that has gone.
      int controller = 0, buttons = 0, hat = 0, lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0;
      words >> controller;
      Pad pad;
      if (words >> buttons >> hat >> lx >> ly >> rx >> ry >> lt >> rt) {
        pad = {true, static_cast<uint16_t>(buttons), static_cast<Pad::Hat>(hat), static_cast<int8_t>(lx), static_cast<int8_t>(ly),
               static_cast<int8_t>(rx), static_cast<int8_t>(ry), static_cast<uint8_t>(lt), static_cast<uint8_t>(rt)};
      }
      board.pad(controller, pad);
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
    } else if (word == "wifi") {
      Network network = board.net;
      words >> network.joined;
      if (network.own && network.joined != board.net.joined) board.change(network);
    } else if (word == "sync") {
      std::cout << "synced\n";
    } else if (word == "cut") {
      std::string saving;
      words >> saving;
      if (saving == "saving") board.lose_last_write();
      std::cout << "off" << std::endl;
      return 0;
    }
  }
}
