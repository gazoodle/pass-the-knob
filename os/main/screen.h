// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The round screen and its touch layer, as one thing: whatever way up the screen is turned,
// a touch is reported in the same coordinates the picture is drawn in.
#pragma once
#include <cstdint>
#include "driver/i2c_master.h"

namespace screen {

inline constexpr int size = 360;  // Square, and round to the eye.

// Brings up the panel, the backlight and the touch controller on the given I2C bus. While a
// finger is on the screen the controller interrupts, and each interrupt calls `on_touch`, from
// the interrupt itself, so nothing polls for it.
void start(i2c_master_bus_handle_t bus, void (*on_touch)());
// Play the startup film once, before the engine takes over the display.
void ignition();
// While the introduction owns the glass, the engine's frame is the live welcome inside the O.
bool introducing();
void refresh_intro();
void descend(int detents);
// Draw when due. Returns how many milliseconds the event queue may sleep.
int animate(const uint16_t *welcome, bool dimmed);
// Sends a whole frame to the panel: size x size pixels, row by row from the top left, each
// RGB565 in the processor's byte order. Returns when the panel has it all.
void show(const uint16_t *pixels);

// Turns the picture and touch together by quarter turns clockwise (0 to 3), so the screen can be
// read the right way up whichever way the USB lead points. Done by the panel, at no cost per frame.
void rotate(int quarters);
int rotation();

// How bright the backlight is, from 10 to 100 per cent. Kept across power-off.
void dim(int percent);
int brightness();

// Puts the backlight out and keeps it out through a deep sleep. Nothing puts it back but a
// start of the chip.
void off();

// Dims the backlight as far as it goes while nobody is using the knob, and puts it back. Not
// kept: the knob always starts at its set brightness.
void idle(bool dimmed);

// The touch under a finger, in drawing coordinates, or false when nothing is touching.
bool touched(int &x, int &y);

}  // namespace screen
