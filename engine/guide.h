// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// "What next": what a knob says of itself before anything else, until it is accepted
// (navigator.h): what it is, and what to do first. They are written here once: the knob's screen shows them a step at a time, and
// the firmware's help page fetches them and puts the rest of the help after them.
//
// A step is a heading and a few words, in the knob's plain letters, short enough for the round
// screen: the navigator's test draws every one. tools/look reads the steps from this file, so
// each stays on one line, as two plain strings.
#pragma once

namespace engine {

struct Step {
  const char *heading, *words;
};

inline constexpr Step what_next[] = {
    {"Pass the Knob", "The knob holds a collection of family games. You play them on your phones and on the knob, in teams or against each other."},
    {"Its own Wi-Fi", "The knob has its own Wi-Fi for everyone to join. Later, in its settings, you can join it to your home Wi-Fi instead."},
    {"A big screen", "A TV, computer or tablet can join too, and is best joined first: it shows everyone the codes. Every game plays without one."},
    {"Twist and tap", "Twist the knob to move between pages. Tap the screen to choose, and hold it to go back."},
    {"Two codes", "Scan the first to join the knob's Wi-Fi. Then twist on and scan the second for the knob's page, which has Help."},
};

}  // namespace engine
