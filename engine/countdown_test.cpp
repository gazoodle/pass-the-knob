// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// When the knob is felt as a game's time runs down (countdown.h).
#include "countdown.h"

#include <cassert>
#include <vector>

using namespace engine;

int main() {
  // A minute that begins at 10 seconds. Nothing is felt before it begins or as it does, which
  // is the "Go". Then every 5 seconds to 30 left, every second to 5, twice a second to 2,
  // four times a second to the end, and the end.
  Countdown time;
  time.set(10000, 70000, false, 0);
  std::vector<uint64_t> left;
  for (uint64_t at = time.next_pulse(0); at != Board::never; at = time.next_pulse(at)) left.push_back(70000 - at);

  std::vector<uint64_t> wanted = {55000, 50000, 45000, 40000, 35000};
  for (uint64_t at = 30000; at > 5000; at -= 1000) wanted.push_back(at);
  for (uint64_t at = 5000; at > 2000; at -= 500) wanted.push_back(at);
  for (uint64_t at = 2000; at > 0; at -= 250) wanted.push_back(at);
  wanted.push_back(0);
  assert(left == wanted);

  // A wake that comes late is not made up for: the next is the next there is.
  assert(time.next_pulse(41234) == 42000 && time.next_pulse(69990) == 70000 && time.next_pulse(70000) == Board::never);

  // No time, no pulses.
  time.set(0, 0, false, 0);
  assert(time.next_pulse(5) == Board::never);
}
