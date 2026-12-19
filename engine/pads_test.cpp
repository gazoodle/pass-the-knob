// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A controller working the knob (pads.h). Prints nothing and exits 0 when it passes.
#include "pads.h"
#include <cassert>
#include <string>

using namespace engine;

namespace {

// The knob's events, written down.
struct Knob : Events {
  std::string heard;
  void turned(int detents) override { heard += "turn" + std::to_string(detents) + " "; }
  void touched(const Touch &touch) override {
    heard += std::string(touch.gesture == Gesture::tap ? "tap" : touch.gesture == Gesture::hold ? "hold" : touch.gesture == Gesture::released ? "release" : "other") +
             std::to_string(touch.down.x) + "," + std::to_string(touch.down.y) + " ";
  }
  void pad(int, const Pad &) override {}
  void joined(int) override {}
  void said(int, std::string_view) override {}
  void gone(int) override {}
  void network_changed() override {}
  void update_changed() override {}
  void woke() override {}
  void card_changed(std::string_view) override {}
};

Pad with(uint16_t buttons, Pad::Hat hat = Pad::centre, int8_t lx = 0) {
  Pad pad;
  pad.connected = true;
  pad.buttons = buttons;
  pad.hat = hat;
  pad.lx = lx;
  return pad;
}

void buttons_tap_and_hold_the_middle() {
  PadsAsKnob pads;
  Knob knob;
  pads.changed(0, with(Pad::a), knob);
  pads.changed(0, with(Pad::a | Pad::x), knob);  // A still down is not a second tap.
  pads.changed(0, with(0), knob);
  pads.changed(0, with(Pad::b), knob);
  pads.changed(0, with(Pad::y), knob);  // Other buttons do nothing.
  assert(knob.heard == "tap180,180 hold180,180 release180,180 ");
}

void the_d_pad_twists_once_a_press() {
  PadsAsKnob pads;
  Knob knob;
  pads.changed(0, with(0, Pad::right), knob);
  pads.changed(0, with(0, Pad::down_right), knob);  // Still to the right.
  pads.changed(0, with(0, Pad::centre), knob);
  pads.changed(0, with(0, Pad::up_left), knob);
  pads.changed(0, with(0, Pad::up), knob);
  assert(knob.heard == "turn1 turn-1 ");
}

void the_stick_twists_once_a_push() {
  PadsAsKnob pads;
  Knob knob;
  pads.changed(0, with(0, Pad::centre, 70), knob);
  pads.changed(0, with(0, Pad::centre, 127), knob);
  pads.changed(0, with(0, Pad::centre, 40), knob);  // Not back far enough to push again.
  pads.changed(0, with(0, Pad::centre, 70), knob);
  pads.changed(0, with(0, Pad::centre, 10), knob);
  pads.changed(0, with(0, Pad::centre, 64), knob);
  pads.changed(0, with(0, Pad::centre, -100), knob);  // Straight across twists back.
  assert(knob.heard == "turn1 turn1 turn-1 ");
}

void each_controller_is_its_own() {
  PadsAsKnob pads;
  Knob knob;
  pads.changed(0, with(Pad::a), knob);
  pads.changed(1, with(Pad::a), knob);  // Another's A is another tap.
  pads.changed(0, Pad{}, knob);         // Gone, which presses nothing.
  pads.changed(0, with(Pad::a), knob);  // Back, holding A: a new press.
  pads.changed(engine::pads, with(Pad::a), knob);  // No such controller.
  assert(knob.heard == "tap180,180 tap180,180 tap180,180 ");
}

void what_a_game_took_is_remembered() {
  PadsAsKnob pads;
  Knob knob;
  pads.remember(0, with(Pad::a, Pad::right, 100));  // A game took these.
  pads.changed(0, with(Pad::a, Pad::right, 100), knob);  // Still held: nothing new.
  pads.changed(0, with(0), knob);
  pads.changed(0, with(Pad::a), knob);
  assert(knob.heard == "tap180,180 ");
}

}  // namespace

int main() {
  buttons_tap_and_hold_the_middle();
  the_d_pad_twists_once_a_press();
  the_stick_twists_once_a_push();
  each_controller_is_its_own();
  what_a_game_took_is_remembered();
}
