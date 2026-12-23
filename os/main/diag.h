// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Diagnostics for when the knob is away from a computer. The last of the log is kept in memory
// and served at /log, with the knob's state above it. Before the knob restarts itself it saves
// the report on the card, and after a crash or a hang the next start saves what was left in
// memory. /log shows that one below.
#pragma once
#include <string>

namespace diag {

// Starts keeping the log, and says why the chip last restarted. Call it first.
void start();
// The knob's state, then the log that is kept, oldest first, then the report saved before the
// last restart the knob made itself, if the card has one.
std::string report();

// What the engine's task is at, in words that last as long as the firmware: after a hang the
// next start says it, and for how long (board.cpp).
void doing(const char *what);
// Saves on the card what a run that crashed or hung left in memory. Call it once the card is up.
void recover();

// Saves this run's report on the card. Call it just before restarting.
void save();

// How much internal memory is free, for the end of a log line: " [internal 41234 free, 20480 in
// one piece, 31720 at its lowest]". Nothing in a release build. Why: on 2026-12-22 a
// development Knob ran out of internal memory after 20 minutes of games and nothing in its
// log said when it had gone, or to what (BACKLOG.md).
struct Heap {
  char words[80];
  Heap();
};

}  // namespace diag
