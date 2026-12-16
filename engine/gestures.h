// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Turns what a finger does on the screen into the gestures of board.h. A board feeds it the
// finger going down, moving and coming up, with the time of each, and passes on whatever touch
// it answers with. It is here, not in the board, so that it is tested on a computer and every
// board agrees on what a hold or a swipe is.
#pragma once
#include <optional>
#include <utility>
#include "board.h"

namespace engine {

class Gestures {
 public:
  // Calibration, all untried on the knob.
  // How far a finger must travel, across or down, to have been dragged and not just have slid.
  // A ninth of the screen's width. A second tap further than this from the first is not a double.
  static constexpr int drag_distance = 40;
  // How long a still finger must stay down to be a hold.
  static constexpr uint64_t hold_ms = 500;
  // And how long to be a long hold, which stops a game (stopping.h). To be tuned on the knob.
  static constexpr uint64_t long_hold_ms = 2000;
  // How soon after a tap a second one must land to make a double tap.
  static constexpr uint64_t double_tap_ms = 300;

  void down(Point at, uint64_t now) {
    down_ = last_ = at;
    down_at_ = now;
    finger_ = true;
    dragged_ = holding_ = long_ = false;
  }

  // A drag is told as it goes: every movement after a hold, and every movement of a finger that
  // has wandered off. A finger still near where it went down, and not yet holding, may yet tap.
  std::optional<Touch> moved(Point at) {
    last_ = at;
    if (far(down_, at)) dragged_ = true;  // A finger that has wandered off can no longer hold.
    if (!dragged_ && !holding_) return std::nullopt;
    return Touch{Gesture::moving, down_, at};
  }

  // When the finger, if it stays where it is, will have held: the board calls held() then.
  // Board::never if it won't.
  // A finger that has held and stays on will have held long, and that is the last of it.
  uint64_t hold_at() const { return finger_ && !dragged_ && !long_ ? down_at_ + (holding_ ? long_hold_ms : hold_ms) : Board::never; }

  std::optional<Touch> held(uint64_t now) {
    if (now < hold_at()) return std::nullopt;
    if (std::exchange(holding_, true)) long_ = true;
    return Touch{long_ ? Gesture::long_hold : Gesture::hold, down_, down_};
  }

  std::optional<Touch> up(uint64_t now) {
    if (!finger_) return std::nullopt;
    finger_ = false;

    // The hold itself has been told. What is left to tell is how it ended: dragged, or let go.
    if (holding_) return Touch{far(down_, last_) ? Gesture::hold_drag : Gesture::released, down_, last_};

    // A swipe goes towards the edge the finger ended furthest towards.
    if (far(down_, last_)) {
      tapped_ = false;
      const int dx = last_.x - down_.x, dy = last_.y - down_.y;
      const Gesture towards = distance(dx) > distance(dy) ? (dx > 0 ? Gesture::east : Gesture::west)
                                                          : (dy > 0 ? Gesture::south : Gesture::north);
      return Touch{towards, down_, last_};
    }

    // A tap is told at once, so it never waits to see whether a second follows. The second is
    // then a double tap, and a third starts again as a tap.
    const bool second = tapped_ && now - tap_at_ <= double_tap_ms && !far(tap_, down_);
    tapped_ = !second;
    tap_ = down_;
    tap_at_ = now;
    return Touch{second ? Gesture::double_tap : Gesture::tap, down_, down_};
  }

 private:
  static constexpr int distance(int d) { return d < 0 ? -d : d; }
  static constexpr bool far(Point from, Point to) {
    return distance(to.x - from.x) >= drag_distance || distance(to.y - from.y) >= drag_distance;
  }

  Point down_{}, last_{}, tap_{};
  uint64_t down_at_ = 0, tap_at_ = 0;
  bool finger_ = false, dragged_ = false, holding_ = false, long_ = false, tapped_ = false;
};

}  // namespace engine
