// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The battery's voltage, read when asked for. Shown at /log and /config.
#pragma once
#include <string>

namespace battery {

void start();

// The battery's voltage in millivolts, or 0 if it couldn't be read. On USB power this is the
// charger's voltage, not what is left in the cell.
int millivolts();

// The same, in a sentence.
std::string report();

}  // namespace battery
