// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Ravenous Raptors. Up to six raptors sit round a pen, one for whoever holds the
// knob and one for each of the first five seats. Food goes round the middle. A raptor turns its
// head left, ahead or right and munches what is in front of it into its stash. A step further
// left or right leans it over its neighbour's fence for a moment, and a munch then breaks the
// fence, which spills some of the neighbour's stash back into the middle. The round ends when
// the middle is empty or the clock runs out, and the biggest stash wins.
// Portable C++ with nothing of the knob in it, so game_test.cpp tests it on a computer.
// main.cpp is the module that puts it on the dial and tells the phones.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace raptors {

enum class Phase : uint8_t { lineup, countdown, playing, result };

// The numbers to tune on the real knob with the real players. A round should last about a
// minute. Angles are tenths of a degree round the pen, clockwise from the top.
inline constexpr int circle = 3600;
inline constexpr int most = 6;              // Raptors in a pen.
inline constexpr int fewest = 3;            // The knob makes up the number with raptors of its own.
inline constexpr int food_each = 10;        // Pieces in the middle at the start, for each raptor.
inline constexpr int slowest = 250, fastest = 600;  // How fast food goes round, in angle a second.
inline constexpr int widest_step = 360;     // The most a head turns for one step.
inline constexpr int spill = 2;             // The most pieces one broken fence loses.
inline constexpr int64_t countdown_ms = 5000, round_ms = 60000;
inline constexpr int64_t munch_ms = 350;    // Between one raptor's munches, so mashing the button is no way to play.
inline constexpr int64_t lean_ms = 1500;    // How long a lean lasts before the head goes back.
inline constexpr int64_t broken_ms = 2000;  // How long a fence is shown broken.
inline constexpr int64_t mended_ms = 5000;  // How long after a break before the fence can break again.
inline constexpr const char *knob_name = "The Knob";
inline constexpr const char *spare_names[] = {"Rex", "Nibbles"};

struct Raptor {
  std::string name;
  int stash = 0;
  int aim = 0;              // -2 leaning left, -1 left, 0 ahead, 1 right, 2 leaning right, as the raptor sees it.
  int64_t lean_until = 0;   // When a lean ends.
  int64_t munch_at = 0;     // When it may munch again.
  int64_t broken_until = 0, safe_until = 0;  // Its fence.
  int munches = 0;          // Counts every munch, so a page can show the bite.
};

struct Food {
  int id;
  int angle;  // As it was at the last tick.
  int speed;  // Angle a second, clockwise positive.
};

class Game {
 public:
  Game() { seat(); }

  Phase phase() const { return phase_; }
  int64_t go_at() const { return go_at_; }
  int64_t ends_at() const { return ends_at_; }
  const std::vector<Raptor> &raptors() const { return raptors_; }
  const std::vector<Food> &food() const { return food_; }
  int count() const { return static_cast<int>(raptors_.size()); }
  int players() const { return 1 + std::min(static_cast<int>(names_.size()), most - 1); }

  // Where a raptor sits, and how far its head turns for one step.
  int home(int raptor) const { return raptor * circle / count(); }
  int step() const { return std::min(circle / count() / 3, widest_step); }

  // Who holds the knob, whose raptor is the first. Said before anyone is seated.
  void name_knob(std::string name) {
    knob_ = std::move(name);
    if (!timed()) seat();
  }

  // A new seat. Its raptor is raptor seat + 1, and comes into the pen when no round is on.
  void join(std::string name) {
    names_.push_back(std::move(name));
    if (!timed()) seat();
  }

  // The tap of whoever holds the knob between rounds: starts the countdown. `chance` is a
  // number nobody could guess, which sets where the food starts and how fast it goes.
  bool next(int64_t now, uint32_t chance) {
    if (timed()) return false;
    seat();

    food_.clear();
    seed_ = chance | 1;
    for (int piece = 0; piece < food_each * count(); ++piece) drop(static_cast<int>(random() % circle));
    go_at_ = now + countdown_ms;
    ends_at_ = go_at_ + round_ms;
    ticked_ = go_at_;
    phase_ = Phase::countdown;
    return true;
  }

  // What time alone changes: the start, the food going round, leans ending, the knob's own
  // raptors, and the end.
  void tick(int64_t now) {
    if (phase_ == Phase::countdown && now >= go_at_) phase_ = Phase::playing;
    if (phase_ != Phase::playing) return;

    for (Food &piece : food_) piece.angle = wrap(piece.angle + static_cast<int>(piece.speed * (now - ticked_) / 1000));
    ticked_ = now;

    for (Raptor &raptor : raptors_)
      if (std::abs(raptor.aim) == 2 && now >= raptor.lean_until) raptor.aim /= 2;

    // The knob's own raptors look about, and now and then munch what is in front of them.
    for (int spare = players(); spare < count(); ++spare) {
      const uint32_t chance = random();
      if (chance % 8 == 0) raptors_[spare].aim = static_cast<int>(chance / 8 % 3) - 1;
      if (chance % 12 == 0 && within(spare) >= 0) munch(spare, now);
    }

    if (food_.empty() || now >= ends_at_) phase_ = Phase::result;
  }

  // One step of a raptor's head, left (-1) or right (1). A step past left or right is a lean.
  // False with nothing changed if there is no round on or the head is as far as it goes.
  bool turn(int raptor, int way, int64_t now) {
    if (phase_ != Phase::playing || raptor < 0 || raptor >= count() || way == 0) return false;
    Raptor &mine = raptors_[raptor];
    const int aim = std::clamp(mine.aim + (way > 0 ? 1 : -1), -2, 2);
    if (aim == mine.aim) return false;

    mine.aim = aim;
    if (std::abs(aim) == 2) mine.lean_until = now + lean_ms;
    return true;
  }

  // A munch. 1 if it ate a piece, 2 if it broke a neighbour's fence, and 0 for a miss.
  int munch(int raptor, int64_t now) {
    if (phase_ != Phase::playing || raptor < 0 || raptor >= count()) return 0;
    Raptor &mine = raptors_[raptor];
    if (now < mine.munch_at) return 0;
    tick(now);
    if (phase_ != Phase::playing) return 0;
    mine.munch_at = now + munch_ms;
    ++mine.munches;

    if (std::abs(mine.aim) == 2) {
      // A raptor's right, looking into the pen, is anticlockwise.
      const int next_door = (raptor + (mine.aim > 0 ? count() - 1 : 1)) % count();
      Raptor &theirs = raptors_[next_door];
      mine.aim /= 2;
      if (now < theirs.safe_until || theirs.stash == 0) return 0;

      // What falls out lands in front of its owner, and goes off round the pen.
      for (int piece = std::min(spill, theirs.stash); piece > 0; --piece, --theirs.stash) drop(home(next_door));
      theirs.broken_until = now + broken_ms;
      theirs.safe_until = now + mended_ms;
      return 2;
    }

    const int piece = within(raptor);
    if (piece < 0) return 0;
    food_.erase(food_.begin() + piece);
    ++mine.stash;
    if (food_.empty()) phase_ = Phase::result;
    return 1;
  }

  // The dial highlights the same piece munch() will take.
  int target() const { return std::abs(raptors_[0].aim) == 2 ? -1 : within(0); }

  // The biggest stash. Every raptor with it has won.
  int best() const {
    int best = 0;
    for (const Raptor &raptor : raptors_) best = std::max(best, raptor.stash);
    return best;
  }

 private:
  bool timed() const { return phase_ == Phase::countdown || phase_ == Phase::playing; }
  static int wrap(int angle) { return (angle % circle + circle) % circle; }
  // ponytail: a small generator of the game's own, seeded once a round, so the rules need no
  // number from the knob at every tick. Good enough for food and the knob's own raptors.
  uint32_t random() { return (seed_ = seed_ * 1664525u + 1013904223u) >> 8; }

  // Puts the raptors in the pen: the knob's, one for each seat up to the most, and the knob's
  // own to make up the number. Stashes start again.
  void seat() {
    raptors_.clear();
    raptors_.push_back({knob_});
    for (int seat = 0; seat < players() - 1; ++seat) raptors_.push_back({names_[seat]});
    for (int spare = 0; count() < fewest; ++spare) raptors_.push_back({spare_names[spare]});
  }

  void drop(int angle) {
    const int speed = slowest + static_cast<int>(random() % (fastest - slowest));
    // Most of the food goes one way round, so it looks like a swirl, and some comes back.
    food_.push_back({next_id_++, wrap(angle), random() % 4 == 0 ? -speed : speed});
  }

  // The piece of food in front of a raptor's head, or -1.
  int within(int raptor) const {
    const int head = home(raptor) - raptors_[raptor].aim * step();
    for (int piece = 0; piece < static_cast<int>(food_.size()); ++piece) {
      const int away = wrap(food_[piece].angle - head + circle / 2) - circle / 2;
      if (std::abs(away) * 2 <= step()) return piece;
    }
    return -1;
  }

  std::string knob_ = knob_name;    // Whoever holds the knob.
  std::vector<std::string> names_;  // The seats, in order.
  std::vector<Raptor> raptors_;
  std::vector<Food> food_;
  Phase phase_ = Phase::lineup;
  uint32_t seed_ = 1;
  int next_id_ = 0;
  int64_t go_at_ = 0, ends_at_ = 0, ticked_ = 0;
};

}  // namespace raptors
