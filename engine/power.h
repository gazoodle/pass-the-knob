// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A knob's power, in words and as a picture, both made from what its board read (Power in
// board.h): a battery with a bar for each quarter left, or with a bolt on USB power, where
// what is in the cell can't be read. The bars are bands of voltage and no more exact than
// that, which is why there is no percentage (owner, 2026-12-17: "Bars"). The picture is after
// the factory firmware's, first drawn for the bench by Codex (docs/battery-bench.md).
#pragma once
#include <string>
#include "board.h"
#include "canvas.h"

namespace engine {

// As the About pages say it, on the knob and in a browser.
inline std::string power_words(const Power &power) {
  static constexpr const char *left[] = {"Battery empty", "Battery low", "Battery half", "Battery three quarters", "Battery full"};
  if (power.source == Power::Source::usb) return "USB power";
  if (power.source == Power::Source::unknown || power.bars < 0 || power.bars > 4) return "Not known";
  return left[power.bars];
}

// The picture is this many units wide and high, and `scale` is how many pixels a unit is:
// 1 on the About page, 3 in the OS's battery diagnostic. Nothing is drawn for a power that
// isn't known.
inline constexpr int power_width = 31, power_height = 15;
inline constexpr Colour power_fill = rgb(78, 222, 148), power_last = rgb(255, 174, 48), power_bolt = rgb(255, 204, 52);
inline constexpr Colour power_empty = rgb(255, 92, 80);

inline void draw_power(Canvas &canvas, int left, int top, int scale, const Power &power) {
  if (power.source == Power::Source::unknown) return;
  const auto box = [&](int x, int y, int width, int height, Colour colour) {
    canvas.rect(left + x * scale, top + y * scale, width * scale, height * scale, colour);
  };

  // The case and its cap, red when there is nothing in it.
  const bool usb = power.source == Power::Source::usb;
  const Colour outline = !usb && power.bars <= 0 ? power_empty : white;
  box(0, 0, 29, 15, outline);
  box(29, 4, 2, 7, outline);
  box(1, 1, 27, 13, black);

  if (usb) {
    // A bolt alone: USB hides what is in the cell.
    for (int row = 0; row < 6; ++row) box(15 - row, 2 + row, 1 + row * 3 / 4, 1, power_bolt);
    for (int row = 0; row < 5; ++row) box(13 + row / 4, 7 + row, 5 - row, 1, power_bolt);
    return;
  }
  for (int bar = 0; bar < power.bars && bar < 4; ++bar) box(3 + bar * 6, 3, 5, 9, power.bars == 1 ? power_last : power_fill);
}

}  // namespace engine
