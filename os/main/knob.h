// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The knob: detents turned since the last look, clockwise positive. There is no press.
#pragma once
namespace knob {

// Starts sampling the contacts. Each detent calls `on_turn`, from the timer's task.
void start(void (*on_turn)());
// Detents since the last call, and clears them.
int take();

}  // namespace knob
