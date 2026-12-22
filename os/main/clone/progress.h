// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What a clone tells the engine as it goes (clone.h).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace clone {

// What it is doing, whether it is still at it, and how far that has got, if it can be measured.
void tell(const std::string &doing, bool cloning, int percent = -1);

// How far one part of a clone has got, told to the engine at each hundredth.
struct Gauge {
  const char *doing;
  uint64_t total;
  uint64_t done = 0;
  int percent = -1;
  void add(size_t more) {
    done += more;
    const int at = total == 0 ? 100 : static_cast<int>(done * 100 / total);
    if (at != percent) tell(doing, true, percent = at);
  }
};

}  // namespace clone
