// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Turns what a finger does on the screen into the gestures of board.h. A board feeds it the
// finger going down, moving and coming up, with the time of each, and passes on whatever touch
// it answers with. It is here, not in the board, so that it is tested on a computer and every
// board agrees on what a hold or a swipe is.
#pragma once
#include <cmath>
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
  // A finger dragged round the edge of the glass twists the knob (turned(), below). The band
  // it must start in and stay in until it has turned is this far from the middle and beyond.
  // It turns once it has gone this many degrees round, and again for each step after that.
  // The first is the larger so that a short swipe along the edge stays a swipe.
  static constexpr int rim_from = 140, rim_first = 30, rim_step = 15;

  // Whether a drag round the edge twists the knob. A board says so while its ring has not
  // been seen to work (owner, 2026-12-24, after a gift Knob's ring stopped counting and it
  // could not be got past its first screen or played). Off until a board says.
  void rim(bool on) { rim_on_ = on; }

  void down(Point at, uint64_t now) {
    down_ = last_ = at;
    down_at_ = now;
    finger_ = true;
    dragged_ = holding_ = long_ = turning_ = false;
    rim_ = rim_on_ && out(at) >= rim_from;
    bearing_ = bearing(at);
  }

  // How many detents the finger's move to here twists the knob by: clockwise is more than
  // none, as the ring's are. A board asks at every move, before moved(). Once a finger has
  // turned the knob it does nothing else until it lifts: no drag, no hold, no swipe, no tap.
  // A finger that held first, or that left the edge before it turned, is not turning it.
  int turned(Point at) {
    if (!rim_ || holding_) return 0;
    if (!turning_ && out(at) < rim_from) return rim_ = false, 0;
    if (out(at) < rim_from / 2) return 0;  // Too near the middle to say which way it went.

    const float round = std::remainder(bearing(at) - bearing_, 360.f);
    if (std::fabs(round) < (turning_ ? rim_step : rim_first)) return 0;
    const int detents = turning_ ? static_cast<int>(round / rim_step) : round > 0 ? 1 : -1;
    bearing_ = turning_ ? bearing_ + detents * rim_step : bearing(at);
    turning_ = true;
    return detents;
  }

  // A drag is told as it goes: every movement after a hold, and every movement of a finger that
  // has wandered off. A finger still near where it went down, and not yet holding, may yet tap.
  std::optional<Touch> moved(Point at) {
    last_ = at;
    if (far(down_, at)) dragged_ = true;  // A finger that has wandered off can no longer hold.
    // A finger on the edge that may yet turn the knob is not told as a drag until it is known.
    if (turning_ || (rim_ && !holding_)) return std::nullopt;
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
    if (turning_) return tapped_ = false, std::nullopt;  // It twisted the knob, and that was all.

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

  // How far from the middle of the glass, and which way round it, in degrees that grow clockwise.
  static float out(Point at) { return std::hypot(at.x - screen_size / 2.f, at.y - screen_size / 2.f); }
  static float bearing(Point at) { return std::atan2(at.y - screen_size / 2.f, at.x - screen_size / 2.f) * 57.29578f; }

  bool rim_on_ = false, rim_ = false, turning_ = false;  // Allowed, this finger may, this finger has.
  float bearing_ = 0;                                    // Where the finger was at its last detent.
  Point down_{}, last_{}, tap_{};
  uint64_t down_at_ = 0, tap_at_ = 0;
  bool finger_ = false, dragged_ = false, holding_ = false, long_ = false, tapped_ = false;
};

}  // namespace engine
