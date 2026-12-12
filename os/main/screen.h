// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The round screen and its touch layer, as one thing: whatever way up the screen is turned,
// a touch is reported in the same coordinates the picture is drawn in.
#pragma once
#include <cstdint>
#include "driver/i2c_master.h"

namespace screen {

inline constexpr int size = 360;  // Square, and round to the eye.

// The whole frame, RGB565 with its bytes swapped for the panel (see colour()). Draw into it,
// then show() sends it.
extern uint16_t *frame;

constexpr uint16_t colour(uint8_t red, uint8_t green, uint8_t blue) {
  const uint16_t value = ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3);
  return static_cast<uint16_t>((value << 8) | (value >> 8));  // The panel takes the high byte first.
}

// Brings up the panel, the backlight and the touch controller on the given I2C bus. Touch wakes
// the task that called start(), with a task notification, so nothing polls for it.
void start(i2c_master_bus_handle_t bus);
void show();

// Turns the picture and touch together by quarter turns clockwise (0 to 3), so the screen can be
// read the right way up whichever way the USB lead points. Done by the panel, at no cost per frame.
void rotate(int quarters);
int rotation();

// The touch under a finger, in drawing coordinates, or false when nothing is touching.
bool touched(int &x, int &y);

}  // namespace screen
