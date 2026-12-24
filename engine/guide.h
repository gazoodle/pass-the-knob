// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// "What next": the first-use guide shown after the boot movie until it is accepted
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
    {"Pass the Knob", "Play Trivia on the knob alone or pass it around. Friends can join on phones for their own scores."},
    {"Its own Wi-Fi", "The knob has its own Wi-Fi for everyone to join. Later, in its settings, you can join it to your home Wi-Fi instead."},
    {"A big screen", "A TV, computer or tablet can join too, and is best joined first: it shows everyone the codes. Every game plays without one."},
    {"Two codes", "Press and hold for the menu, and choose Joining codes. Scan the first for Wi-Fi. Twist to the second for the game page."},
    {"Twist and tap", "Twist to browse games. Tap a cover to play. Try Trivia first. Twist to choose an answer and tap to lock it in."},
};

}  // namespace engine
