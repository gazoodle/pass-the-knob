// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of How Much of a Knob?, with nothing of the knob in them, so they are tested on
// this computer (game_test.cpp). main.cpp is the game as the knob runs it.
//
// The knob shows a piece of behaviour, and whoever holds it reads it out and sets in secret
// what they think it deserves, from 0, perfectly reasonable, to 10, absolute knob. The knob
// goes to the next person round the table, and everyone but the one who set it agrees where
// they think it was put. Both are shown, and the whole table scores: it is played together,
// against the scale. Whoever set the table's guess has the knob, so the next behaviour is
// theirs to score. A round is over when everyone has scored one.
#pragma once
#include <algorithm>
#include <cstdlib>
#include <utility>

namespace howmuch {

// The numbers to tune.
inline constexpr int lowest = 0, highest = 10, centre = 5;  // The scale, and where the dial starts.
inline constexpr int bullseye = 2, one_out = 1;             // What the table scores for a guess.
inline constexpr int fewest = 2;                            // People it takes: one to score, one to guess.

enum class Phase {
  waiting,   // Too few at the table to play.
  handing,   // The knob is on its way to whoever scores the next behaviour, or guesses this one.
  reading,   // Whoever scores it has the knob, and reads the behaviour out.
  rating,    // They set what it deserves, in secret.
  guessing,  // The next person has the knob, and sets what the table agrees on.
  reveal,    // Both are shown, with what the table scored.
  summary,   // Everyone has scored one: the round's points.
};

struct Game {
  Phase phase = Phase::waiting;
  int players = 0;       // At the table when the round began. Someone who sits down later is in the next.
  int rater = 0;         // The seat whose opinion this turn is about.
  int pointer = centre;  // Where the dial is.
  int secret = -1;       // What the rater set, once they have.
  int guess = -1;        // What the table set, once it has.
  int turns = 0;         // Turns finished in this round.
  int score = 0;         // The table's points in this round.

  // Whoever sets the table's guess: the next person round the table, who scores the next behaviour.
  int guesser() const { return (rater + 1) % players; }
  // Whose hands the knob is in, or is on its way to.
  int holder() const { return secret < 0 || phase == Phase::summary ? rater : guesser(); }
  // The most a round can score.
  int most() const { return players * bullseye; }
  // What the last guess scored.
  int points() const {
    const int out = std::abs(secret - guess);
    return out == 0 ? bullseye : out == 1 ? one_out : 0;
  }

  // A round begins with the knob going to `first`. False, and nothing begins, with too few.
  bool begin(int at_table, int first) {
    *this = {};
    if (at_table < fewest) return false;
    players = at_table;
    rater = first % at_table;
    phase = Phase::handing;
    return true;
  }

  // Whoever the knob was on its way to has it.
  void taken() {
    if (phase != Phase::handing) return;
    phase = secret < 0 ? Phase::reading : Phase::guessing;
    pointer = centre;
  }

  // The knob was turned. True if the dial moved.
  bool turn(int detents) {
    if (phase != Phase::rating && phase != Phase::guessing) return false;
    const int was = std::exchange(pointer, std::clamp(pointer + detents, lowest, highest));
    return pointer != was;
  }

  // A tap moves the turn on. True if it did anything. After the rater's score is set the knob
  // goes to the guesser (handing), and after the round's summary a new round begins with
  // `at_table` people, the knob staying where it is.
  bool tap(int at_table) {
    switch (phase) {
      case Phase::reading:
        phase = Phase::rating;
        return true;
      case Phase::rating:
        secret = pointer;
        phase = Phase::handing;
        return true;
      case Phase::guessing:
        guess = pointer;
        score += points();
        ++turns;
        phase = Phase::reveal;
        return true;
      case Phase::reveal:
        if (turns >= players) {
          phase = Phase::summary;
          rater = guesser();  // They have the knob, and the next round starts with them.
          return true;
        }
        next(guesser());
        return true;
      case Phase::summary: {
        const int first = rater;
        if (begin(at_table, first)) phase = Phase::reading;  // They have the knob already.
        return true;
      }
      default:
        return false;
    }
  }

 private:
  // The next turn, with the knob already in the hands of whoever scores it.
  void next(int seat) {
    rater = seat;
    secret = guess = -1;
    pointer = centre;
    phase = Phase::reading;
  }
};

}  // namespace howmuch
