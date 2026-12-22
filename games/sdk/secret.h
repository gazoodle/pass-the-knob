// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Something on the dial that is for whoever holds the knob and nobody else, such as a
// charade's title (owner, 2026-12-22): they read it and put the knob down, and it would lie
// there for the table to read. So it is shown for a short time, with a ring round the edge
// running out, and then a blind comes down over it with a tick. A swipe lifts the blind for
// a shorter look, and so does a twist, which is all a controller has. The dial says "Swipe
// up" and a swipe any way does it, because a round knob is rarely held straight.
//
// A twist is two clicks the same way within twist_ms, and none counts for settle_ms after
// the blind comes down: the ring is what a hand grips, so a single click happens as the
// knob is put down or picked up.
//
// This is compiled into each game that includes it, as spinner.h is, so the engine knows
// nothing of it. A game keeps one Secret, and while it is on() gives it every twist, touch
// and wake, and draws its secret before draw(). It uses the game's one wake. A tap is the
// game's own, to say the secret is done with, and the game then says stop().
#pragma once
#include <algorithm>
#include "knob.h"

namespace knob {

class Secret {
 public:
  // The numbers to tune on the knob.
  static constexpr int64_t first_ms = 6000;   // How long it is shown for at first.
  static constexpr int64_t look_ms = 3000;    // How long another look lasts.
  static constexpr int64_t slide_ms = 200;    // How long the blind takes to come down or go up.
  static constexpr int64_t frame_ms = 50;     // How often the ring and the blind are drawn.
  static constexpr int64_t settle_ms = 1000;  // How long after it hides a twist does nothing.
  static constexpr int64_t twist_ms = 1000;   // How close together a twist's two clicks are.

  // Shows the secret, for the first time.
  void show() { open(first_ms, false); }
  // The secret is done with.
  void stop() {
    if (stage_ == Stage::off) return;
    stage_ = Stage::off;
    wake_at(-1);
  }
  bool on() const { return stage_ != Stage::off; }
  bool hidden() const { return stage_ == Stage::hidden; }

  void turned(int detents) {
    if (stage_ != Stage::hidden || now() - changed_ < settle_ms) return;

    const int way = detents < 0 ? -1 : 1;
    const bool second = way == way_ && now() - twisted_ <= twist_ms;
    way_ = way, twisted_ = now();
    if (second || detents * way >= 2) open(look_ms, true);
  }

  // True if the touch was a swipe, which is the secret's whether or not it did anything.
  bool touched(int gesture) {
    if (!on() || gesture < static_cast<int>(Gesture::north) || gesture > static_cast<int>(Gesture::west)) return false;
    if (stage_ == Stage::hidden) open(look_ms, true);
    return true;
  }

  void woke() {
    if (stage_ == Stage::off) return;

    if (stage_ == Stage::shown && now() >= ends_) {
      stage_ = Stage::hidden, changed_ = now();
      click(Click::tick);
    }
    if (stage_ == Stage::shown) wake_at(std::min(now() + frame_ms, ends_));
    else if (now() - changed_ < slide_ms) wake_at(now() + frame_ms);
    redraw();
  }

  // In the game's draw(), after the secret: the blind over the band of the glass that holds
  // it, from `top` for `height`, and the ring while it can be read.
  void draw(int top, int height, Colour blind, Colour edge, Colour words) const {
    constexpr int middle = screen_size / 2, left = 30, width = screen_size - 2 * left, dots = 60;
    if (stage_ == Stage::off) return;

    if (stage_ == Stage::shown) ring(static_cast<int>((dots * (ends_ - now()) + total_ - 1) / total_), dots, edge, blind);

    const int64_t slid = std::min(slide_ms, now() - changed_);
    const int down = static_cast<int>(height * (stage_ == Stage::hidden ? slid : slide_ms - slid) / slide_ms);
    if (down <= 0) return;
    rect(left, top, width, down, blind);
    rect(left, top, width, 2, edge);
    rect(left, top + down - 2, width, 2, edge);
    if (down < height) return;

    // An arrow pointing up, and what to do.
    for (int step = 0; step <= 8; ++step)
      for (int side : {-1, 1}) disc(middle + side * 2 * step, top + height / 2 - 42 + 2 * step, 2, edge);
    text(Font::small, "Swipe up\nto look again", middle, top + height / 2 + 10, words);
  }

 private:
  enum class Stage { off, shown, hidden };

  void open(int64_t ms, bool again) {
    stage_ = Stage::shown, total_ = ms, ends_ = now() + ms, way_ = 0;
    changed_ = again ? now() : now() - slide_ms;  // At first there is no blind to lift.
    if (again) click(Click::tap);
    wake_at(now() + frame_ms);
    redraw();
  }

  Stage stage_ = Stage::off;
  int64_t changed_ = 0;         // When it was last shown or hidden, which the blind moves from.
  int64_t ends_ = 0, total_ = 1;  // When this showing ends, and how long it is.
  int64_t twisted_ = 0;         // The last click of a twist while hidden, and which way it went.
  int way_ = 0;
};

}  // namespace knob
