// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A stand-in for the engine until there is one: a test screen that uses every part of the
// board contract, so each part can be tried on the knob.
#pragma once
#include "../../engine/board.h"

namespace bench {

// Starts listening to the board and draws the first frame.
void start(engine::Board &board);

}  // namespace bench
