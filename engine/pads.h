// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A controller working the knob, so that every game can be played with one: the d-pad's left
// and right, or the left stick pushed left or right, twist the knob a detent; A taps the middle
// of the screen and B holds it there. A twist is told once for each push, and the stick has to
// come most of the way back before it pushes again, so a stick resting off centre doesn't twist.
#pragma once
#include <array>
#include <utility>
#include "board.h"

namespace engine {

class PadsAsKnob {
 public:
  // Calibration: how far a stick has to be pushed to twist, and how near the middle it has to
  // come back before it can twist again, out of 128.
  static constexpr int push = 64, back = 32;

  // A controller changed. What it did is told to `knob` as the knob's own events.
  void changed(int controller, const Pad &now, Events &knob) { act(controller, now, &knob); }
  // A controller changed, and a game took what it did. It is only remembered, so that a button
  // held through it isn't taken for a new press afterwards.
  void remember(int controller, const Pad &now) { act(controller, now, nullptr); }

 private:
  void act(int controller, const Pad &now, Events *knob) {
    if (controller < 0 || controller >= pads) return;
    const auto turned = [knob](int way) { if (knob) knob->turned(way); };
    const auto touched = [knob](Gesture gesture) {
      constexpr Point middle{screen_size / 2, screen_size / 2};
      if (knob) knob->touched({gesture, middle, middle});
    };
    const Pad was = std::exchange(last_[controller], now);

    // The d-pad twists when it starts to point left or right, diagonals included.
    if (const int way = sideways(now.hat); way != 0 && way != sideways(was.hat)) turned(way);

    int &stick = stick_[controller];
    if (now.lx >= push && stick != 1) stick = 1, turned(1);
    else if (now.lx <= -push && stick != -1) stick = -1, turned(-1);
    else if (now.lx > -back && now.lx < back) stick = 0;

    if ((was.buttons & Pad::b) && !(now.buttons & Pad::b)) touched(Gesture::released);
    const uint16_t pressed = now.buttons & ~was.buttons;
    if (pressed & Pad::a) touched(Gesture::tap);
    if (pressed & Pad::b) touched(Gesture::hold);
  }

  static int sideways(Pad::Hat hat) {
    if (hat == Pad::up_right || hat == Pad::right || hat == Pad::down_right) return 1;
    if (hat == Pad::down_left || hat == Pad::left || hat == Pad::up_left) return -1;
    return 0;
  }

  std::array<Pad, pads> last_{};
  std::array<int, pads> stick_{};  // -1 or 1 while the left stick is pushed that way, else 0.
};

}  // namespace engine
