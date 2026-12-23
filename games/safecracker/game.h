// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Safecracker, with no knob in them, so that they can be tested on this computer
// (game_test.cpp). DECISIONS.md says who decided what.
//
// The knob is a safe's dial, and it goes round the table. A safe has three wheels: twist right
// to the first number, left to the second and right to the third, and then try the handle.
// Turning back sets a wheel where the dial stands, so a number overshot can't be put right.
// The numbers are found by feel. A noisy safe clicks at every number but the wheel's own, and
// a quiet one clicks only there, and nobody is told which they have. Once a wheel is set
// wrong, the wheels after it give nothing away.
//
// A turn is too short to find all three, so each person says what they found as they pass the
// knob on, and need not tell the truth. Whoever opens the safe chooses, where only they can
// see, to share the loot or to pocket it. Pocketed, the safe is shut again and the game goes
// on. When someone next opens it, or the alarm goes, the table names one person: a thief who
// is named loses the lot to the others, and one who isn't keeps it all.
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

namespace safecracker {

// The numbers to tune on the knob.
inline constexpr int numbers = 30;           // On the dial. 40 was thought too many (owner, 2026-12-22).
inline constexpr int wheels = 3;
inline constexpr int64_t turn_ms = 25000;    // How long each person has the safe for.
inline constexpr int rounds = 3;             // Times round the table before the alarm goes,
inline constexpr int fewest_turns = 6;       // though never fewer turns than this.
inline constexpr int levels = 3;             // The clicks grow stronger this many times before the alarm.
inline constexpr int safes = 3;              // In a game.
inline constexpr int share = 10;             // What each person gets from a safe that is shared. Whoever opened it gets twice.

using Dice = uint32_t (*)();

enum class Phase {
  ready,     // Someone has the knob, and their time starts when they tap.
  cracking,  // They are at the dial.
  choosing,  // They have opened it, and are choosing to share or to pocket.
  passing,   // The knob is on its way to the next person.
  opened,    // The safe was opened and shared.
  alarm,     // The alarm went with the loot still inside. Nobody gets anything.
  accusing,  // The loot has gone, and the table is naming who took it.
  verdict,   // Whether they were right.
  over,      // Every safe has been played.
};

// What trying the handle did.
enum class Handle { locked, loot, shared, empty };

// The dial and its wheels, as one person works them.
struct Dial {
  int position = 0;      // The number at the top.
  int wheel = 0;         // The wheel being turned.
  bool moved = false;    // Whether that wheel has been turned its own way yet.
  int set[wheels] = {};  // Where each wheel before it was left.

  static int way(int which) { return which == 1 ? -1 : 1; }  // Right, left, right.
  // The wheels fall back, as when a handle is tried or the knob changes hands.
  void spin_off() { wheel = 0, moved = false; }
};

struct Game {
  int players = 0;
  int safe = 0;            // Which safe this is, from 0.
  bool quiet = false;      // The safe's kind: it clicks only at a wheel's number.
  int combination[wheels] = {};
  Dial dial;
  Phase phase = Phase::over;
  int holder = 0;          // Who has the knob, or is about to.
  int turn = 0;            // Turns finished on this safe.
  int planned = 0;         // The turns before the alarm, as the table is told.
  int limit = 0;           // The alarm goes when this many are: sooner than planned once the loot has gone.
  int thief = -1;          // Who pocketed the loot, if anyone has.
  int opener = -1;         // Who opened a safe that was shared.
  int accused = -1;        // Who the table named.
  bool found_empty = false;  // The loot was missed by someone opening the safe, and not by the alarm.
  int64_t ends = 0;        // When the turn at the dial is over.
  std::vector<int> points;

  bool solo() const { return players == 1; }
  bool caught() const { return accused >= 0 && accused == thief; }
  // How strong the clicks are, from 0: stronger as the alarm nears, so that the last turns
  // are the ones where someone gets in and nobody gives up (owner, 2026-12-22). By the turns
  // planned, so that the alarm coming forward can't be felt.
  int level() const { return std::min(turn * levels / std::max(planned, 1), levels - 1); }

  // A game begins with the knob in this seat's hands.
  void begin(int at_table, int first, Dice dice) {
    players = std::max(at_table, 1);
    points.assign(players, 0);
    safe = 0;
    lock(first, dice);
    phase = Phase::ready;
  }

  // Their time starts.
  void start(int64_t now) {
    if (phase != Phase::ready) return;
    dial.spin_off();
    ends = now + turn_ms;
    phase = Phase::cracking;
  }

  // The dial is turned. True if the hand is to feel a click.
  bool turned(int detents) {
    if (phase != Phase::cracking) return false;
    const int direction = detents < 0 ? -1 : 1;
    bool on_it = false, off_it = false;

    for (int step = 0; step < detents * direction; ++step) {
      // Turning back sets this wheel where it stands, and on the last wheel lets them all fall.
      if (direction != Dial::way(dial.wheel) && dial.moved) {
        dial.set[dial.wheel] = dial.position;
        if (dial.wheel + 1 < wheels) ++dial.wheel; else dial.spin_off();
      }
      if (direction == Dial::way(dial.wheel)) dial.moved = true;

      dial.position = ((dial.position + direction) % numbers + numbers) % numbers;
      on_it = dial.moved && true_so_far() && dial.position == combination[dial.wheel];
      if (!on_it) off_it = true;
    }
    // A quick twist across the number feels as any other does: only a step onto it differs.
    return quiet ? on_it : off_it;
  }

  // The handle is tried. The wheels fall back whatever comes of it.
  Handle handle() {
    if (phase != Phase::cracking) return Handle::locked;
    const bool opens = dial.wheel == wheels - 1 && true_so_far() && dial.position == combination[dial.wheel];
    dial.spin_off();
    if (!opens) return Handle::locked;

    if (thief >= 0) {
      found_empty = true, phase = Phase::accusing;
      return Handle::empty;
    }
    // One person alone has nobody to share with or to steal from.
    if (solo()) return choose(false), Handle::shared;
    phase = Phase::choosing;
    return Handle::loot;
  }

  // Whoever opened it shares the loot or pockets it.
  void choose(bool pocket) {
    if (phase != Phase::choosing && !(solo() && phase == Phase::cracking)) return;
    if (!pocket) {
      for (int &has : points) has += share;
      points[holder] += share;
      opener = holder, phase = Phase::opened;
      return;
    }
    // The safe is shut again and their turn goes on, so that nothing shows. With the loot
    // gone the alarm comes forward to once more round the table, to keep the rest short.
    thief = holder;
    limit = std::min(limit, turn + 1 + players);
    phase = Phase::cracking;
  }

  // Time passes. True if the turn ended, or the choice was made for someone who took too long.
  bool tick(int64_t now) {
    if ((phase != Phase::cracking && phase != Phase::choosing) || now < ends) return false;
    // Sharing is what happens to someone who can't decide: a thief has to mean it.
    if (phase == Phase::choosing) return choose(false), true;

    ++turn;
    dial.spin_off();
    if (turn >= limit) {
      phase = thief >= 0 ? Phase::accusing : Phase::alarm;
    } else {
      holder = (holder + 1) % players;
      phase = solo() ? Phase::ready : Phase::passing;
    }
    return true;
  }

  // The knob has reached whoever it was passed to.
  void taken() {
    if (phase == Phase::passing) phase = Phase::ready;
  }

  // The table names someone.
  void accuse(int seat) {
    if (phase != Phase::accusing || seat < 0 || seat >= players) return;
    accused = seat;
    if (caught()) {
      for (int who = 0; who < players; ++who)
        if (who != thief) points[who] += share;
    } else {
      points[thief] += share * (players + 1);
    }
    phase = Phase::verdict;
  }

  // On from a safe that is done with: the next safe, with the knob going to the next person, or the end.
  void next(Dice dice) {
    if (phase != Phase::opened && phase != Phase::alarm && phase != Phase::verdict) return;
    if (++safe >= safes) {
      phase = Phase::over;
      return;
    }
    lock((holder + 1) % players, dice);
    phase = solo() ? Phase::ready : Phase::passing;
  }

 private:
  // Whether the wheel being turned has its number at all: every wheel before it was set right.
  bool true_so_far() const {
    for (int before = 0; before < dial.wheel; ++before)
      if (dial.set[before] != combination[before]) return false;
    return true;
  }

  // A new safe, with the knob to start in this seat.
  void lock(int first, Dice dice) {
    quiet = dice() % 2;
    for (int which = 0; which < wheels; ++which) {
      // Never the number the wheel before stops on, or there would be nothing to turn to.
      do combination[which] = static_cast<int>(dice() % numbers);
      while (combination[which] == (which ? combination[which - 1] : 0));
    }
    dial = {};
    holder = first, turn = 0, thief = opener = accused = -1, found_empty = false;
    limit = planned = std::max(rounds * players, fewest_turns);
  }
};

}  // namespace safecracker
