// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The interface between the engine and a game. Console is everything a game can ask of the
// engine, and Game is what the engine tells a game. When games are WebAssembly modules,
// Console becomes their list of imports and Game their exports.
//
// Both hold only what the navigator (navigator.h), the first game, needs. Phones and timers
// come in with the table, which will give a game seats, not connections.
#pragma once
#include <string>
#include <string_view>
#include "board.h"
#include "canvas.h"

namespace engine {

class Console {
 public:
  virtual ~Console() = default;

  // Asks for Game::draw() once the game has finished with what it is being told now.
  virtual void redraw() = 0;
  virtual void click(Click click) = 0;

  virtual Network network() = 0;
  virtual std::string config_link() = 0;  // As Board::config_link(): each call ends the last link.
  virtual void factory_reset() = 0;       // As Board::factory_reset().

  // A sentence for the knob's log: something the game did, and why.
  virtual void log(std::string_view sentence) = 0;
};

class Game {
 public:
  virtual ~Game() = default;

  // Called once, before anything else. The console outlasts the game.
  virtual void start(Console &console) = 0;

  virtual void turned(int detents) = 0;       // As Events::turned().
  virtual void touched(const Touch &touch) = 0;  // As Events::touched().
  virtual void network_changed() = 0;     // As Events::network_changed().

  // Draws the whole screen. Called after start(), and after any call above in which the game
  // asked to be redrawn.
  virtual void draw(Canvas &canvas) = 0;
};

}  // namespace engine
