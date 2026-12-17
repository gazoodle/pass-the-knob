// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Who has the knob first, chosen by spinning it (owner, 2026-12-17): the knob is put in the
// middle of the table and spun, a pointer runs round the edge of the glass and slows, and
// whoever it stops at picks the knob up and finds their name with a twist and a tap. They
// then hold the knob, so nothing has to be passed before the first turn.
//
// Where it stops is the knob's choice, at random, and not how hard it was spun: a stop that
// followed the twist could be learnt and aimed. The knob doesn't know where anyone sits, so
// the name is whichever is chosen, and a table that is not a ring settles it for itself.
//
// This is compiled into each game that includes it, so the engine knows nothing of it. A
// game keeps one Spinner, and while it is on() gives it every twist, touch and wake, and
// lets it draw on the game's own ground. It uses the game's one wake while it spins.
#pragma once
#include <cmath>
#include "knob.h"

namespace knob {

class Spinner {
 public:
  // The numbers to tune on the knob.
  static constexpr int64_t spin_ms = 3600;  // How long the pointer runs for.
  static constexpr int64_t frame_ms = 40;   // How often it is drawn as it runs.
  static constexpr int turns = 4;           // The whole turns it makes, before the part of one that is chance.
  static constexpr int marks = 12;          // The marks round the edge, each felt as the pointer passes it.

  // Asks for a spin.
  void begin() {
    stage_ = Stage::ready, angle_ = 0, name_ = 0;
    redraw();
  }
  // Whether it has the knob: from begin() until a name is chosen.
  bool on() const { return stage_ != Stage::off; }
  // The seat whose name was chosen.
  int seat() const { return name_; }

  void turned(int detents) {
    if (stage_ == Stage::ready) return spin(detents < 0 ? -1 : 1);
    if (stage_ != Stage::naming || seats() == 0) return;

    name_ = ((name_ + detents) % seats() + seats()) % seats();
    click(Click::tick);
    redraw();
  }

  // True when someone has chosen their name, which seat() then says.
  bool touched(int gesture) {
    const bool swipe = gesture >= static_cast<int>(Gesture::north) && gesture <= static_cast<int>(Gesture::west);
    if (stage_ == Stage::ready && (swipe || is_tap(gesture))) spin(1);
    if (stage_ != Stage::naming || !is_tap(gesture)) return false;

    click(Click::tap);
    stage_ = Stage::off;
    return true;
  }

  void woke() {
    if (stage_ != Stage::spinning) return;
    const int64_t gone = now() - began_;

    if (gone >= spin_ms) {
      angle_ = rests_, stage_ = Stage::naming;
      click(Click::tap);
    } else {
      // It slows evenly to a stop, as a wheel does.
      const double left = 1.0 - static_cast<double>(gone) / spin_ms, angle = rests_ * (1 - left * left);
      if (std::floor(angle * marks / 360) != std::floor(angle_ * marks / 360)) click(Click::tick);
      angle_ = angle;
      wake_at(now() + frame_ms);
    }
    redraw();
  }

  // Over the game's own ground, in its draw().
  void draw() const {
    constexpr int middle = screen_size / 2;
    constexpr Colour gold = rgb(255, 196, 64), faint = rgb(170, 176, 196), dim = rgb(84, 90, 110);
    const auto at = [](double degrees, int radius, int size, Colour colour) {
      const double angle = degrees * 3.14159265358979 / 180;
      disc(middle + static_cast<int>(std::lround(radius * std::sin(angle))), middle - static_cast<int>(std::lround(radius * std::cos(angle))), size, colour);
    };

    // The marks, and the pointer: wide towards the middle and narrowing to its tip at the edge.
    for (int mark = 0; mark < marks; ++mark) at(mark * 360.0 / marks, 171, 3, dim);
    for (int part = 0; part < 9; ++part) at(angle_, 116 + 6 * part, 16 - part * 13 / 8, gold);

    // The words keep to the middle, clear of the pointer wherever it has stopped.
    if (stage_ == Stage::ready) {
      text(Font::body, "Who goes first?", middle, 138, white);
      text(Font::small, "Put me in the middle\nof the table", middle, 176, faint);
      text(Font::body, "and spin me", middle, 244, gold);
    } else if (stage_ == Stage::naming) {
      const std::string name = seat_name(name_);
      const Font font = largest({Font::note, Font::small, Font::body, Font::large}, name, 190);
      text(Font::small, "Is that you?", middle, 132, faint);
      text(font, fit(font, name, 190), middle, 186, gold);
      text(Font::note, "Pick me up, twist to\nyour name and tap", middle, 222, white);
    }
  }

 private:
  enum class Stage { off, ready, spinning, naming };

  void spin(int way) {
    stage_ = Stage::spinning, began_ = now();
    rests_ = way * (turns * 360.0 + random() % 360);
    click(Click::tap);
    wake_at(began_ + frame_ms);
    redraw();
  }

  Stage stage_ = Stage::off;
  int64_t began_ = 0;        // When it was spun.
  double rests_ = 0;         // Where the pointer will stop: degrees clockwise from the top, with its whole turns.
  double angle_ = 0;         // Where it is.
  int name_ = 0;             // The seat whose name is showing.
};

}  // namespace knob
