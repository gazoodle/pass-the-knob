// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Trivia's rules: a multiple-choice quiz, everyone answering the same question at once.
//
// A game is so many questions, asked in rounds. Before each round the next person round the
// table picks its category. Every question has one right answer among four, or two for true
// or false, and a time to answer in, which ends early once everyone who is answering has. A
// Get Ready comes before each question, so that none arrives with no notice (owner,
// 2026-12-15), and nobody is shown the question until it is over. A
// right answer is a point, however quickly it came (owner, 2026-12-15: a bonus for speed
// would punish a child on the knob and anyone who reads slowly). A seat's answer can't be
// changed. The dial's can, until the question closes (owner, 2026-12-27: its answers are rows
// under 5 mm high, and people tapped the one next to the one they meant; engine/answers.h).
// The right one is then shown for a few seconds and the next question comes by itself, with
// no go-ahead. After any question the game may rest, for someone who asked for a break, until
// it is carried on.
//
// Everyone at the table is in the game, and so is whoever holds the knob once they have
// answered a question on it: they have no seat (`on_knob`).
//
// The rules know nothing of what the questions are: main.cpp reads them, and says how many
// answers each has and which is right. Nothing here reads a clock or rolls a die either, so
// game_test.cpp can check it.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace trivia {

// The numbers to tune.
inline constexpr int64_t ready_ms = 3000;    // The Get Ready before each question.
inline constexpr int64_t answer_ms = 20000;  // To answer in.
inline constexpr int64_t reveal_ms = 8000;   // The right answer is shown for this long, with the faces flying to it first.
inline constexpr int round_size = 5;         // Questions to a category picked.
inline constexpr std::array<int, 3> lengths{10, 20, 40};  // What a game may be, in questions.
inline constexpr int most_answers = 4;

inline constexpr int nobody = -1;
inline constexpr int on_knob = -1;  // Whoever holds the knob, where a player is named.

enum class Phase { lobby, picking, ready, asking, reveal, resting, finished };

class Game {
 public:
  Phase phase() const { return phase_; }
  int count() const { return static_cast<int>(seats_.size()); }
  int length() const { return length_; }
  int asked() const { return asked_; }      // How many questions have been asked, this one included.
  int picker() const { return picker_; }    // Whose pick the round is.
  int answers() const { return answers_; }  // How many the question has.
  int right() const { return right_; }      // Which is right.
  int64_t asked_at() const { return asked_at_; }  // The Get Ready is over, and the question is shown.
  int64_t ends_at() const { return ends_at_; }  // The time to answer ends, or the right answer goes.
  bool holder_plays() const { return knob_.plays; }
  // Whether a new question may be asked now (ask()).
  bool due() const { return due_; }

  // A seat's place in the game, or the holder's.
  int points(int who) const { return player(who).points; }
  int answer(int who) const { return player(who).answer; }  // What they chose, or `nobody`.
  bool answered(int who) const { return answer(who) != nobody; }

  // Seats are appended. A newcomer can watch an open question but cannot change its outcome.
  bool watching(int seat) const {
    return (phase_ == Phase::asking || phase_ == Phase::reveal) && seat >= eligible_;
  }

  int join() {
    seats_.emplace_back();
    return count() - 1;
  }

  bool choose(int length) {
    if (phase_ != Phase::lobby || std::find(lengths.begin(), lengths.end(), length) == lengths.end()) return false;
    length_ = length;
    return true;
  }

  // With no active seats the table shares the dial, including both category picks.
  bool start(bool shared = false) {
    if (phase_ != Phase::lobby) return false;
    shared = shared || count() == 0;
    if (shared) length_ = lengths.front();
    for (Player &who : seats_) who = {};
    knob_ = {};
    knob_.plays = shared;
    asked_ = 0, picker_ = shared ? on_knob : 0;
    phase_ = Phase::picking;
    return true;
  }

  // The round's category is picked, and its first question is due.
  bool pick() {
    if (phase_ != Phase::picking) return false;
    due_ = true;
    return true;
  }

  // The next question, which has this many answers, of which this one is right. It is asked
  // once everyone has had the time to get ready.
  bool ask(int answers, int right, int64_t now) {
    if (!due_ || answers < 2 || answers > most_answers || right < 0 || right >= answers) return false;
    for (Player &who : seats_) who.answer = nobody;
    knob_.answer = nobody;
    answers_ = answers, right_ = right;
    asked_at_ = now + ready_ms, ends_at_ = asked_at_ + answer_ms;
    ++asked_;
    due_ = false;
    phase_ = Phase::ready;
    return true;
  }

  // Someone answers: a seat once, and the holder as often as they change their mind, which
  // is false for the answer they have already. The holder's first brings them into the game.
  bool answer(int who, int choice) {
    if (phase_ != Phase::asking || who < on_knob || who >= count() || watching(who) || choice < 0 || choice >= answers_) return false;
    if (who == on_knob ? choice == knob_.answer : answered(who)) return false;
    player(who).answer = choice;
    if (who == on_knob) knob_.plays = true;
    return true;
  }

  // The time to answer is over, by the clock or because everyone has: the points are given
  // and the right answer is shown.
  bool close(int64_t now) {
    if (phase_ != Phase::asking) return false;
    for (Player &who : seats_) who.points += who.answer == right_;
    knob_.points += knob_.answer == right_;
    ends_at_ = now + reveal_ms;
    phase_ = Phase::reveal;
    return true;
  }

  // The right answer has been seen, and whoever plays on the knob alone taps to go on.
  bool seen(int64_t now) {
    if (phase_ != Phase::reveal) return false;
    ends_at_ = now;
    return true;
  }

  // The clock. True if anything changed. The question is asked when the Get Ready is over. When the right answer has been shown for long
  // enough the game goes on: it is over, or it rests if a break was asked for, or the next
  // round is picked, or the round's next question is due.
  bool tick(int64_t now, bool rest) {
    if (phase_ == Phase::ready) {
      if (now < asked_at_) return false;
      eligible_ = count();
      phase_ = Phase::asking;
      return true;
    }
    if (phase_ == Phase::asking && now >= ends_at_) return close(now);
    if (phase_ != Phase::reveal || due_ || now < ends_at_) return false;
    if (asked_ >= length_) phase_ = Phase::finished;
    else if (rest) phase_ = Phase::resting;
    else onwards();
    return true;
  }

  // The break is over.
  bool carry_on() {
    if (phase_ != Phase::resting || due_) return false;
    onwards();
    return true;
  }

  // Another game for the same table, of the same length.
  bool again() {
    if (phase_ != Phase::finished) return false;
    phase_ = Phase::lobby;
    return true;
  }

 private:
  struct Player {
    int points = 0;
    int answer = nobody;
    bool plays = false;  // The holder's alone: they have answered a question in this game.
  };
  Player &player(int who) { return who == on_knob ? knob_ : seats_[who]; }
  const Player &player(int who) const { return who == on_knob ? knob_ : seats_[who]; }

  // After a question: the next person's pick if the round is over, or its next question.
  void onwards() {
    if (asked_ % round_size == 0) {
      if (picker_ != on_knob) picker_ = (picker_ + 1) % count();
      phase_ = Phase::picking;
    } else {
      due_ = true;
    }
  }

  Phase phase_ = Phase::lobby;
  std::vector<Player> seats_;
  Player knob_;
  int length_ = lengths[1];
  int asked_ = 0, picker_ = 0;
  int eligible_ = 0;
  int answers_ = 0, right_ = 0;
  int64_t asked_at_ = 0, ends_at_ = 0;
  bool due_ = false;
};

}  // namespace trivia
