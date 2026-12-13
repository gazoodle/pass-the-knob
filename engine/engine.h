// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The engine: it listens to the board, runs one game, and owns the frame the game draws on.
// So far the one game is the navigator, and the engine has no table: what the board says of
// phones and timers is not passed on yet.
#pragma once
#include <memory>
#include "board.h"
#include "game.h"

namespace engine {

class Engine : public Events, private Console {
 public:
  // The board and the game outlast the engine.
  Engine(Board &board, Game &game) : board_(board), game_(game) {
    board_.listen(*this);
    game_.start(*this);
    stale_ = true;
    settle();
  }

  // Events.
  void turned(int detents) override {
    game_.turned(detents);
    settle();
  }
  void touched(const Touch &touch) override {
    game_.touched(touch);
    settle();
  }
  void joined(int) override {}
  void said(int, std::string_view) override {}
  void gone(int) override {}
  void network_changed() override {
    game_.network_changed();
    settle();
  }
  void woke() override {}

 private:
  // Console.
  void redraw() override { stale_ = true; }
  void click(Click click) override { board_.click(click); }
  Network network() override { return board_.network(); }
  std::string config_link() override { return board_.config_link(); }
  void factory_reset() override { board_.factory_reset(); }
  void log(std::string_view sentence) override { board_.log(sentence); }

  // Draws and shows the screen once, however many times the game asked while it was told one
  // thing.
  void settle() {
    if (!stale_) return;
    stale_ = false;
    game_.draw(canvas_);
    board_.show(*frame_);
  }

  Board &board_;
  Game &game_;
  std::unique_ptr<Frame> frame_ = std::make_unique<Frame>();
  Canvas canvas_{*frame_};
  bool stale_ = false;
};

}  // namespace engine
