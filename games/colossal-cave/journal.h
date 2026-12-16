// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the Cave keeps on the card: the seed its chances started from and every command given
// since, a line each. Playing them again from the same seed gives the same adventure, down to
// a question the game was in the middle of asking, so nothing of the game's insides is saved
// and a new build of the module can still read an old journal.
//
// The first line is "cave <version> <seed>". The version changes whenever the same commands
// would no longer play the same game: a change to the rules, their data or how chances are drawn.
#pragma once

#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace cave {

struct Journal {
  static constexpr int version = 1;

  uint32_t seed = 0;
  std::vector<std::string> commands;
  std::string text;  // As it is kept on the card.

  void begin(uint32_t from) {
    seed = from;
    commands.clear();
    text = "cave " + std::to_string(version) + ' ' + std::to_string(seed) + '\n';
  }

  void add(std::string_view command) {
    commands.emplace_back(command);
    text.append(command).push_back('\n');
  }

  // False, with the journal left empty, for anything but a whole journal of this version.
  // A last line with no end is a write that was cut short, and is left out.
  bool read(std::string_view kept) {
    begin(0);
    const size_t first = kept.find('\n');
    if (first == std::string_view::npos || kept.substr(0, 5) != "cave ") return false;

    const std::string head(kept.substr(5, first - 5));
    char *end = nullptr;
    if (std::strtol(head.c_str(), &end, 10) != version || *end != ' ') return false;
    begin(static_cast<uint32_t>(std::strtoul(end + 1, nullptr, 10)));

    for (size_t at = first + 1, stop; (stop = kept.find('\n', at)) != std::string_view::npos; at = stop + 1) {
      add(kept.substr(at, stop - at));
    }
    return true;
  }
};

}  // namespace cave
