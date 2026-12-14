// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Round the Houses: the rules, with no knob in them, so they are tested on a computer (game_test.cpp).
//
// The table plays in pairs. One of a pair holds the knob, which shows a famous person, a place
// or a thing, and describes it to their partner without saying it. Every one the partner
// guesses in the time is a point for the pair, and the describer may skip one a turn that is
// going nowhere. Then the knob goes to the partner, who describes while the first one guesses,
// and then to the next pair. A round is a turn for everyone, and the rounds go on until the
// table has had enough and finishes the game.
//
// The describer says when a guess is right. The table may instead have someone from another
// pair adjudicate each turn: they see the word too, say when a guess is right, and call a foul
// when the describer says the word, which loses it.
//
// People pair themselves: one asks another, and they are a pair when the other asks back. The
// first at the table may pair any two. Whoever has no partner sits the game out, so nobody is
// ever in a team of three.
//
// The words are not here. The knob deals one whenever word() changes (main.cpp).
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

namespace describe {

// The numbers to tune.
inline constexpr int64_t turn_ms = 60 * 1000;  // How long a turn lasts.
inline constexpr int skips = 1;                // How many words a describer may skip in a turn.
inline constexpr int fewest_pairs = 2;         // A game needs someone to play against.
inline constexpr int child_under = 12;         // The easier words are for a pair with anyone younger.

inline constexpr int nobody = -1;

// pairing    People choose their partners. The game starts when there are pairs enough.
// passing    The knob is on its way to whoever describes next.
// ready      They have it, and start their turn when they like.
// playing    The turn, until its time is up.
// over       The turn's result. The next turn follows, or the game is finished here.
// finished   The final scores.
enum class Phase { pairing, passing, ready, playing, over, finished };

struct Pair {
  int one, other;  // Seats. `one` describes first.
  int points = 0;
};

class Game {
 public:
  Phase phase() const { return phase_; }
  const std::vector<Pair> &pairs() const { return pairs_; }
  bool can_start() const { return static_cast<int>(pairs_.size()) >= fewest_pairs; }

  // The seat's partner, or nobody; and who it has asked, if they haven't asked back yet.
  int partner(int seat) const {
    for (const Pair &pair : pairs_) {
      if (pair.one == seat) return pair.other;
      if (pair.other == seat) return pair.one;
    }
    return nobody;
  }
  int asked(int seat) const { return seat >= 0 && seat < static_cast<int>(asked_.size()) ? asked_[seat] : nobody; }

  // Pairing. Each is false, with nothing changed, if it can't be done now.
  //
  // A seat asks another to be its partner. If the other has asked for this one, they are a pair.
  bool ask(int seat, int other, int seats) {
    if (!may_pair(seat, other, seats) || partner(seat) != nobody || partner(other) != nobody) return false;
    asked_.resize(seats, nobody);
    if (asked_[other] != seat) {
      asked_[seat] = other;
      return true;
    }
    return pair(seat, other, seats);
  }
  // The first at the table pairs two, whoever they were with before.
  bool pair(int one, int other, int seats) {
    if (!may_pair(one, other, seats)) return false;
    split(one), split(other);
    asked_.resize(seats, nobody);
    // Neither is asking anyone now, and nobody need go on asking for either.
    for (int &wanted : asked_)
      if (wanted == one || wanted == other) wanted = nobody;
    asked_[one] = asked_[other] = nobody;
    pairs_.push_back({one, other});
    return true;
  }
  // A seat leaves its pair, or takes back its asking.
  bool split(int seat) {
    if (phase_ != Phase::pairing) return false;
    const auto found = std::find_if(pairs_.begin(), pairs_.end(), [seat](const Pair &pair) { return pair.one == seat || pair.other == seat; });
    const bool asking = asked(seat) != nobody;
    if (asking) asked_[seat] = nobody;
    if (found == pairs_.end()) return asking;
    pairs_.erase(found);
    return true;
  }

  // Whether someone from another pair adjudicates each turn. The table says, between turns.
  bool adjudicated() const { return adjudicated_; }
  bool adjudicate(bool on) {
    if (phase_ == Phase::playing) return false;
    adjudicated_ = on;
    return true;
  }

  // The turn that is on, or is next.
  int turn() const { return turn_; }
  int round() const { return turn_ / (2 * count()) + 1; }
  const Pair &playing() const { return pairs_[turn_ / 2 % count()]; }
  int describer() const { return turn_ % 2 ? playing().other : playing().one; }
  int guesser() const { return turn_ % 2 ? playing().one : playing().other; }
  int adjudicator() const { return adjudicator_; }  // This turn's, or nobody.

  int word() const { return word_; }      // Goes up each time a new word is wanted.
  int right() const { return right_; }    // This turn's points.
  int fouls() const { return fouls_; }
  bool can_skip() const { return skipped_ < skips; }
  // The seconds left of the turn, rounded up, so the last second reads 1.
  int left(int64_t now) const { return phase_ == Phase::playing ? static_cast<int>(std::max<int64_t>(0, ends_at_ - now + 999) / 1000) : 0; }
  int64_t ends_at() const { return ends_at_; }

  // The game starts: the knob goes to the first describer.
  bool begin() {
    if (phase_ != Phase::pairing || !can_start()) return false;
    for (Pair &pair : pairs_) pair.points = 0;
    turn_ = 0;
    phase_ = Phase::passing;
    return true;
  }
  // Whoever describes next has the knob.
  bool passed() { return move(Phase::passing, Phase::ready); }
  // They start their turn. `adjudicator` is the seat that adjudicates it, if anyone does.
  bool start(int64_t now, int adjudicator) {
    if (!move(Phase::ready, Phase::playing)) return false;
    ends_at_ = now + turn_ms;
    adjudicator_ = adjudicated_ ? adjudicator : nobody;
    right_ = fouls_ = skipped_ = 0;
    ++word_;
    return true;
  }

  // What happens to the word that is showing. Each asks for another.
  bool correct() {
    if (phase_ != Phase::playing) return false;
    ++right_;
    ++pairs_[turn_ / 2 % count()].points;
    ++word_;
    return true;
  }
  bool skip() {
    if (phase_ != Phase::playing || !can_skip()) return false;
    ++skipped_;
    ++word_;
    return true;
  }
  bool foul() {
    if (phase_ != Phase::playing) return false;
    ++fouls_;
    ++word_;
    return true;
  }
  // The clock. True when it ends the turn.
  bool tick(int64_t now) { return phase_ == Phase::playing && now >= ends_at_ && move(Phase::playing, Phase::over); }

  // After a turn: the knob goes to whoever describes next, or the game is finished.
  bool next() {
    if (!move(Phase::over, Phase::passing)) return false;
    ++turn_;
    return true;
  }
  bool finish() { return move(Phase::over, Phase::finished); }
  // And after the final scores, the same pairs may play again, or change partners first.
  bool again() { return move(Phase::finished, Phase::pairing); }

 private:
  int count() const { return static_cast<int>(pairs_.size()); }
  bool may_pair(int one, int other, int seats) const {
    return phase_ == Phase::pairing && one != other && one >= 0 && other >= 0 && one < seats && other < seats;
  }
  bool move(Phase from, Phase to) {
    if (phase_ != from) return false;
    phase_ = to;
    return true;
  }

  Phase phase_ = Phase::pairing;
  std::vector<Pair> pairs_;   // In the order they were made, which is the order they play in.
  std::vector<int> asked_;    // Who each seat has asked, by seat.
  bool adjudicated_ = false;
  int adjudicator_ = nobody;
  int turn_ = 0;              // How many turns have been finished or started before this one.
  int64_t ends_at_ = 0;
  int word_ = 0, right_ = 0, fouls_ = 0, skipped_ = 0;
};

}  // namespace describe
