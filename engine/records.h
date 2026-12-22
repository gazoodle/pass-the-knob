// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The finished games a knob keeps for posterity (owner, 2026-12-20): a line of JSON each, in
// a file that a factory reset clears with the rest of what the knob has learnt. The engine
// writes a line as a game's medals are given (Engine::record()), and the marshal's phone
// reads them a few at a time (web/kit/marshal/Records.jsx).
#pragma once

#include <string>
#include <vector>
#include "board.h"

namespace engine::records {

// ponytail: the file is read and written whole, and only its newest 64 KB are kept, about
// two hundred games. A board that can add to a file would lift that.
inline constexpr size_t most = 64 * 1024;
inline constexpr int page = 10;  // How many a phone is told at a time.

inline std::string all(Board &board) {
  std::vector<uint8_t> kept;
  board.read(std::string(state_folder) + "/records", 0, most * 2, kept);
  return std::string(kept.begin(), kept.end());
}

inline void add(Board &board, const std::string &line) {
  std::string kept = all(board) + line + "\n";
  if (kept.size() > most) kept.erase(0, kept.find('\n', kept.size() - most) + 1);
  if (!board.write(std::string(state_folder) + "/records", kept)) board.log("The game's scores couldn't be kept on the card");
}

// What the marshal's phone is told when it asks: the games after the newest `skip`, newest
// first and `page` at the most, `from` (which is `skip`) and whether there are older ones.
inline std::string told(Board &board, int skip) {
  const std::string kept = all(board);
  std::string games;
  size_t end = kept.size();
  int passed = 0;
  while (end > 0 && passed < skip + page) {
    const size_t start = end < 2 ? 0 : kept.rfind('\n', end - 2) + 1;  // npos + 1 is 0, the start of the first line.
    if (passed++ >= skip) games += (games.empty() ? "" : ",") + kept.substr(start, end - 1 - start);
    end = start;
  }
  return "{\"records\":{\"from\":" + std::to_string(skip) + ",\"games\":[" + games + "],\"more\":" + (end > 0 ? "true" : "false") + "}}";
}

}  // namespace engine::records
