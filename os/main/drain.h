// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The record of the battery running down, a line a minute, kept on the card as each is made
// so that it is there after the knob is switched off (engine/drain.h says what is in the
// file and why it is laid out as it is; owner, 2026-12-31). /log shows it.

#pragma once

#include <string>
#include <string_view>
#include "../../engine/board.h"

namespace drain {

// Whether a line is owed: the knob is on its battery, and it is a minute since the last.
// Asked at each of the board's heartbeats, by its task, which then calls keep().
bool due(const engine::Power &now);

// Writes this minute's line: the voltage as it is, the bars, and what the knob is doing.
void keep(const engine::Power &now, std::string_view doing);

// Every line on the card, the oldest first, with a gap before each run. Empty with none.
std::string report();

}  // namespace drain
