// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Well, Somebody Did, with nothing of the knob in them, so they are tested on
// this computer (game_test.cpp). main.cpp is the game as the knob runs it, and DECISIONS.md
// says why it is as it is.
//
// The knob asks the table a "Have you ever…?", and everyone answers yes or no in private on
// their phone. When the answers are in, the phones go down and the table agrees how many said
// yes, which whoever holds the knob sets with a twist and a tap. The number is shown, and the
// whole table scores: it is played together. Anyone who wants to tell the story does.
//
// Who said what is never shown and is not kept: when the answering closes, the rules keep how
// many answered and how many said yes, and forget the rest.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <utility>

namespace somebody {

// The numbers to tune.
inline constexpr int bullseye = 2, one_out = 1;  // What the table scores for a guess.
inline constexpr int fewest = 3;                 // People it takes: with two, a yes is known to the other.
inline constexpr int most_seats = 32;            // As many as the answers have bits for.
inline constexpr int questions = 8;              // In a round.

enum class Phase {
  waiting,   // Too few at the table to play.
  asking,    // The question is out, and the answers are coming in.
  guessing,  // The answering has closed, and the table agrees how many said yes.
  reveal,    // How many did is shown, with what the table scored.
  summary,   // The round's points.
};

struct Game {
  Phase phase = Phase::waiting;
  int players = 0;  // At the table when the round began. Someone who sits down later is in the next.
  int answered = 0; // How many had answered when the answering closed.
  int yeses = 0;    // How many of them said yes.
  int pointer = 0;  // Where the dial is.
  int guess = -1;   // What the table set, once it has.
  int asked = 0;    // Questions finished in this round. A skipped one is not counted.
  int score = 0;    // The table's points in this round.

  // The most a round can score.
  int most() const { return questions * bullseye; }
  // What the last guess scored.
  int points() const {
    const int out = std::abs(yeses - guess);
    return out == 0 ? bullseye : out == 1 ? one_out : 0;
  }
  // How many have answered the question that is out.
  int in() const { return phase == Phase::asking ? count(voted) : answered; }
  // Whether this seat has answered it, which a phone and the table may be told. What they
  // answered is told to nobody.
  bool has_answered(int seat) const { return plays(seat) && (voted >> seat & 1); }
  // What this seat answered, for its own phone alone: 1 yes, 0 no, -1 not yet, or not now.
  int answer_of(int seat) const { return has_answered(seat) ? static_cast<int>(said_yes >> seat & 1) : -1; }
  // Whether the answering can be closed with someone still to answer: enough have for a yes
  // not to be known.
  bool can_close() const { return phase == Phase::asking && count(voted) >= fewest; }

  // A round begins. False, and nothing begins, with too few.
  bool begin(int at_table) {
    *this = {};
    if (at_table < fewest) return false;
    players = std::min(at_table, most_seats);
    phase = Phase::asking;
    return true;
  }

  // A seat answers, or changes its answer, while the question is out. True if it was taken.
  // The answering closes when the last of the table has answered.
  bool vote(int seat, bool yes) {
    if (phase != Phase::asking || !plays(seat)) return false;
    voted |= bit(seat);
    said_yes = yes ? said_yes | bit(seat) : said_yes & ~bit(seat);
    if (count(voted) == players) close();
    return true;
  }

  // The question is put aside for another, and nobody's answer to it is kept. True if it was.
  bool skip() {
    if (phase != Phase::asking) return false;
    voted = said_yes = 0;
    return true;
  }

  // The knob was turned. True if the dial moved.
  bool turn(int detents) {
    if (phase != Phase::guessing) return false;
    const int was = std::exchange(pointer, std::clamp(pointer + detents, 0, answered));
    return pointer != was;
  }

  // A tap moves the game on. True if it did anything. While the question is out it closes
  // the answering, once enough have answered, so that a phone left in a pocket doesn't hold
  // the table. After the round's summary a new round begins with `at_table` people.
  bool tap(int at_table) {
    switch (phase) {
      case Phase::asking:
        if (!can_close()) return false;
        close();
        return true;
      case Phase::guessing:
        guess = pointer;
        score += points();
        ++asked;
        phase = Phase::reveal;
        return true;
      case Phase::reveal:
        if (asked >= questions) {
          phase = Phase::summary;
          return true;
        }
        guess = -1;
        answered = yeses = 0;
        phase = Phase::asking;
        return true;
      case Phase::summary:
        begin(at_table);
        return true;
      default:
        return false;
    }
  }

 private:
  uint32_t voted = 0;     // Seats that have answered the question that is out.
  uint32_t said_yes = 0;  // And those that said yes. Both are wiped when the answering closes.

  static uint32_t bit(int seat) { return uint32_t{1} << seat; }
  static int count(uint32_t seats) { return __builtin_popcount(seats); }
  bool plays(int seat) const { return seat >= 0 && seat < players; }

  // The answering closes: the two numbers are kept and who said what is forgotten.
  void close() {
    answered = count(voted);
    yeses = count(said_yes);
    voted = said_yes = 0;
    pointer = 0;
    phase = Phase::guessing;
  }
};

}  // namespace somebody
