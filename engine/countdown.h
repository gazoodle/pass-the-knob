// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The countdown a game is running, which the engine tells every page each second.
//
// A game says when its time begins and ends (Console::countdown()), and every page is told how
// long is left as each second goes, and at once when it loads. Why: a game used to put the
// time left into what it told its phones, and a page counted on from there by itself. What a
// game last said is sent again to a page that loads later, so on 2026-12-15 a big screen
// loaded again showed 1:18 while the knob showed 25 seconds. With the knob saying the time as
// it goes there is one clock, and no page can disagree with it for more than a second.
#pragma once

#include <cstdint>
#include <string>

#include "board.h"

namespace engine {

class Countdown {
 public:
  // The time begins and ends at these times on the board's clock. An end that is not after
  // the beginning is no countdown. False if this is what it was already.
  bool set(uint64_t begins, uint64_t ends) {
    if (ends <= begins) begins = ends = 0;
    if (begins == begins_ && ends == ends_) return false;
    begins_ = begins, ends_ = ends;
    return true;
  }
  bool running() const { return ends_ != 0; }

  // What a page is told: the milliseconds until it begins, until it ends, and its length.
  std::string json(uint64_t now) const {
    if (!running()) return "{\"countdown\":null}";
    const auto until = [&](uint64_t time) { return std::to_string(time > now ? time - now : 0); };
    return "{\"countdown\":{\"starts\":" + until(begins_) + ",\"left\":" + until(ends_) + ",\"total\":" + std::to_string(ends_ - begins_) + "}}";
  }

  // When the pages are next to be told: as each whole second is left before it begins, and
  // then before it ends. The last is at its end, and there is none after.
  uint64_t next(uint64_t now) const {
    if (!running() || now >= ends_) return Board::never;
    return now + ((now < begins_ ? begins_ : ends_) - now - 1) % 1000 + 1;
  }

 private:
  uint64_t begins_ = 0, ends_ = 0;
};

}  // namespace engine
