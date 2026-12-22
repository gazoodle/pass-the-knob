// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A game with a practice round, for the engine's test of one (practice_test.cpp): a step
// that the knob says, a deal from a deck, ten seconds of play, a score and something kept,
// and then the end.
#include "deck.h"
#include "practice.h"

using namespace knob;

// A function no engine has, which the module imports all the same, as a pack built for a
// newer engine does. It is called only on a twist of 9.
extern "C" KNOB_IMPORT(not_there_yet) void knob_not_there_yet();

KNOB_EXPORT(start) void start() {
  log(practising() ? "probe practising" : "probe for real");
  Deck deck;
  deck.open("deck", 10);
  log("probe dealt " + std::to_string(deck.deal()));
  go_ahead("Start");
  coach("Twist to choose", "twist");
  countdown(now(), now() + 10000);
  wake_at(now() + 10000);
  redraw();
}

KNOB_EXPORT(turned) void turned(int detents) {
  if (detents == 9) return knob_not_there_yet();
  log("turned at " + std::to_string(static_cast<int>(now())));
}

KNOB_EXPORT(go) void go() { log("go"); }

KNOB_EXPORT(woke) void woke() {
  log("woke at " + std::to_string(static_cast<int>(now())));
  score(holder, 3);
  finished();
  log(save("kept", "x") ? "kept" : "not kept");
  coach("Twist to choose");  // Said already, so the knob doesn't say it again.
  practised();
}

KNOB_EXPORT(draw) void draw() { fill(rgb(0, 80, 0)); }
