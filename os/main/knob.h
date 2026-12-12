// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The knob: detents turned since the last look, clockwise positive. There is no press.
#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace knob {

// Starts sampling the contacts. Each detent wakes the given task with a task notification.
void start(TaskHandle_t wake);
// Detents since the last call, and clears them.
int take();

}  // namespace knob
