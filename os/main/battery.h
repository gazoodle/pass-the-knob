// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The battery's voltage and what it says of the knob's power. Shown at /log and /config.
#pragma once
#include <string>
#include "../../engine/board.h"

namespace battery {

// GPIO 1 tracks the supply rail. We measured 4.76 V on USB with a cell fitted.
inline constexpr int charger_mv = 4350;

void start();

// The battery's voltage in millivolts, or 0 if it couldn't be read. On USB power this is the
// charger's voltage, not what is left in the cell.
int millivolts();

// The same, in a sentence, for the log.
std::string report();

// Where the knob's power comes from and, on its battery, how many of the picture's four bars
// are left (engine/power.h has the words and the picture), as changed() last made it out.
// The bars are the factory firmware's bands of voltage (docs/battery-bench.md), from the
// highest of the last few readings, and nothing is known for the first half minute on the
// battery (battery.cpp says why).
engine::Power level();

// Reads the battery. Whether the power is not what this last said it was, and what it is
// now. The board asks at each of its heartbeats, every five seconds (owner, 2026-12-20, who
// approved that poll: a battery has nothing that interrupts when it runs down), and tells
// the engine of a change. Called by one task alone.
bool changed(engine::Power &now);

// The battery is at its end, by the readings changed() has taken, and the knob should switch
// itself off before the cell is run flat. Asked by the task that calls changed().
bool spent();

// The knob is on its battery and that is low: too low to start writing a firmware on.
bool low();

}  // namespace battery
