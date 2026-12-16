// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Diagnostics for when the knob is away from a computer. The last of the log is kept in memory
// and served at /log, with the knob's state above it. The log is lost at a restart, so before
// the knob restarts itself it saves the report on the card, and /log shows that one below.
#pragma once
#include <string>

namespace diag {

// Starts keeping the log, and says why the chip last restarted. Call it first.
void start();
// The knob's state, then the log that is kept, oldest first, then the report saved before the
// last restart the knob made itself, if the card has one.
std::string report();

// Saves this run's report on the card. Call it just before restarting.
void save();

}  // namespace diag
