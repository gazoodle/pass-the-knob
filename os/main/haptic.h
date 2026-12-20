// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The DRV2605 haptic driver, which plays clicks the hand feels.
#pragma once
#include <cstdint>
#include "driver/i2c_master.h"

namespace haptic {

// Effects from TI's ROM library. Calibration: 6 is Sharp Click at 30%, which the owner chose for
// a detent in ha-dial, and 1 is Strong Click at 100%. 26 is Sharp Tick 3 at 60%, the
// shortest in the library, for each hundredth of an update: chosen from the data sheet and
// not yet by feel.
// 5 is Sharp Click at 60% and 14 is Strong Buzz at 100%, for a Get Ready that grows to its
// "Go": from the data sheet too.
inline constexpr uint8_t tick = 6, tap = 1, faint = 26, firm = 5, buzz = 14;

// Returns false, having logged why, if the driver doesn't answer; play() is then silent.
bool start(i2c_master_bus_handle_t bus);
void play(uint8_t effect);

}  // namespace haptic
