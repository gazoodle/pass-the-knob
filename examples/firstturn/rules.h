// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#pragma once

constexpr int turn(int value, int detents) {
    return (value + detents % 10 + 10) % 10;
}
static_assert(turn(0, -1) == 9 && turn(9, 1) == 0 && turn(2, -23) == 9);
