// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Christmas Cracker: the knob is passed along the table, and whoever takes it
// has pulled a cracker. What falls out is one of seven kinds: a trivia question to ask the
// table, a charade to act, something to describe without saying it, a joke to tell, the red
// fortune fish, a paper crown, whose wearer decrees a silly rule for the table, or a vote
// between two things that everyone shows at once. There are no names, no turns to keep and no scores: it goes on until the
// table has had enough.
//
// The kinds come from a bag of one of each, filled again when it is empty, so they come
// evenly, and never the same kind twice running. A trivia question, a joke and the fish have
// a second half (the answer, the punchline, the fortune) that a tap brings out.
//
// main.cpp is the game as the knob runs it, and DECISIONS.md says why it is as it is.
#pragma once
#include <utility>
#include <vector>

namespace cracker {

enum class Kind { trivia, charade, describe, joke, fish, crown, vote };
inline constexpr int kinds = 7;

struct Game {
  Kind kind = Kind::trivia;
  bool revealed = false;   // The second half is out.
  int pulled = 0;          // How many crackers so far.
  std::vector<Kind> bag;   // The kinds still to come before each has been out again.

  // Whether this kind has a second half.
  static bool halves(Kind kind) { return kind == Kind::trivia || kind == Kind::joke || kind == Kind::fish; }

  // The next cracker. `has(kind)` says whether the pack has anything of a kind, and
  // `random()` is a number nobody could guess. False, with nothing pulled, if the pack has
  // nothing of any kind.
  template <typename Has, typename Random> bool pull(Has &&has, Random &&random) {
    if (bag.empty()) {
      for (int each = 0; each < kinds; ++each)
        if (has(static_cast<Kind>(each))) bag.push_back(static_cast<Kind>(each));
      for (size_t last = bag.size(); last > 1; --last) std::swap(bag[last - 1], bag[random() % last]);
    }
    if (bag.empty()) return false;

    // Not the kind just had, where the bag has another. Only a new bag can begin with it.
    size_t pick = bag.size() - 1;
    for (size_t other = 0; pulled && bag[pick] == kind && other < bag.size(); ++other)
      if (bag[other] != kind) pick = other;
    kind = bag[pick];
    bag.erase(bag.begin() + pick);
    revealed = false;
    ++pulled;
    return true;
  }

  // A tap. True when the cracker is done with and the knob goes on to the next person.
  bool tap() {
    if (!pulled) return false;
    if (halves(kind) && !revealed) return revealed = true, false;
    return true;
  }
};

}  // namespace cracker
