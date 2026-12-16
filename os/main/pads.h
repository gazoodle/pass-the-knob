// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The Xbox controllers that the second chip connects by Bluetooth (os/esp32/main/pads.cpp, which
// says what the two chips say to each other), heard over the link (link.h).
#pragma once
#include <array>
#include <string>

namespace pads {

constexpr int most = 4;

// Starts listening to the second chip. Call it once the link is up.
void start();

// What /config shows: the controllers connected now, by number, with the name each gives or
// nothing for none, and whether the second chip is looking for a new one.
struct Seen {
  bool answering;  // The second chip is listening. If not, nothing below is current.
  bool pairing;
  std::array<std::string, most> names;
};
Seen seen();

// What the second chip is asked to do. Each is false if it isn't listening, and then nothing is
// done. pair() looks for a new controller for 30 seconds, and forget() forgets every controller.
bool pair();
bool forget();
// Strengths 0 to 100, for this many milliseconds.
bool rumble(int pad, int strong, int weak, int ms);

}  // namespace pads
