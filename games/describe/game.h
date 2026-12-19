// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Round the Houses: the rules, with no knob in them, so they are tested on a computer (game_test.cpp).
//
// The table plays in pairs. One of a pair holds the knob, which shows a famous person, a place
// or a thing, and describes it to their partner without saying it. Every one the partner
// guesses in the time is a point for the pair, and the describer may skip any that is going
// nowhere, for no points (owner, 2026-12-16; it was one a turn). Then the knob goes to the partner, who describes while the first one guesses,
// and then to the next pair. A round is a turn for everyone, and the rounds go on until the
// table has had enough and finishes the game.
//
// The describer says when a guess is right. The table may instead have someone from another
// pair adjudicate each turn: they see the word too, say when a guess is right, and call a foul
// when the describer says the word, which loses it.
//
// People pair themselves: one asks another, and they are a pair when the other asks back. The
// marshal may pair any two. Nobody is ever in a team of three.
//
// The game is in pairs only if everyone has a partner, which an odd table can't manage. If
// anyone hasn't, it is each for themselves, and the pairs count for nothing. One is the
// quizmaster for a round: they keep the knob and describe to each of the others in turn, a
// turn apiece. Whoever guesses scores what they get, and the quizmaster scores the average
// of the round's turns, to the nearest point, so that describing well is worth as much as
// guessing well. Then the next is quizmaster.
//
// Two play this way too (owner, 2026-12-15): each describes to the other in turn. With two
// the describer is paid nothing, because their average would be what the other had just
// scored, and the two would be level for ever.
//
// Anyone may sit a game out, and the marshal may sit anyone out, which is what
// becomes of someone seated by mistake or gone home.
//
// The words are not here. The knob deals one whenever word() changes (main.cpp).
#pragma once
#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

namespace describe {

// The numbers to tune.
inline constexpr int64_t turn_ms = 60 * 1000;  // How long a turn lasts.
inline constexpr int64_t ready_ms = 5000;      // The Get Ready before it, which main.cpp keeps.
inline constexpr int64_t dead_ms = 700;        // A tap this soon after a new word is a slip, and counts for nothing (main.cpp).
inline constexpr int64_t stuck_ms = 10 * 1000; // A word showing this long has the dial point out the skip (main.cpp).
inline constexpr int fewest_pairs = 2;         // A game needs someone to play against.
inline constexpr int fewest_alone = 2;         // Each for themselves: a quizmaster and someone to guess.
inline constexpr int child_under = 12;         // The easier words are for a pair with anyone younger.

inline constexpr int nobody = -1;

// pairing    People choose their partners. The game starts when there are people enough.
// passing    The knob is on its way to whoever describes next. A quizmaster keeps it for
//            their round, so it is passed only between rounds when each is for themselves.
// ready      They have it, and start their turn when they like.
// playing    The turn, until its time is up.
// over       The turn's result. The next turn follows, or the game is finished here.
// finished   The final scores.
enum class Phase { pairing, passing, ready, playing, over, finished };

struct Pair {
  int one, other;  // Seats. `one` describes first.
  int points = 0;
};

// Someone in a game of each for themselves.
struct Player {
  int seat;
  int points = 0;
};

class Game {
 public:
  Phase phase() const { return phase_; }
  const std::vector<Pair> &pairs() const { return pairs_; }
  const std::vector<Player> &players() const { return players_; }  // Of a game each for themselves.

  // Who is in the game a start would begin: everyone of the `seats` at the table who isn't
  // sitting out. It is in pairs if each of them has a partner, and otherwise each for
  // themselves.
  bool out(int seat) const { return seat >= 0 && seat < static_cast<int>(out_.size()) && out_[seat]; }
  int in(int seats) const {
    int count = 0;
    for (int seat = 0; seat < seats; ++seat) count += !out(seat);
    return count;
  }
  bool in_pairs(int seats) const { return count() >= fewest_pairs && 2 * count() == in(seats); }
  bool can_start(int seats) const { return in_pairs(seats) || in(seats) >= fewest_alone; }
  // Whether the game that is on, or was last, is each for themselves.
  bool solo() const { return solo_; }

  // One team can share the dial without either person taking a seat.
  void share() {
    pairs_ = {{nobody, nobody}};
    phase_ = Phase::ready;
  }
  bool shared() const { return !pairs_.empty() && pairs_.front().one == nobody; }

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
    if (!may_pair(seat, other, seats) || out(seat) || out(other) || partner(seat) != nobody || partner(other) != nobody) return false;
    asked_.resize(seats, nobody);
    if (asked_[other] != seat) {
      asked_[seat] = other;
      return true;
    }
    return pair(seat, other, seats);
  }
  // The marshal pairs two, whoever they were with before, sitting out or not.
  bool pair(int one, int other, int seats) {
    if (!may_pair(one, other, seats)) return false;
    split(one), split(other);
    sit_out(one, false, seats), sit_out(other, false, seats);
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

  // A seat sits the next game out, with no partner, or comes back in.
  bool sit_out(int seat, bool out, int seats) {
    if (phase_ != Phase::pairing || seat < 0 || seat >= seats || out == this->out(seat)) return false;
    if (out) split(seat);
    out_.resize(seats, false);
    out_[seat] = out;
    // Nobody need go on asking for someone who is out.
    for (int &wanted : asked_)
      if (out && wanted == seat) wanted = nobody;
    return true;
  }

  // Whether someone not in the turn adjudicates it. The table says, between turns.
  bool adjudicated() const { return adjudicated_; }
  bool adjudicate(bool on) {
    if (phase_ == Phase::playing) return false;
    adjudicated_ = on;
    return true;
  }

  // The turn that is on, or is next.
  int turn() const { return turn_; }
  int round() const { return turn_ / turns() + 1; }
  const Pair &playing() const { return pairs_[turn_ / 2 % count()]; }  // In pairs only.
  int describer() const { return solo_ ? players_[quizmaster()].seat : turn_ % 2 ? playing().other : playing().one; }
  int guesser() const { return solo_ ? guessing().seat : turn_ % 2 ? playing().one : playing().other; }
  // What the side whose turn it is has in all: the pair, or whoever guesses.
  int points() const { return solo_ ? guessing().points : playing().points; }
  int adjudicator() const { return adjudicator_; }  // This turn's, or nobody.

  int word() const { return word_; }      // Goes up each time a new word is wanted.
  int right() const { return right_; }    // This turn's points.
  int fouls() const { return fouls_; }
  int skipped() const { return skipped_; }  // This turn's, for the room to see who swipes.
  // The seconds left of the turn, rounded up, so the last second reads 1.
  int left(int64_t now) const { return phase_ == Phase::playing ? static_cast<int>(std::max<int64_t>(0, ends_at_ - now + 999) / 1000) : 0; }
  int64_t ends_at() const { return ends_at_; }

  // The game starts: the knob goes to the first describer.
  bool begin(int seats) {
    if (phase_ != Phase::pairing || !can_start(seats)) return false;
    solo_ = !in_pairs(seats);
    players_.clear();
    for (int seat = 0; solo_ && seat < seats; ++seat)
      if (!out(seat)) players_.push_back({seat});
    for (Pair &pair : pairs_) pair.points = 0;
    turn_ = round_right_ = 0;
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
    if (solo_) ++guessing().points, ++round_right_;
    else ++pairs_[turn_ / 2 % count()].points;
    ++word_;
    return true;
  }
  bool skip() {
    if (phase_ != Phase::playing) return false;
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
  // The clock. True when it ends the turn, and with the round's last the quizmaster is paid.
  bool tick(int64_t now) {
    if (phase_ != Phase::playing || now < ends_at_) return false;
    phase_ = Phase::over;
    if (solo_ && last_of_round()) pay_quizmaster();
    return true;
  }

  // After a turn: the knob goes to whoever describes next, if they haven't got it already,
  // or the game is finished.
  bool next() {
    if (phase_ != Phase::over) return false;
    const int had = describer();
    ++turn_;
    phase_ = describer() == had ? Phase::ready : Phase::passing;
    return true;
  }
  // A quizmaster whose round is cut short is paid for the turns there were.
  bool finish() {
    if (!move(Phase::over, Phase::finished)) return false;
    if (solo_ && !last_of_round()) pay_quizmaster();
    return true;
  }
  // And after the final scores, the same people may play again, or change partners first.
  bool again() { return move(Phase::finished, Phase::pairing); }

 private:
  int count() const { return static_cast<int>(pairs_.size()); }
  int alone() const { return static_cast<int>(players_.size()); }
  // A round's turns: two for each pair, or one for each the quizmaster describes to.
  int turns() const { return solo_ ? alone() - 1 : 2 * count(); }
  // Each for themselves: who is quizmaster, by their place in players_, and who guesses, the
  // others in order from the one after the quizmaster.
  int quizmaster() const { return turn_ / turns() % alone(); }
  const Player &guessing() const { return players_[(quizmaster() + 1 + turn_ % turns()) % alone()]; }
  Player &guessing() { return const_cast<Player &>(std::as_const(*this).guessing()); }
  bool last_of_round() const { return turn_ % turns() == turns() - 1; }
  // The average of the round's turns so far, to the nearest point, and the round starts again.
  // Not with two, who would always be level (above).
  void pay_quizmaster() {
    const int played = turn_ % turns() + 1;
    if (alone() > 2) players_[quizmaster()].points += (2 * round_right_ + played) / (2 * played);
    round_right_ = 0;
  }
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
  std::vector<bool> out_;     // Who is sitting out, by seat.
  std::vector<Player> players_;  // In seat order, which is the order they are quizmaster in.
  bool solo_ = false;
  int round_right_ = 0;       // What has been guessed in this quizmaster's round.
  bool adjudicated_ = false;
  int adjudicator_ = nobody;
  int turn_ = 0;              // How many turns have been finished or started before this one.
  int64_t ends_at_ = 0;
  int word_ = 0, right_ = 0, fouls_ = 0, skipped_ = 0;
};

}  // namespace describe
