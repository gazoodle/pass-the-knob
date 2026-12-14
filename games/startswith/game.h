// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Starts With…: the rules, with no knob in them, so they are tested on a computer (game_test.cpp).
//
// The knob is spun for a letter, and everyone has the same questions to answer on their
// phone with something that starts with it, against the clock. Then the table marks the round
// a question at a time. Each person in turn reads the question and their answer aloud, and the
// table decides whether it will do, which whoever holds the knob enters. Anyone who had the
// same answer owns up on their phone, and the knob names anyone with exactly the same answer
// who has not. A point is for an answer the table allowed and nobody else gave.
//
// People may be put in sides of any sizes. A side is only a way of scoring: everyone answers
// and scores for themselves, and a side's score is the average of its members'.
//
// The questions are not here. There are twelve sets of them, and set() says which a round uses.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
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
// reading    Marking: the reader reads the question and their answer, and the table decides.
// owning     Marking: the answer was allowed, and those who had the same own up.
// summary    Marking: everyone has read, and the question's marks are shown.
// marked     The round is marked. The next spin follows, or the end of the game.
// finished   The final scores.
enum class Phase : uint8_t { sides, spin, countdown, writing, reading, owning, summary, marked, finished };

// What became of one answer.
// waiting    Not read out yet.
// nothing    The box was empty.
// valid      Allowed, and nobody else had it: a point.
// invalid    Not allowed.
// same       Someone else had it too, and this player owned up or was the one who read it.
// caught     Someone else had exactly the same, and this player did not own up.
enum class Mark : uint8_t { waiting, nothing, valid, invalid, same, caught };

struct Player {
  int side = 0;    // 0 for nobody's side but their own.
  int banked = 0;  // Points from the rounds before this one.
  std::array<std::string, most_questions> answers;
  std::array<Mark, most_questions> marks{};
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
  int reader() const { return reader_; }        // Who is reading it out, or nobody.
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
    if (phase_ > Phase::writing) players_.back().marks.fill(Mark::nothing);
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

    for (Player &player : players_) player.answers.fill({}), player.marks.fill(Mark::waiting);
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

  // Ends the writing now, for a table that has had enough of the round.
  bool stop() {
    if (phase_ != Phase::writing) return false;
    begin(0);
    return true;
  }

  // The table's decision on what the reader read out. An answer that is not allowed scores
  // nothing and costs nobody else anything.
  bool verdict(bool valid) {
    if (phase_ != Phase::reading) return false;

    Undo before{reader_, {}};
    for (const Player &player : players_) before.marks.push_back(player.marks[question_]);
    undo_ = std::move(before);

    if (valid) {
      owned_.clear();
      phase_ = Phase::owning;
    } else {
      players_[reader_].marks[question_] = Mark::invalid;
      call_reader();
    }
    return true;
  }

  // A player owns up to having the reader's answer, or with `on` false takes that back. It
  // may be someone who has not read yet, who then does not, or someone whose answer was
  // allowed earlier in the question and now turns out to be the same thing.
  bool snap(int player, bool on) {
    if (phase_ != Phase::owning || !is_player(player) || player == reader_) return false;
    Mark &mark = players_[player].marks[question_];
    const auto owned = std::find_if(owned_.begin(), owned_.end(), [&](const auto &entry) { return entry.first == player; });

    if (on) {
      if (owned != owned_.end() || (mark != Mark::waiting && mark != Mark::valid)) return false;
      owned_.emplace_back(player, mark);
      mark = Mark::same;
    } else {
      if (owned == owned_.end()) return false;
      mark = owned->second;
      owned_.erase(owned);
    }
    return true;
  }

  // Whether a player has owned up to the answer being read, and may still take it back.
  bool owned(int player) const {
    return std::any_of(owned_.begin(), owned_.end(), [&](const auto &entry) { return entry.first == player; });
  }

  // The tap that moves on: from the owning up to the next reader, from a question's marks to
  // the next question, and from a marked round to the next spin or the end of the game.
  bool next() {
    if (phase_ == Phase::owning) {
      // Anyone left with exactly the reader's answer is caught out, and shares its fate.
      const std::string read = plain(players_[reader_].answers[question_]);
      bool shared = !owned_.empty();
      for (int player = 0; player < count(); ++player) {
        Mark &mark = players_[player].marks[question_];
        if (player == reader_ || mark != Mark::waiting || plain(players_[player].answers[question_]) != read) continue;
        mark = Mark::caught;
        shared = true;
      }
      players_[reader_].marks[question_] = shared ? Mark::same : Mark::valid;
      owned_.clear();
      call_reader();
    } else if (phase_ == Phase::summary) {
      ++marked_;
      if (question_ + 1 < length_.questions) begin(question_ + 1);
      else phase_ = Phase::marked;
    } else if (phase_ == Phase::marked) {
      bank();
      phase_ = round_ == length_.rounds ? Phase::finished : Phase::spin;
    } else {
      return false;
    }
    return true;
  }

  // Takes back the last decision on this question, and whatever owning up followed it, so
  // that the same reader's answer is decided again.
  bool undo() {
    if (!undo_) return false;
    for (size_t player = 0; player < undo_->marks.size(); ++player) players_[player].marks[question_] = undo_->marks[player];
    reader_ = undo_->reader;
    owned_.clear();
    undo_.reset();
    phase_ = Phase::reading;
    return true;
  }

  // Ends the game where it stands. The questions already marked count, and no others.
  bool finish() {
    if (phase_ == Phase::finished) return false;
    if (phase_ == Phase::summary) ++marked_;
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
  struct Undo {
    int reader;
    std::vector<Mark> marks;  // Every player's for the question, before the decision.
  };

  bool is_player(int player) const { return player >= 0 && player < count(); }

  // Starts the marking of a question. Empty boxes are marked at once and never read out.
  void begin(int question) {
    question_ = question;
    undo_.reset();
    for (Player &player : players_) player.marks[question] = player.answers[question].empty() ? Mark::nothing : Mark::waiting;
    call_reader();
  }

  // Whoever reads next: the first still waiting, starting one further round the table for
  // each question, so nobody always reads first. With nobody left, the question's summary.
  void call_reader() {
    for (int turn = 0; turn < count(); ++turn) {
      const int player = (question_ + round_ + turn) % count();
      if (players_[player].marks[question_] != Mark::waiting) continue;
      reader_ = player;
      phase_ = Phase::reading;
      return;
    }
    reader_ = nobody;
    phase_ = Phase::summary;
  }

  // Moves this round's points into each player's total.
  void bank() {
    for (int player = 0; player < count(); ++player) players_[player].banked = points(player);
    marked_ = 0;
  }

  std::vector<Player> players_;
  std::vector<std::pair<int, Mark>> owned_;  // Who has owned up to the reader's answer, and their mark before.
  std::optional<Undo> undo_;
  Phase phase_ = Phase::sides;
  Length length_ = long_game;
  int first_set_;
  int round_ = 0;
  int question_ = 0;
  int marked_ = 0;  // Questions of this round whose marking is finished.
  int reader_ = nobody;
  uint32_t used_ = 0;  // A bit for each of `letters` this game has had.
  char letter_ = 0;
  int64_t go_at_ = 0, ends_at_ = 0;
};

}  // namespace startswith
