// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The battery's voltage, read when asked for. Shown at /log and /config.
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
// are left (engine/power.h has the words and the picture). The bars are the factory
// firmware's bands of voltage (docs/battery-bench.md).
engine::Power level();

// The knob is on its battery and that is low: too low to start writing a firmware on.
bool low();

}  // namespace battery
