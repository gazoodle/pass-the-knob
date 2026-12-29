// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The ring, by whichever of the knob's two switches works. Each chip has one (knob.h): this
// chip samples its own, and the second chip says what its counted over the link (pads.cpp).
// The engine's ring.h chooses the one to count, and the choice is kept in the settings so that
// a knob whose switch has broken twists from its first click at every start after.
#pragma once
#include <string>

namespace switches {

// Starts counting this chip's switch. Each detent, from either switch, calls `on_turn`, from
// some other task. Needs the settings (NVS).
void start(void (*on_turn)());
// Detents to act on since the last call, clockwise positive. Only the board's task asks.
int take();
// The second chip's switch counted these.
void heard(int detents);
// Which switch is counted and what each has counted in this run, for /log.
std::string report();

}  // namespace switches
