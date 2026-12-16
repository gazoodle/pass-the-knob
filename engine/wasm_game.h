// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A game that is a WebAssembly module, run by WAMR. The module's imports are the Console and
// the Canvas, and its exports are the Game: games/sdk/knob.h is the list as a module sees it,
// and wasm_game.cpp is where each is answered.
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "game.h"

namespace engine {

// Makes a game of a module's bytes. Nothing, with the reason in `why`, if it is not a module
// the engine can run. If the game later fails while it is being told something, it says why
// with Console::log() and asks to quit.
std::unique_ptr<Game> load_game(std::vector<uint8_t> module, std::string &why);

}  // namespace engine
