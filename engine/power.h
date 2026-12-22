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
#include "font.h"

namespace engine {

// As the About pages say it, on the knob and in a browser.
inline std::string power_words(const Power &power) {
  static constexpr const char *left[] = {"Battery empty", "Battery low", "Battery half", "Battery three quarters", "Battery full"};
  if (power.source == Power::Source::usb) return "USB power";
  if (power.source == Power::Source::unknown || power.bars < 0 || power.bars > 4) return "Reading…";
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

// The knob's warning that its battery is nearly gone (owner, 2026-12-20: "the knob itself
// needs a way of giving low battery warning and not just simply powering off"). It stays
// until it is tapped or the knob is plugged in.
inline void draw_low(Canvas &canvas, const Power &power) {
  constexpr int middle = screen_size / 2, scale = 4;
  canvas.fill(rgb(10, 22, 58));
  draw_power(canvas, middle - power_width * scale / 2, 72, scale, power);
  canvas.text(large_font, power_words(power), middle, 176, power.bars <= 0 ? power_empty : power_last);
  canvas.text(small_font, "Plug the knob in\nTap to carry on", middle, 246, white);
}

// What the knob shows while a firmware is being written that its own update page didn't
// start (Engine::busy_installing()). Nothing on it moves and nothing is read from the card.
inline void draw_installing(Canvas &canvas) {
  constexpr int middle = screen_size / 2;
  canvas.fill(rgb(10, 22, 58));
  canvas.text(title_font, "Updating", middle, 150, white);
  canvas.text(body_font, "Keep me\nswitched on", middle, 204, rgb(255, 196, 64));
  canvas.text(small_font, "I restart when it is done", middle, 286, white);
}

// The knob's last page, shown for a few seconds before it switches itself off to spare the
// cell. Only the knob's switch brings it back, which is why it says so.
inline void draw_spent(Canvas &canvas) {
  constexpr int middle = screen_size / 2, scale = 4;
  canvas.fill(black);
  draw_power(canvas, middle - power_width * scale / 2, 72, scale, {Power::Source::battery, 0});
  canvas.text(large_font, "Battery empty", middle, 176, power_empty);
  canvas.text(small_font, "Charge the knob, then\nswitch it off and on", middle, 246, white);
}

// Once the warning is tapped away, the picture stays at the top of the glass, small, over
// whatever is showing, as the factory firmware has it (owner, 2026-12-22: "a nice red empty
// subtle battery low indicator which led me to start charging it"). In a game only the red
// one is there: an empty battery could stop a game mid-flow, and the amber one would be on a
// game's own screen for an hour. It goes when the knob is plugged in.
inline bool marked(const Power &power, bool in_game) {
  return power.source == Power::Source::battery && power.bars <= (in_game ? 0 : 1);
}
inline void draw_mark(Canvas &canvas, const Power &power) {
  draw_power(canvas, screen_size / 2 - power_width / 2, 10, 1, power);
}

// What every page is told of the knob's power, for the marshal's controls.
inline std::string power_json(const Power &power) {
  return "{\"power\":{\"words\":\"" + power_words(power) + "\",\"bars\":" + std::to_string(power.bars) +
         ",\"usb\":" + (power.source == Power::Source::usb ? "true" : "false") + "}}";
}

}  // namespace engine
