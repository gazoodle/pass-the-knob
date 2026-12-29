// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// One of the knob's two switches: detents turned since the last look, clockwise positive. There
// is no press. Each chip has a switch of its own, so both firmwares compile this, and ring.h
// chooses between the two.
#pragma once
#include <string>

namespace knob {

// Starts counting the switch's two contacts, on these pins, by interrupt. A detent calls
// `on_turn`, from a task of its own, which may be once for several.
void start(int clockwise, int anticlockwise, void (*on_turn)());
// Detents since the last call, and clears them.
int take();
// What became of every closure of each contact, for a log.
std::string stats();
// A development build's record of every edge on both contacts, a line each. Nothing otherwise.
std::string trace();

}  // namespace knob
