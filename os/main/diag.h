// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Diagnostics for when the knob is away from a computer. The last of the log is kept in memory
// and served at http://192.168.4.1/log, with the knob's state above it.
#pragma once
#include <string>

namespace diag {

// Starts keeping the log, and says why the chip last restarted. Call it first.
void start();
// The knob's state, then the log that is kept, oldest first.
std::string report();

}  // namespace diag
