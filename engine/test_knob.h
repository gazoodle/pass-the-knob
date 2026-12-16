// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The navigator's tests' knob: a fake board running the engine and the navigator, and the
// networks and packs those tests start from.
#pragma once
#undef NDEBUG
#include <cassert>
#include "engine.h"
#include "fake_board.h"
#include "navigator.h"
#include "test_pack.h"

namespace engine {

using Page = Navigator::Page;

// A knob that starts on this network, with the navigator running.
struct Knob {
  using Card = std::map<std::string, std::vector<uint8_t>>;
  explicit Knob(const Network &network, Card card = {}) : board(on(network, std::move(card))), engine(*board, navigator) {}
  static std::unique_ptr<FakeBoard> on(const Network &network, Card card) {
    auto fake = std::make_unique<FakeBoard>();
    fake->net = network;
    for (auto &[path, bytes] : card) fake->files[path] = std::move(bytes);
    return fake;
  }
  void hold() { board->touch(Gesture::hold, {180, 180}, {180, 180}); }
  int player(const std::string &name) {
    const int phone = board->connect();
    board->say(phone, "hello");
    board->say(phone, "join " + name);
    return phone;
  }
  // The phone asks to be the marshal, and whoever holds the knob agrees.
  void make_marshal(int phone) {
    board->say(phone, "marshal");
    board->tap(180, 180);
  }
  bool logged(const std::string &sentence) const {
    return std::find(board->logged.begin(), board->logged.end(), sentence) != board->logged.end();
  }
  uint16_t pixel(int x, int y) const { return (*board->frame)[y * screen_size + x]; }
  std::unique_ptr<FakeBoard> board;
  Navigator navigator;
  Engine engine;

  // Nothing is drawn outside the round screen: its corners are never lit, so whatever colour
  // is there is the background, and everything further than the glass from the middle is it.
  void fits_the_round_screen() const {
    const Frame &frame = *board->frame;
    for (int y = 0; y < screen_size; ++y)
      for (int x = 0; x < screen_size; ++x) {
        const int dx = 2 * x - (screen_size - 1), dy = 2 * y - (screen_size - 1);
        if (dx * dx + dy * dy > (screen_size - 4) * (screen_size - 4)) assert(frame[y * screen_size + x] == frame[0]);
      }
  }
};

const Network clean{true, "Fake Knob", "http://knob.test", 0, false};
const Network fallen_back{true, "Fake Knob", "http://knob.test", 0, true};
const Network at_home{false, "", "http://10.0.0.7", 0, true};

inline Network with_joined(Network network, int joined) {
  network.joined = joined;
  return network;
}

// A pack the navigator offers. Its game is never run here, so it needn't be a real one.
inline std::vector<uint8_t> game_pack(const std::string &title, std::map<std::string, std::vector<uint8_t>> more = {}) {
  more["title"] = bytes_of(title + "\n");
  more["game.wasm"] = bytes_of("not a module");
  return make_pack(more);
}

// A knob on a home network with these games on its card, and the games open at the first.
struct InGames : Knob {
  explicit InGames(Card card) : Knob(at_home, std::move(card)) {
    board->turn(1), board->turn(1);
    assert(navigator.page() == Page::directory);
    fits_the_round_screen();
    board->tap(180, 180);
    assert(navigator.page() == Page::game);
  }
};

}  // namespace engine
