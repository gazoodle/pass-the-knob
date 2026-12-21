// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The countdown a game is running, which the engine tells every page each second.
//
// A game says when its time begins and ends (Console::countdown()), and every page is told how
// long is left as each second goes, and at once when it loads. Why: a game used to put the
// time left into what it told its phones, and a page counted on from there by itself. What a
// game last said is sent again to a page that loads later, so on 2026-12-15 a big screen
// loaded again showed 1:18 while the knob showed 25 seconds. With the knob saying the time as
// it goes there is one clock, and no page can disagree with it for more than a second.
//
// A game may ask for a Get Ready before its time begins (owner, 2026-12-15): a wheel on the
// dial (ready.h) and over every page (the kit's GetReady) that counts the last seconds down,
// and "Go" as the time begins. Why: a question or a turn that started with no notice had
// people in the game in a panic. It counts 5 seconds at most.
#pragma once

#include <algorithm>

#include <cstdint>
#include <string>

#include "board.h"

namespace engine {

class Countdown {
 public:
  // The longest Get Ready, how long "Go" is shown once the time has begun, and how often the
  // dial's wheel is drawn while it turns.
  static constexpr uint64_t longest_ready_ms = 5000, go_ms = 500, frame_ms = 50, film_frame_ms = 1000 / 24;

  // The time begins and ends at these times on the board's clock. An end that is not after
  // the beginning is no countdown. `ready` asks for a Get Ready before it begins, which lasts
  // from `now` or for the longest there is. False if this is what it was already.
  bool set(uint64_t begins, uint64_t ends, bool ready, uint64_t now) {
    if (ends <= begins) begins = ends = 0;
    // A time said again once it has begun is the same time, and keeps the Get Ready it had.
    ready = ready && (begins > now || (begins == begins_ && ready_ != 0));
    if (begins == begins_ && ends == ends_ && ready == (ready_ != 0)) return false;
    // A game may have no more to say of its time once it has begun, as a race with no set
    // length has. Its "Go" is shown all the same.
    if (go(now)) go_until_ = begins_ + go_ms;
    begins_ = begins, ends_ = ends;
    ready_ = !ready ? 0 : begins > now ? std::min(begins - now, longest_ready_ms) : ready_;
    return true;
  }
  bool running() const { return ends_ != 0; }

  // The Get Ready. The number its wheel shows, which is the seconds until the time begins, or
  // 0 when it shows none.
  int count(uint64_t now) const { return ready_ != 0 && now < begins_ && begins_ - now <= ready_ ? static_cast<int>((begins_ - now + 999) / 1000) : 0; }
  // How much of the wheel is left, in thousandths.
  int left(uint64_t now) const { return count(now) ? static_cast<int>((begins_ - now) * 1000 / ready_) : 0; }
  // Whether "Go" is showing: the time has just begun.
  bool go(uint64_t now) const { return (ready_ != 0 && now >= begins_ && now < begins_ + go_ms) || now < go_until_; }
  // When the dial is next to be drawn for it, if it is.
  // A film (film.h) is drawn at its own rate, and through the "Go" as well.
  uint64_t next_frame(uint64_t now, bool film) const {
    const uint64_t every = film ? film_frame_ms : frame_ms;
    if (go(now)) return film ? std::min(now + every, go_ends(now)) : go_ends(now);
    if (ready_ == 0 || now >= begins_) return Board::never;
    return begins_ - now > ready_ ? begins_ - ready_ : std::min(now + every, begins_);
  }
  // How far this moment is into a film of the longest Get Ready and the "Go" after it, or
  // `Board::never` where the film has no frame for it.
  uint64_t film_ms(uint64_t now) const {
    // A time the game took back as it began is still at its "Go", which ends at `go_until_`.
    if (now < go_until_) return now + longest_ready_ms + go_ms - go_until_;
    return ready_ != 0 && now < begins_ + go_ms && now + longest_ready_ms >= begins_ ? now + longest_ready_ms - begins_ : Board::never;
  }

  // What a page is told: the milliseconds until it begins, until it ends, and its length, and
  // how long its Get Ready is if it has one. `go` is there while "Go" is showing.
  std::string json(uint64_t now) const {
    const auto until = [&](uint64_t time) { return std::to_string(time > now ? time - now : 0); };
    const std::string time = !running() ? "null"
        : "{\"starts\":" + until(begins_) + ",\"left\":" + until(ends_) + ",\"total\":" + std::to_string(ends_ - begins_) +
          (ready_ != 0 ? ",\"ready\":" + std::to_string(ready_) : "") + "}";
    return "{\"countdown\":" + time + (go(now) ? ",\"go\":true}" : "}");
  }

  // The knob is felt as the time runs down, so that whoever holds it knows without looking
  // (owner, 2026-12-15): every 5 seconds while more than 30 are left, then every second, twice
  // a second from 5, four times a second from 2, and at the end. This is how often with this
  // long left, in milliseconds.
  static constexpr uint64_t pulse_every(uint64_t left) { return left > 30000 ? 5000 : left > 5000 ? 1000 : left > 2000 ? 500 : 250; }
  // When it is next to be felt: the next time the time left is a whole number of those. The
  // last is at its end, and there is none before it begins or after it ends.
  uint64_t next_pulse(uint64_t now) const {
    if (!running() || now >= ends_) return Board::never;
    const uint64_t left = ends_ - std::max(now, begins_), every = pulse_every(left - 1);
    return ends_ - (left - 1) / every * every;
  }
  uint64_t ends() const { return ends_; }

  // When the pages are next to be told: as each whole second is left before it begins, and
  // then before it ends. The last is at its end, and there is none after.
  uint64_t next(uint64_t now) const {
    if (!running() || now >= ends_) return Board::never;
    return now + ((now < begins_ ? begins_ : ends_) - now - 1) % 1000 + 1;
  }

 private:
  uint64_t go_ends(uint64_t now) const { return now < go_until_ ? go_until_ : begins_ + go_ms; }
  uint64_t begins_ = 0, ends_ = 0;
  uint64_t ready_ = 0;  // How long the Get Ready before it lasts, if it has one.
  uint64_t go_until_ = 0;  // "Go" is shown until then, for a time the game has since taken back.
};

}  // namespace engine
