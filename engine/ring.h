// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The knob's ring: what counts as a detent on one of a switch's contacts (Contact), and which
// of the knob's two switches is counted (Ring). They are here, not in the board, so that they
// are tested on a computer.
#pragma once
#include <cstdint>
#include <cstdlib>

namespace engine {

// One contact of a switch on the ring. The switch is a lever the ring's teeth push one way or
// the other, with a contact for each way, which closes as a detent is climbed and lets go at
// the click. A board tells it every edge, with the time, from its interrupt, and it answers
// whether a detent has just been turned. So it keeps no lock and waits for nothing.
//
// The numbers are from the edges of a hard spin, timed on a knob on 2026-12-27: each detent
// was one closed pulse of 1.3 to 24 ms, as little as 5 ms apart, and the other way's contact
// chattered after each, never closed for more than 54 microseconds. Sampling the pins every
// 3 ms, as was done until then, counted about one detent in six of that spin.
class Contact {
 public:
  // Calibration. A closure shorter than this is the lever's chatter, not a detent.
  static constexpr int64_t shortest_us = 400;
  // A contact that closes again sooner than this after opening is still the same pulse.
  static constexpr int64_t bounce_us = 500;
  // One slow click sometimes pulses its contact a second time as the ring settles: ten slow
  // clicks counted eleven, the extra pulse starting 123 ms after the first let go. A pulse
  // that starts this soon after the last is taken for that and ignored, unless the ring is
  // spinning, when quick pulses are real detents. A spin therefore drops its second detent.
  // Lower this if quick single clicks go missing.
  static constexpr int64_t rebound_us = 250000;

  // What became of every closure, for a log.
  struct Seen {
    unsigned counted = 0, chatter = 0, rebounded = 0;
    unsigned lengths[5] = {};  // Pulses of under 1 ms, 1 to 2, 2 to 5, 5 to 20, and 20 or more.
  };

  // The contact has just closed or opened. True if that was a detent, which is counted as
  // the contact lets go: counting as it closes was tried, and stepped before the click.
  bool edge(int64_t now_us, bool closed) {
    if (closed == closed_) return false;  // An edge and its undoing, both gone before it was looked at.
    closed_ = closed;
    if (closed) {
      if (now_us - opened_at_ >= bounce_us) taken_ = false;
      closed_at_ = now_us;
      return false;
    }

    opened_at_ = now_us;
    if (taken_) return false;  // The rest of a pulse already dealt with, after a moment's bounce.
    const int64_t length = now_us - closed_at_;
    if (length < shortest_us) {
      ++seen_.chatter;
      return false;
    }
    taken_ = true;
    ++seen_.lengths[length < 1000 ? 0 : length < 2000 ? 1 : length < 5000 ? 2 : length < 20000 ? 3 : 4];

    const bool soon = closed_at_ - let_go_at_ < rebound_us;
    const bool counts = !soon || spinning_;
    spinning_ = soon;
    let_go_at_ = now_us;
    ++(counts ? seen_.counted : seen_.rebounded);
    return counts;
  }

  const Seen &seen() const { return seen_; }

 private:
  bool closed_ = false, taken_ = false, spinning_ = false;
  int64_t closed_at_ = 0, opened_at_ = -rebound_us, let_go_at_ = -rebound_us;
  Seen seen_;
};

// Which of the knob's two switches counts its ring. The board has one for each chip, each
// feeling the same teeth, and either can break. One is counted at a time, so a click is never
// two. When the one in use says nothing while the other clicks, the other takes over.
class Ring {
 public:
  enum class Switch : uint8_t { own, other };  // This chip's, and the second chip's.

  // Calibration, untried on a knob. The spare takes over once it has counted this many
  // detents, over at least this long, with none from the switch in use. The time is there
  // because the two switches' detents arrive apart, the other's over the link: a quick spin
  // of a ring whose switches both work must not look like one of them failing.
  static constexpr int enough = 4;
  static constexpr uint64_t long_enough_ms = 1000;

  explicit Ring(Switch used = Switch::own) : used_(used) {}

  // The detents to act on, given what each switch has counted since the last call.
  int turned(int own, int other, uint64_t now_ms) {
    const bool own_used = used_ == Switch::own;
    const int counted = own_used ? own : other, spare = own_used ? other : own;
    if (counted != 0) {
      spare_alone_ = 0;
      return counted;
    }
    if (spare == 0) return 0;

    if (spare_alone_ == 0) spare_since_ = now_ms;
    spare_alone_ += std::abs(spare);
    if (spare_alone_ < enough || now_ms - spare_since_ < long_enough_ms) return 0;
    used_ = own_used ? Switch::other : Switch::own;
    spare_alone_ = 0;
    return spare;
  }

  Switch used() const { return used_; }

 private:
  Switch used_;
  int spare_alone_ = 0;  // Detents from the spare since the last from the switch in use.
  uint64_t spare_since_ = 0;
};

}  // namespace engine
