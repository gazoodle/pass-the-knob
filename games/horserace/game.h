// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The rules of the horse race. Everyone at the table has a horse, and so has whoever holds the
// knob, who needs no phone. A horse moves a stride at a time, and a stride counts only if it is
// on the other side from the one before: a phone has a left and a right button, and the knob
// is rocked one way and then the other. A cup is a few short races, with points for places.
// From the second race there are hurdles, and a horse that reaches one stops there until its
// rider jumps: both buttons together on a phone, both triggers on a controller, or a tap on
// the knob.
// Portable C++ with nothing of the knob in it, so game_test.cpp tests it on a computer.
// main.cpp is the module that puts it on the dial and tells the phones.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace horserace {

enum class Phase : uint8_t { lineup, countdown, racing, result, finished };
enum class Side : uint8_t { none, left, right };

// The numbers to tune on the real knob with the real riders. A race should last 20 to 30
// seconds, and a child rocking the knob should have a slightly better than even chance against
// an adult tapping. An adult manages about 7 strides a second and a child about 4 swings.
inline constexpr int track = 100000;       // The length of a race.
inline constexpr int phone_stride = 600;   // How far a phone's stride carries.
inline constexpr int knob_stride = 1200;   // How far the knob's does: the handicap.
// How many clicks one way make a swing. With one, a tremble of the dial is the fastest way to
// ride, and a click of jitter as the hand turns round would count.
inline constexpr int swing_clicks = 2;
// A horse behind the leader strides further, by the gap over this many tracks: with 2, a horse
// a fifth of the track behind strides a tenth further. A bigger number is less help.
inline constexpr int catch_up = 2;

// A race has at least this many horses. The knob makes up the number with horses of its own,
// so one person can play alone. Each of those runs a race in a time picked between these two.
inline constexpr int smallest_field = 3;
inline constexpr int64_t spare_fastest_ms = 20000, spare_slowest_ms = 30000;
inline constexpr const char *spare_names[] = {"Dobbin", "Biscuit"};

// Hurdles in each race but the first, evenly along the track. The knob's spare horses jump
// this long after reaching one.
inline constexpr int hurdles = 3;
inline constexpr int64_t spare_jump_ms = 1500;
constexpr int hurdle(int n) { return track * (n + 1) / (hurdles + 1); }  // Where the nth is.

inline constexpr int races = 3;
inline constexpr int64_t countdown_ms = 5000;
// No finger is faster than a stride every 70 ms. Phones send their strides a few at a time, so
// up to 400 ms' worth may arrive together.
inline constexpr int64_t stride_ms = 70, burst_ms = 400;
// A race ends this long after its winner, with the rest placed where they stand, so a phone
// that has gone away keeps nobody waiting. No race lasts longer than the second.
inline constexpr int64_t stragglers_ms = 8000, longest_ms = 90000;
// Points for the first five places. Every other horse that left the start gets one.
inline constexpr int points_for[] = {10, 6, 4, 3, 2};

// The knob's horse. The horse of seat n is rider n + 1, and the knob's spare horses come last.
inline constexpr int knob_rider = 0;
inline constexpr const char *knob_name = "The Knob";
inline constexpr size_t longest_name = 16;  // Bytes of a name given to the knob's rider.

struct Rider {
  std::string name;
  int distance = 0;  // Along the track in this race.
  int place = 0;     // In this race, once the horse has finished or the race is over.
  int points = 0;    // In this cup.
  Side last = Side::none;
  int64_t due = 0;   // When its next stride may count.
  int64_t pace = 0;  // For one of the knob's spare horses: how long it takes over this race.
  int cleared = 0;   // Hurdles jumped in this race.
  int64_t stopped = 0;  // When it reached the hurdle it waits at.
};

class Game {
 public:
  Game() {
    riders_.push_back({knob_name});
    fill();
  }

  Phase phase() const { return phase_; }
  int race() const { return race_; }  // 1 for the first. 0 before it.
  int64_t go_at() const { return go_at_; }
  const std::vector<Rider> &riders() const { return riders_; }
  // How many hurdles this race has.
  int hurdles_now() const { return race_ > 1 ? hurdles : 0; }
  // Whether a horse is stopped at a hurdle, for its rider to jump.
  bool waiting(int rider) const {
    const Rider &horse = riders_[rider];
    return phase_ == Phase::racing && horse.place == 0 && horse.cleared < hurdles_now() && horse.distance == hurdle(horse.cleared);
  }
  int count() const { return static_cast<int>(riders_.size()); }

  // A new seat's horse. It may arrive in the middle of a race, and runs from the start. It
  // goes in before the knob's spare horses, one of which it replaces when no race is on.
  int join(std::string name) {
    riders_.insert(riders_.begin() + 1 + seats_, Rider{std::move(name)});
    ++seats_;
    fill();
    return seats_;
  }

  // Names the knob's rider, at the line-up only. False if it isn't the line-up.
  bool name_knob(std::string_view name) {
    if (phase_ != Phase::lineup) return false;

    const size_t first = name.find_first_not_of(' ');
    name = first == std::string_view::npos ? std::string_view() : name.substr(first, name.find_last_not_of(' ') - first + 1);
    // Cut at the start of a character, not in the middle of one.
    size_t size = std::min(name.size(), longest_name);
    while (size < name.size() && size > 0 && (static_cast<unsigned char>(name[size]) & 0xC0) == 0x80) --size;

    riders_[knob_rider].name = size == 0 ? std::string(knob_name) : std::string(name.substr(0, size));
    return true;
  }

  // The tap of whoever holds the knob: starts the countdown to the first race or the next, or
  // after the last race a new cup's line-up. False during a countdown or a race. `chance` is a
  // number nobody could guess, which sets how fast the knob's spare horses will be.
  bool next(int64_t now, uint32_t chance) {
    if (phase_ == Phase::countdown || phase_ == Phase::racing) return false;
    fill();

    // Every horse goes back to the start.
    for (Rider &rider : riders_) rider.distance = rider.place = rider.cleared = 0, rider.last = Side::none, rider.due = 0;
    placed_ = swing_ = 0;

    if (phase_ == Phase::finished) {
      for (Rider &rider : riders_) rider.points = 0;
      race_ = 0;
      phase_ = Phase::lineup;
      return true;
    }

    for (int spare = 1 + seats_; spare < count(); ++spare, chance /= 1000)
      riders_[spare].pace = spare_fastest_ms + chance % 1000 * (spare_slowest_ms - spare_fastest_ms) / 1000;
    ++race_;
    go_at_ = now + countdown_ms;
    deadline_ = go_at_ + longest_ms;
    phase_ = Phase::countdown;
    return true;
  }

  // What time alone changes: the start of a race, how far the knob's spare horses have got,
  // their jumps, and the race's end for the stragglers. `chance` makes the spare horses surge and flag:
  // each covers between half and one and a half times its even pace since the last tick.
  void tick(int64_t now, uint32_t chance) {
    if (phase_ == Phase::countdown && now >= go_at_) phase_ = Phase::racing, ticked_ = go_at_;

    for (int spare = 1 + seats_; spare < count() && phase_ == Phase::racing; ++spare, chance /= 101) {
      if (!waiting(spare)) advance(riders_[spare], static_cast<int>((now - ticked_) * track / riders_[spare].pace * (50 + chance % 101) / 100), now);
      else if (now - riders_[spare].stopped >= spare_jump_ms) jump(spare);
    }
    ticked_ = now;

    if (phase_ == Phase::racing && now >= deadline_) finish();
  }

  // One stride by a horse. False, with nothing changed, unless a race is on, the stride is on
  // the other side from the horse's last, and it is no sooner than a finger could make it.
  // A horse at a hurdle takes the stride where it stands, and the answer is false.
  bool stride(int rider, Side side, int64_t now) {
    if (phase_ != Phase::racing || rider < 0 || rider >= count() || side == Side::none) return false;
    Rider &horse = riders_[rider];
    if (horse.place != 0 || side == horse.last || horse.due > now) return false;

    horse.last = side;
    horse.due = std::max(horse.due, now - burst_ms) + stride_ms;
    if (waiting(rider)) return false;

    int lead = 0;
    for (const Rider &other : riders_) lead = std::max(lead, other.distance);
    const int length = rider == knob_rider ? knob_stride : phone_stride;
    advance(horse, length + length * (lead - horse.distance) / (track * catch_up), now);
    return true;
  }

  // The knob moved this many clicks, clockwise positive. A swing of swing_clicks one way is a
  // stride on that side, so spinning it one way is one stride and then nothing. Whether a
  // stride was counted.
  bool twist(int detents, int64_t now) {
    if (detents == 0) return false;
    if ((detents > 0) != (swing_ > 0)) swing_ = 0;
    swing_ = std::clamp(swing_ + detents, -swing_clicks, swing_clicks);
    if (std::abs(swing_) < swing_clicks) return false;
    return stride(knob_rider, swing_ > 0 ? Side::right : Side::left, now);
  }

  // The rider jumps the hurdle their horse waits at. False if it isn't waiting at one, which a
  // rider pressing both buttons as they ride often isn't.
  bool jump(int rider) {
    if (rider < 0 || rider >= count() || !waiting(rider)) return false;
    ++riders_[rider].cleared;
    return true;
  }

  // Where a horse is in the race as it stands: 1 for the leader.
  int position(int rider) const {
    const Rider &horse = riders_[rider];
    if (horse.place != 0) return horse.place;
    int ahead = placed_;
    for (const Rider &other : riders_) ahead += other.place == 0 && other.distance > horse.distance;
    return ahead + 1;
  }

  // Where a rider is in the cup: 1 for the most points, and the same for riders who are level.
  int standing(int rider) const {
    int ahead = 0;
    for (const Rider &other : riders_) ahead += other.points > riders_[rider].points;
    return ahead + 1;
  }
  // The rider with the most points, and of those level the one who sat down first.
  int leader() const {
    int best = 0;
    for (int rider = 1; rider < count(); ++rider)
      if (riders_[rider].points > riders_[best].points) best = rider;
    return best;
  }
  // Who won the race just run.
  int winner() const {
    for (int rider = 0; rider < count(); ++rider)
      if (riders_[rider].place == 1) return rider;
    return 0;
  }

 private:
  // Moves a horse on, and places it if that takes it home.
  void advance(Rider &horse, int length, int64_t now) {
    if (horse.place != 0) return;
    horse.distance += length;
    if (horse.cleared < hurdles_now() && horse.distance >= hurdle(horse.cleared)) {
      horse.distance = hurdle(horse.cleared);
      horse.stopped = now;
      return;
    }
    if (horse.distance < track) return;

    horse.distance = track;
    horse.place = ++placed_;
    if (placed_ == 1) deadline_ = std::min(deadline_, now + stragglers_ms);
    if (placed_ == count()) finish();
  }

  // Keeps the field at smallest_field with the knob's spare horses: more if people are few,
  // and fewer as people sit down. Never during a race, when no horse may come or go.
  void fill() {
    if (phase_ == Phase::countdown || phase_ == Phase::racing) return;
    while (count() > 1 + seats_ && count() > smallest_field) riders_.pop_back();
    while (count() < smallest_field) riders_.push_back({spare_names[count() - 1 - seats_]});
  }

  // Ends the race: the horses still running are placed where they stand, and all are paid.
  void finish() {
    std::vector<int> running;
    for (int rider = 0; rider < count(); ++rider)
      if (riders_[rider].place == 0) running.push_back(rider);
    std::stable_sort(running.begin(), running.end(), [&](int one, int other) { return riders_[one].distance > riders_[other].distance; });
    for (const int rider : running) riders_[rider].place = ++placed_;

    constexpr int paid = sizeof points_for / sizeof *points_for;
    for (Rider &rider : riders_)
      if (rider.distance > 0) rider.points += rider.place <= paid ? points_for[rider.place - 1] : 1;

    phase_ = race_ == races ? Phase::finished : Phase::result;
  }

  std::vector<Rider> riders_;
  Phase phase_ = Phase::lineup;
  int race_ = 0;
  int seats_ = 0;   // Horses that are a seat's, which follow the knob's in riders_.
  int placed_ = 0;  // Horses with a place in this race.
  int swing_ = 0;   // Clicks the knob has gone the way it is going, up to a swing's worth.
  int64_t go_at_ = 0, deadline_ = 0, ticked_ = 0;
};

}  // namespace horserace
