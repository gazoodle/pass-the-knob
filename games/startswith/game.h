// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Starts With…: the rules, with no knob in them, so they are tested on a computer (game_test.cpp).
//
// The knob is spun for a letter, and everyone has the same questions to answer on their
// phone with something that starts with it, against the clock. Then the table marks the round
// a question at a time, and everyone's answers to it are shown at once. An answer stands
// unless someone challenges it from their phone, and then the table decides, which whoever
// holds the knob enters. Answers that are exactly the same are paired at once, and anyone may
// say on their phone that theirs is the same as another's, which the table decides too. A
// point is for an answer that stood and nobody else gave.
//
// Until 2026-12-15 each person read in turn and every answer was entered on the knob, with
// the owning up a step after it: 162 taps a round for four people, which a table of invented
// players gave up on. The owner chose this instead: a tap a question, and the rest by
// exception.
//
// People may be put in sides of any sizes. A side is only a way of scoring: everyone answers
// and scores for themselves, and a side's score is the average of its members'.
//
// The questions are not here. There are twelve sets of them, and set() says which a round uses.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace startswith {

// The numbers to tune.
// A game is long or short: at most so many rounds, of so many questions each. A short round
// uses the first of its set's questions.
struct Length {
  int rounds, questions;
};
inline constexpr Length long_game{12, 18}, short_game{8, 12};
inline constexpr int most_questions = 18;            // In a set, and so in a round.
inline constexpr int sets = 12;                      // Of questions. A round uses one.
inline constexpr int64_t countdown_ms = 5000;        // The letters whirling, and "3, 2, 1".
inline constexpr int64_t writing_ms = 180 * 1000;    // How long a round is written for.
inline constexpr int64_t all_done_ms = 3000;         // And how long after the last change, once every box is filled.
inline constexpr size_t longest_answer = 40;         // Bytes of an answer that are kept.
inline constexpr int fewest_players = 2;             // A point needs someone else to differ from.
// Q, U, V, X, Y and Z are left out: too few answers start with them.
inline constexpr std::string_view letters = "ABCDEFGHIJKLMNOPRSTW";
static_assert(long_game.rounds <= static_cast<int>(letters.size()), "a letter never comes twice in a game");

inline constexpr int nobody = -1;

// sides      People are put in sides, or not. The game starts when there are players enough.
// spin       The knob waits to be spun for the round's letter.
// countdown  The letter is chosen and writing is about to start.
// writing    Everyone answers, until the time is up.
// marking    A question's answers are shown, and the table settles what is disputed.
// marked     The round is marked. The next spin follows, or the end of the game.
// finished   The final scores.
enum class Phase : uint8_t { sides, spin, countdown, writing, marking, marked, finished };

// What became of one answer.
// nothing    The box was empty.
// valid      It stood, and nobody else had it: a point.
// invalid    The table would not have it.
// same       Someone else had it too.
enum class Mark : uint8_t { nothing, valid, invalid, same };

struct Player {
  int side = 0;    // 0 for nobody's side but their own.
  int banked = 0;  // Points from the rounds before this one.
  std::array<std::string, most_questions> answers;
  std::array<Mark, most_questions> marks{};
  // For the question being marked: whose answer the table agreed this one is the same as, and
  // whether the table would not have it.
  int like = -1;
  bool refused = false;
};

// Something the table is asked to decide, in the order it was raised. With `same`, `by` says
// their answer is the same as `about`'s. Otherwise `by` doubts that `about`'s will do.
struct Dispute {
  bool same;
  int by, about;
};

inline char lower(char letter) { return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter + 32) : letter; }

// An answer as it is kept: without the spaces round it, and no longer than longest_answer.
inline std::string tidy(std::string_view text) {
  const size_t first = text.find_first_not_of(' ');
  if (first == std::string_view::npos) return {};
  text = text.substr(first, text.find_last_not_of(' ') - first + 1);

  // Cut at the start of a character, not in the middle of one.
  size_t size = std::min(text.size(), longest_answer);
  while (size < text.size() && size > 0 && (static_cast<unsigned char>(text[size]) & 0xC0) == 0x80) --size;
  return std::string(text.substr(0, size));
}

// What two answers are compared by: their letters and figures, with capitals, spaces and
// punctuation ignored. Anything nearer than that ("Tom" and "Thomas") is for the table.
inline std::string plain(std::string_view text) {
  std::string out;
  for (const char letter : text) {
    const char small = lower(letter);
    if ((small >= 'a' && small <= 'z') || (small >= '0' && small <= '9') || static_cast<unsigned char>(small) >= 0x80) out += small;
  }
  return out;
}

// Whether an answer starts with the letter, with or without "a", "an" or "the" before it: "A
// Christmas Carol" starts with A and with C. Only the hint uses this. The table decides.
inline bool starts_with(std::string_view answer, char letter) {
  const auto first_is = [&](std::string_view text) { return !text.empty() && lower(text.front()) == lower(letter); };
  if (first_is(answer)) return true;

  for (const std::string_view article : {"a ", "an ", "the "}) {
    if (answer.size() <= article.size()) continue;
    if (std::equal(article.begin(), article.end(), answer.begin(), [](char one, char other) { return one == lower(other); }))
      return first_is(answer.substr(answer.find_first_not_of(' ', article.size())));
  }
  return false;
}

class Game {
 public:
  // `first_set` is the set of questions the first round uses, so that a table which always
  // stops early does not always see the same ones. The knob keeps where the last game ended.
  explicit Game(int first_set = 0) : first_set_(first_set) {}

  Phase phase() const { return phase_; }
  const Length &length() const { return length_; }
  int round() const { return round_; }    // 1 for the first. 0 before it.
  char letter() const { return letter_; } // Of this round. 0 before the first.
  int set() const { return (first_set_ + std::max(round_, 1) - 1) % sets; }
  int64_t go_at() const { return go_at_; }      // When writing starts.
  int64_t ends_at() const { return ends_at_; }  // And when it ends.
  int question() const { return question_; }    // The one being marked.
  int marked() const { return marked_; }        // How many of this round's are marked.
  const std::vector<Player> &players() const { return players_; }
  int count() const { return static_cast<int>(players_.size()); }
  bool can_start() const { return count() >= fewest_players; }
  // Who spins the knob for the round, and holds it until the round is marked: the next round's
  // while the knob waits to be spun, and this round's after. It goes round the table.
  int spinner() const { return count() == 0 ? nobody : std::max(phase_ <= Phase::spin ? round_ : round_ - 1, 0) % count(); }

  // A new player, and their number. They may arrive in the middle of a game, and in the
  // middle of marking have nothing to read out for that round.
  int join() {
    if (phase_ == Phase::finished) return nobody;
    players_.emplace_back();
    return count() - 1;
  }

  // Puts a player in a side, or with 0 in none. At any time, since it only changes the sums.
  bool side(int player, int side) {
    if (!is_player(player) || side < 0) return false;
    players_[player].side = side;
    return true;
  }

  // Each of these is false, with nothing changed, if it can't be done now.
  //
  // The table chooses a long game or a short one, before it begins.
  bool choose(const Length &length) {
    if (phase_ != Phase::sides) return false;
    length_ = length;
    return true;
  }

  // The sides are settled and the game begins.
  bool start() {
    if (phase_ != Phase::sides || !can_start()) return false;
    phase_ = Phase::spin;
    return true;
  }

  // The knob is spun. `chance` is a number nobody could guess, which picks the letter from
  // those this game has not had.
  bool spin(int64_t now, uint32_t chance) {
    if (phase_ != Phase::spin) return false;

    int left = 0;
    for (size_t at = 0; at < letters.size(); ++at) left += !(used_ >> at & 1);
    int pick = static_cast<int>(chance % static_cast<uint32_t>(left));
    for (size_t at = 0; at < letters.size(); ++at) {
      if ((used_ >> at & 1) || pick-- != 0) continue;
      used_ |= 1u << at;
      letter_ = letters[at];
      break;
    }

    for (Player &player : players_) player.answers.fill({}), player.marks.fill(Mark::nothing);
    ++round_;
    go_at_ = now + countdown_ms;
    ends_at_ = go_at_ + writing_ms;
    phase_ = Phase::countdown;
    return true;
  }

  // What time alone changes: the start of writing and its end.
  void tick(int64_t now) {
    if (phase_ == Phase::countdown && now >= go_at_) phase_ = Phase::writing;
    if (phase_ == Phase::writing && now >= ends_at_) stop();
  }

  // What a player has in a box, replacing what was there.
  bool answer(int player, int question, std::string_view text) {
    if (phase_ != Phase::writing || !is_player(player) || question < 0 || question >= length_.questions) return false;
    players_[player].answers[question] = tidy(text);
    return true;
  }

  // Whether every box is filled, so that the round is ending early.
  bool all_done() const { return phase_ == Phase::writing && filled() == count() * length_.questions; }

  // After an answer: when everyone has filled every box the round ends shortly, and not
  // at once, because the last box is filled by its first letter and the rest of the word is
  // still being typed. Each change starts the wait again, and an emptied box gives the
  // round its whole time back. (owner, 2026-12-16)
  void settle(int64_t now) {
    if (phase_ == Phase::writing) ends_at_ = all_done() ? std::min(go_at_ + writing_ms, now + all_done_ms) : go_at_ + writing_ms;
  }

  // Ends the writing now, for a table that has had enough of the round.
  bool stop() {
    if (phase_ != Phase::writing) return false;
    begin(0);
    return true;
  }

  // Each player's group for the question being marked: the lowest number among those whose
  // answers are the same as theirs, exactly or by the table's agreement. Nobody for an empty box.
  std::vector<int> groups() const {
    std::vector<int> group(players_.size(), nobody);
    std::vector<std::string> plains(players_.size());
    for (int player = 0; player < count(); ++player) {
      plains[player] = plain(players_[player].answers[question_]);
      if (!players_[player].answers[question_].empty()) group[player] = player;
    }
    for (bool changed = true; changed;) {
      changed = false;
      for (int one = 0; one < count(); ++one) {
        for (int other = one + 1; other < count(); ++other) {
          if (group[one] == nobody || group[other] == nobody || group[one] == group[other]) continue;
          if (plains[one] != plains[other] && players_[one].like != other && players_[other].like != one) continue;
          const int from = std::max(group[one], group[other]), to = std::min(group[one], group[other]);
          std::replace(group.begin(), group.end(), from, to);
          changed = true;
        }
      }
    }
    return group;
  }

  // What a player's answer to the question being marked is worth as things stand.
  Mark mark(int player) const {
    if (!is_player(player) || players_[player].answers[question_].empty()) return Mark::nothing;
    if (players_[player].refused) return Mark::invalid;
    const std::vector<int> group = groups();
    return std::count(group.begin(), group.end(), group[player]) > 1 ? Mark::same : Mark::valid;
  }

  // A player doubts that someone's answer will do. Their own may be doubted too, and one
  // already decided may be raised again, which is how a decision is put right.
  bool challenge(int by, int about) { return raise({false, by, about}); }

  // A player says their answer is the same as someone else's ("Tom" and "Thomas").
  bool claim(int by, int about) {
    if (by == about || !is_player(by) || players_[by].answers[question_].empty()) return false;
    const std::vector<int> group = groups();
    return is_player(about) && group[by] != group[about] && raise({true, by, about});
  }

  // What the table is to decide next, if anything.
  const Dispute *dispute() const { return disputes_.empty() ? nullptr : &disputes_.front(); }

  // The table's decision on it. An answer that is not allowed takes with it every answer that
  // is the same, scores nothing and costs nobody else anything.
  bool rule(bool yes) {
    if (phase_ != Phase::marking || disputes_.empty()) return false;
    const Dispute settled = disputes_.front();
    disputes_.erase(disputes_.begin());

    if (settled.same) {
      if (yes) players_[settled.by].like = settled.about;
    } else {
      const std::vector<int> group = groups();
      for (int player = 0; player < count(); ++player)
        if (group[player] == group[settled.about]) players_[player].refused = !yes;
    }
    return true;
  }

  // The tap that moves on: from a question with nothing left to decide to the next, and from
  // a marked round to the next spin or the end of the game.
  bool next() {
    if (phase_ == Phase::marking && disputes_.empty()) {
      settle();
      begin(question_ + 1);
    } else if (phase_ == Phase::marked) {
      bank();
      phase_ = round_ == length_.rounds ? Phase::finished : Phase::spin;
    } else {
      return false;
    }
    return true;
  }

  // Ends the game where it stands. The questions already marked count, and the one being
  // marked if nothing about it waits to be decided.
  bool finish() {
    if (phase_ == Phase::finished) return false;
    if (phase_ == Phase::marking && disputes_.empty()) settle();  // The table has seen it, and doubted nothing.
    bank();
    phase_ = Phase::finished;
    return true;
  }

  // A player's points: a point for each answer allowed that nobody else had, in the rounds
  // before this and in the questions of this round whose marking is finished.
  int points(int player) const {
    const Player &who = players_[player];
    return who.banked + static_cast<int>(std::count(who.marks.begin(), who.marks.begin() + marked_, Mark::valid));
  }

  // A side's score in tenths of a point: the average of its members' points, so that a big
  // side has no advantage. 0 for a side with nobody in it.
  int side_tenths(int side) const {
    int members = 0, total = 0;
    for (int player = 0; player < count(); ++player)
      if (players_[player].side == side) ++members, total += points(player);
    return members == 0 ? 0 : (total * 20 + members) / (members * 2);
  }

  // How many boxes a player has filled, and how many the whole table has.
  int filled(int player) const {
    const auto &answers = players_[player].answers;
    return static_cast<int>(std::count_if(answers.begin(), answers.end(), [](const std::string &answer) { return !answer.empty(); }));
  }
  int filled() const {
    int boxes = 0;
    for (int player = 0; player < count(); ++player) boxes += filled(player);
    return boxes;
  }

  // Whether a box holds an answer that doesn't start with the letter, for a gentle hint.
  bool off_letter(int player, int question) const {
    const std::string &answer = players_[player].answers[question];
    return !answer.empty() && !starts_with(answer, letter_);
  }

 private:
  bool is_player(int player) const { return player >= 0 && player < count(); }

  // Starts the marking of a question, passing over any that nobody answered.
  void begin(int question) {
    for (;; ++question) {
      if (question == length_.questions) {
        phase_ = Phase::marked;
        return;
      }
      question_ = question;
      disputes_.clear();
      for (Player &player : players_) player.like = nobody, player.refused = false;
      if (std::any_of(players_.begin(), players_.end(), [&](const Player &player) { return !player.answers[question].empty(); })) break;
      settle();
    }
    phase_ = Phase::marking;
  }

  // The question's marks are kept, and it counts from now on.
  void settle() {
    for (int player = 0; player < count(); ++player) players_[player].marks[question_] = mark(player);
    ++marked_;
  }

  // Puts something before the table, unless the same thing already waits.
  bool raise(const Dispute &raised) {
    if (phase_ != Phase::marking || !is_player(raised.by) || !is_player(raised.about) || players_[raised.about].answers[question_].empty()) return false;
    const auto waits = [&](const Dispute &other) { return other.same == raised.same && other.about == raised.about && (!raised.same || other.by == raised.by); };
    if (std::any_of(disputes_.begin(), disputes_.end(), waits)) return false;
    disputes_.push_back(raised);
    return true;
  }

  // Moves this round's points into each player's total.
  void bank() {
    for (int player = 0; player < count(); ++player) players_[player].banked = points(player);
    marked_ = 0;
  }

  std::vector<Player> players_;
  std::vector<Dispute> disputes_;  // What the table has still to decide about this question.
  Phase phase_ = Phase::sides;
  Length length_ = long_game;
  int first_set_;
  int round_ = 0;
  int question_ = 0;
  int marked_ = 0;  // Questions of this round whose marking is finished.
  uint32_t used_ = 0;  // A bit for each of `letters` this game has had.
  char letter_ = 0;
  int64_t go_at_ = 0, ends_at_ = 0;
};

}  // namespace startswith
