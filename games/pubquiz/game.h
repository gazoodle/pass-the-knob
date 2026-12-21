// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Pub Quiz's rules: teams, a phone each, and a quizmaster with the knob.
//
// A team is a seat: one phone, which the team passes among themselves, and the name it joined
// with. A phone that is nobody's team sits out. The knob goes round the teams, and whoever
// has it is quizmaster for a round: they pick its category and ask its questions.
//
// A question is read aloud from the knob, and then every team, the quizmaster's too unless
// there are only two, has a time to settle on an answer and send it. That is their answer unaided. The knob then shows
// the answer to the quizmaster alone, who describes it without saying it, and every team but
// their own may answer again or stick. A right answer unaided is two points, whatever the
// team did next, and a right answer after the clue is one. The quizmaster's team has no
// second answer, because one of them has seen it. Every team is quizmaster as often as every
// other, so that evens out.
//
// An answer that is the right one but for its capitals, accents, punctuation, a leading
// "the" or one slip in its spelling is marked here (same()). Anything else that was written
// is ruled on by the quizmaster, on the knob, before the answer is shown: a worse
// misspelling, or another name for the same thing. The table sees every answer and its mark at the reveal.
//
// The rules know nothing of what the questions are: main.cpp reads them. Nothing here reads a
// clock or rolls a die either, so game_test.cpp can check it.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace pubquiz {

// The numbers to tune.
inline constexpr int64_t huddle_ms = 60000;  // To settle on an answer, unaided.
inline constexpr int64_t clue_ms = 45000;    // To answer again, while the quizmaster gives the clue.
inline constexpr int shared_size = 6;
inline constexpr int round_size = 3;         // Questions a quizmaster asks before the knob goes on.
inline constexpr std::array<int, 3> lengths{1, 2, 3};  // What a game may be: rounds as quizmaster for each team.
inline constexpr int unaided = 2, clued = 1;  // Points for a right answer before the clue, and after it.
inline constexpr int fewest = 2;              // Teams.
inline constexpr size_t longest = 40;         // Characters of an answer.

inline constexpr int nobody = -1;

enum class Phase { lobby, passing, picking, reading, huddle, clue, marking, reveal, finished };
// What became of an answer: none was given, the quizmaster has yet to rule on it, or it was
// right or wrong.
enum class Mark { blank, open, right, wrong };

// An answer as it is compared: its letters and digits alone, in small letters with no
// accents, without a leading "the", "a" or "an" or any "and". So "The Beatles" is "beatles"
// and "Gavin & Stacey" is "gavinstacey", as "gavin and stacey" is. Text is UTF-8. Letters
// beyond Latin-1 are kept as they are.
inline std::string plain(std::string_view words) {
  // Latin-1's accented letters, U+00C0 to U+00FF, as the letters they are accents on.
  static constexpr char folded[] = "aaaaaaaceeeeiiiidnooooo*ouuuuytsaaaaaaaceeeeiiiidnooooo*ouuuuyty";
  std::vector<std::string> found(1);
  for (size_t at = 0; at < words.size(); ++at) {
    const auto byte = static_cast<unsigned char>(words[at]);
    const auto next = static_cast<unsigned char>(at + 1 < words.size() ? words[at + 1] : 0);
    char letter = 0;
    if (byte >= 'A' && byte <= 'Z') letter = static_cast<char>(byte - 'A' + 'a');
    else if ((byte >= 'a' && byte <= 'z') || (byte >= '0' && byte <= '9')) letter = static_cast<char>(byte);
    else if (byte == 0xC3 && next >= 0x80 && next <= 0xBF) letter = folded[next - 0x80], ++at;
    else if (byte == 0xE2 && next == 0x80) at += 2;  // A curly quote or a dash, which a phone types by itself.
    else if (byte >= 0x80) letter = static_cast<char>(byte);

    if (letter && letter != '*') found.back() += letter;
    else if (byte < 0x80 && byte != '\'' && !found.back().empty()) found.emplace_back();
  }
  if (found.back().empty()) found.pop_back();

  std::string all;
  for (size_t word = 0; word < found.size(); ++word) {
    const bool article = word == 0 && found.size() > 1 && (found[0] == "the" || found[0] == "a" || found[0] == "an");
    if (!article && found[word] != "and") all += found[word];
  }
  return all;
}

// One slip of the thumb apart: a letter wrong, missing or extra, or two neighbours swapped,
// which is all that is left between the two once what they begin and end with alike is set
// aside. Not for a short answer or one with a digit in it, where a letter is the difference
// between Iran and Iraq, or 1966 and 1976.
inline bool slip(std::string_view one, std::string_view other) {
  const auto digit = [](char letter) { return letter >= '0' && letter <= '9'; };
  if (one.size() < 5 || other.size() < 5) return false;
  if (std::any_of(one.begin(), one.end(), digit) || std::any_of(other.begin(), other.end(), digit)) return false;

  while (!one.empty() && !other.empty() && one.front() == other.front()) one.remove_prefix(1), other.remove_prefix(1);
  while (!one.empty() && !other.empty() && one.back() == other.back()) one.remove_suffix(1), other.remove_suffix(1);
  if (one.size() + other.size() == 1 || (one.size() == 1 && other.size() == 1)) return true;
  return one.size() == 2 && other.size() == 2 && one[0] == other[1] && one[1] == other[0];
}

// Whether an answer is the right one. A misspelling by one slip is (owner, 2026-12-20, after
// "Micheal Jackson" won nothing in a pub and nobody could put it right).
inline bool same(std::string_view one, std::string_view other) {
  const std::string first = plain(one), second = plain(other);
  return first == second || slip(first, second);
}

// No more of an answer than `longest` characters, cut between two of them.
inline std::string cut(std::string_view words) {
  size_t characters = 0, at = 0;
  for (; at < words.size(); ++at)
    if ((static_cast<unsigned char>(words[at]) & 0xC0) != 0x80 && characters++ == longest) break;
  return std::string(words.substr(0, at));
}

class Game {
 public:
  // An answer the quizmaster is to rule on: whose, and whether it is their second.
  struct Ruling {
    int seat = nobody;
    bool second = false;
  };

  bool shared() const { return total_ >= 0; }
  int total() const { return total_; }
  void spoken_round() {
    total_ = asked_ = number_ = 0;
    phase_ = Phase::picking;
  }
  void reveal() { phase_ = Phase::reveal; }
  void credit(bool right) {
    if (right) ++total_;
    if (asked_ == shared_size) phase_ = Phase::finished;
    else due_ = true;
  }

  Phase phase() const { return phase_; }
  int count() const { return static_cast<int>(seats_.size()); }
  int length() const { return length_; }          // Rounds as quizmaster for each team.
  int rounds() const { return teams() * length_; }
  int round() const { return round_; }            // How many rounds are over.
  int number() const { return number_; }          // Which of its round's questions this is, from 1.
  int asked() const { return asked_; }            // Questions asked in the game, this one included.
  int quizmaster() const { return quizmaster_; }  // The seat whose team has the knob.
  const std::string &right() const { return right_; }
  int64_t ends_at() const { return ends_at_; }    // When the time to answer, or to answer again, ends.
  bool due() const { return due_; }               // Whether a new question may be asked now (ask()).

  bool plays(int seat) const { return seat >= 0 && seat < count() && !seats_[seat].out; }
  int teams() const {
    return static_cast<int>(std::count_if(seats_.begin(), seats_.end(), [](const Team &team) { return !team.out; }));
  }
  int points(int seat) const { return seats_[seat].points; }
  int gained(int seat) const { return seats_[seat].gained; }  // By the question last marked.
  const std::string &first(int seat) const { return seats_[seat].first; }
  const std::string &second(int seat) const { return seats_[seat].second; }
  Mark first_mark(int seat) const { return seats_[seat].first_mark; }
  Mark second_mark(int seat) const { return seats_[seat].second_mark; }
  // Whether a team has answered, or stuck, in the time that is running.
  bool settled(int seat) const { return seats_[seat].settled; }
  // Whether a team answers the question. With two teams the quizmaster's does not, so the
  // two ask each other a round in turn (owner, 2026-12-21). Why: with two people a team is
  // one of them, who could not read a question out from the knob, type an answer on a phone
  // and then give the clue.
  bool answers(int seat) const { return plays(seat) && !(seat == quizmaster_ && teams() == 2); }
  // Whether a team may answer again after the clue: every team but the quizmaster's.
  bool may_again(int seat) const { return plays(seat) && seat != quizmaster_; }
  // Whether the time that is running waits for this team.
  bool awaited(int seat) const {
    return !seats_[seat].settled && (phase_ == Phase::huddle ? answers(seat) : phase_ == Phase::clue && may_again(seat));
  }

  // A phone sits down. One that does so once a game is on is nobody's team until it says so.
  int join() {
    seats_.emplace_back();
    seats_.back().out = phase_ != Phase::lobby;
    return count() - 1;
  }

  // A phone that is nobody's team sits out, or comes back in, between games.
  bool sit(int seat, bool out) {
    if ((phase_ != Phase::lobby && phase_ != Phase::finished) || seat < 0 || seat >= count()) return false;
    seats_[seat].out = out;
    return true;
  }

  bool choose(int length) {
    if (phase_ != Phase::lobby || std::find(lengths.begin(), lengths.end(), length) == lengths.end()) return false;
    length_ = length;
    return true;
  }

  // The game begins: the knob goes to the first team.
  bool start() {
    if (phase_ != Phase::lobby || teams() < fewest) return false;
    begin(after(nobody));
    return true;
  }

  // The quizmaster has the knob, and picks the round's category.
  bool taken() {
    if (phase_ != Phase::passing) return false;
    phase_ = Phase::picking;
    return true;
  }

  // The round's category is picked, and its first question is due.
  bool pick() {
    if (phase_ != Phase::picking) return false;
    due_ = true;
    return true;
  }

  // The next question, whose answer is this. The quizmaster reads it out.
  bool ask(std::string_view right) {
    if (!due_ || plain(right).empty()) return false;
    for (Team &team : seats_) team.first.clear(), team.second.clear(), team.first_mark = team.second_mark = Mark::blank, team.gained = 0, team.settled = false;
    right_ = right;
    ++asked_, ++number_;
    due_ = false;
    phase_ = Phase::reading;
    return true;
  }

  // The question has been read out, and the teams have their time to settle on an answer.
  bool read(int64_t now) {
    if (phase_ != Phase::reading) return false;
    ends_at_ = now + huddle_ms;
    phase_ = Phase::huddle;
    return true;
  }

  // A team's answer, once: unaided, or after the clue. Nothing written is no answer.
  bool answer(int seat, std::string_view words) {
    if (seat < 0 || seat >= count() || !awaited(seat) || plain(words).empty()) return false;
    (phase_ == Phase::huddle ? seats_[seat].first : seats_[seat].second) = cut(words);
    seats_[seat].settled = true;
    return true;
  }

  // After the clue, a team keeps the answer it gave.
  bool stick(int seat) {
    if (phase_ != Phase::clue || seat < 0 || seat >= count() || !awaited(seat)) return false;
    seats_[seat].settled = true;
    return true;
  }

  // Whether nobody is waited for any longer, so the time may end early.
  bool all_settled() const {
    for (int seat = 0; seat < count(); ++seat)
      if (awaited(seat)) return false;
    return phase_ == Phase::huddle || phase_ == Phase::clue;
  }

  // The time is over, by the clock or because every team has answered. After the time to
  // answer unaided comes the clue, unless every team that could answer again was right
  // already. After the clue the answers are marked.
  bool close(int64_t now) {
    if (phase_ == Phase::huddle) {
      bool wanted = false;
      for (int seat = 0; seat < count(); ++seat) {
        Team &team = seats_[seat];
        team.first_mark = marked(team.first);
        team.settled = false;
        wanted = wanted || (may_again(seat) && team.first_mark != Mark::right);
      }
      if (!wanted) return judge(), true;
      ends_at_ = now + clue_ms;
      phase_ = Phase::clue;
      return true;
    }
    if (phase_ != Phase::clue) return false;
    // The first answer given again is no second answer.
    for (Team &team : seats_) team.second_mark = same(team.second, team.first) ? Mark::blank : marked(team.second);
    judge();
    return true;
  }

  // The clock. True if anything changed.
  bool tick(int64_t now) { return (phase_ == Phase::huddle || phase_ == Phase::clue) && now >= ends_at_ && close(now); }

  // The answer the quizmaster is to rule on next, in seat order: a team's first, and its
  // second only if the first was not right.
  Ruling pending() const {
    if (phase_ != Phase::marking) return {};
    for (int seat = 0; seat < count(); ++seat) {
      if (seats_[seat].first_mark == Mark::open) return {seat, false};
      if (seats_[seat].first_mark != Mark::right && seats_[seat].second_mark == Mark::open) return {seat, true};
    }
    return {};
  }

  // The quizmaster's ruling on it. After the last, the points are given.
  bool mark(bool right) {
    const Ruling ruling = pending();
    if (ruling.seat == nobody) return false;
    (ruling.second ? seats_[ruling.seat].second_mark : seats_[ruling.seat].first_mark) = right ? Mark::right : Mark::wrong;
    judge();
    return true;
  }

  // The marshal overrules what a team won by the question whose answer is showing: nothing,
  // the point for after the clue, or the two for unaided (owner, 2026-12-20). Why: the
  // quizmaster rules alone and on the knob, and in a pub a team marked wrong had nobody to
  // turn to. The marshal keeps the session in order, so it is theirs.
  bool overrule(int seat, int gain) {
    if (phase_ != Phase::reveal || due_ || !plays(seat) || (gain != 0 && gain != clued && gain != unaided)) return false;
    Team &team = seats_[seat];
    team.points += gain - team.gained;
    team.gained = gain;
    return true;
  }

  // On from the answer: the round's next question is due, or the knob goes to the next team,
  // or every team has been quizmaster as often as the game is long and it is over.
  bool next() {
    if (phase_ != Phase::reveal || due_) return false;
    if (number_ < round_size) {
      due_ = true;
    } else if (++round_ >= rounds()) {
      phase_ = Phase::finished;
    } else {
      quizmaster_ = after(quizmaster_);
      number_ = 0;
      phase_ = Phase::passing;
    }
    return true;
  }

  // The game ends here, between two questions, with the scores as they stand: for when the
  // food arrives.
  bool end() {
    if ((phase_ != Phase::passing && phase_ != Phase::picking && phase_ != Phase::reveal) || due_ || asked_ == 0) return false;
    phase_ = Phase::finished;
    return true;
  }

  // A rematch: the same teams, with no points, and the knob goes to the next of them.
  bool again() {
    if (phase_ != Phase::finished || teams() < fewest) return false;
    begin(after(quizmaster_));
    return true;
  }

 private:
  int total_ = -1;  // A spoken round has a single score instead of teams.
  struct Team {
    bool out = false;           // Sitting out: a phone that is nobody's team.
    int points = 0, gained = 0;
    std::string first, second;  // Its answers to the question: unaided, and after the clue.
    Mark first_mark = Mark::blank, second_mark = Mark::blank;
    bool settled = false;
  };

  Mark marked(const std::string &answer) const { return answer.empty() ? Mark::blank : same(answer, right_) ? Mark::right : Mark::open; }

  // The next team after a seat, round the table.
  int after(int seat) const {
    for (int step = 1; step <= count(); ++step)
      if (plays((seat + step) % count())) return (seat + step) % count();
    return nobody;
  }

  void begin(int quizmaster) {
    for (Team &team : seats_) team.points = team.gained = 0;
    round_ = number_ = asked_ = 0;
    quizmaster_ = quizmaster;
    due_ = false;
    phase_ = Phase::passing;
  }

  // While an answer waits for the quizmaster it is marked. Once none does, the points are
  // given and the answer is shown.
  void judge() {
    phase_ = Phase::marking;
    if (pending().seat != nobody) return;
    for (int seat = 0; seat < count(); ++seat) {
      Team &team = seats_[seat];
      team.gained = !plays(seat) ? 0 : team.first_mark == Mark::right ? unaided : team.second_mark == Mark::right ? clued : 0;
      team.points += team.gained;
    }
    phase_ = Phase::reveal;
  }

  Phase phase_ = Phase::lobby;
  std::vector<Team> seats_;
  int length_ = lengths[0];
  int round_ = 0, number_ = 0, asked_ = 0;
  int quizmaster_ = nobody;
  std::string right_;
  int64_t ends_at_ = 0;
  bool due_ = false;
};

}  // namespace pubquiz
