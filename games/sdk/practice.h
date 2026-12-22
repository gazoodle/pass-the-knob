// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A game's part in a practice round (engine/practice.h, which says what one is, and what
// the engine does for it so that a game needn't). A game that includes this has one: the
// engine asks "Practice round first?" before it starts, and says practise() if so.
//
// What is left to the game:
//   - Where its step changes, it says coach("what to do now"), and the knob and every page
//     say it until someone says "Got it". The game's clock stands still meanwhile, so say it
//     as the step begins, with its timer already asked for. Say it as often as you like:
//     each thing is said once in a practice. It does nothing in a real game.
//   - It makes the practice short and open, by asking practising(): one round, with what is
//     usually secret shown where that teaches.
//   - At the end of that it says practised(), and the engine asks what next.
// Its times are doubled and nothing it scores or saves is kept, with no code here.
//
// A pack built with this still plays on an engine before 2026.12.9, which never says
// practise(), so the two imports below are never called there.
#pragma once
#include "knob.h"

extern "C" {
KNOB_IMPORT(coach) void knob_coach(const char *words, uint32_t size, const char *film, uint32_t film_size);
KNOB_IMPORT(practised) void knob_practised();
}

namespace knob {

inline bool practice_on = false;
inline bool practising() { return practice_on; }
// `film` shows one way the knob is worked before the words: "hold", "twist", "tap", "swipe",
// "pass" or "palm". Up to 160 bytes of words, and about 110 letters read well on the dial.
inline void coach(std::string_view words, std::string_view film = {}) {
  if (practice_on) knob_coach(words.data(), static_cast<uint32_t>(words.size()), film.data(), static_cast<uint32_t>(film.size()));
}
inline void practised() {
  if (practice_on) knob_practised();
}

}  // namespace knob

// The engine says this before start() when the game is to be practised.
KNOB_EXPORT(practise) inline void knob_practise() { knob::practice_on = true; }
