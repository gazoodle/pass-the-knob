// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Hot Potato, with nothing of the knob in them, so they are tested on this
// computer (game_test.cpp). main.cpp is the game as the knob runs it.
//
// Whoever holds the knob lights a fuse, whose length nobody is told. The knob sets them a
// small task, and when it is done counts the knob across to the next person round the table,
// who is set another. The fuse burns only while a task is up, and ticks faster as it goes.
// Whoever has a task in front of them when it goes off loses a life, and lights the next.
// The game is over when someone has no lives left, and the others are placed by theirs.
//
// One person alone has no fuse to pass: they do as many tasks as they can before the time
// runs out.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <utility>
#include <vector>

namespace hotpotato {

// The numbers to tune.
inline constexpr int lives_each = 3;
inline constexpr int64_t fuse_shortest_ms = 20000, fuse_longest_ms = 60000;  // Counted only while a task is up.
inline constexpr int beats = 3;                                              // "3, 2, 1" as the knob changes hands,
inline constexpr int64_t beat_ms = 800;                                      // each this long.
inline constexpr int64_t settle_ms = 1500;         // After a bang, taps count for nothing for this long.
inline constexpr int64_t solo_ms = 30000;          // How long one person alone has.
inline constexpr int64_t slowest_tick_ms = 900, fastest_tick_ms = 140;  // The fuse's ticks, new and nearly burnt.

// The tasks.
inline constexpr int dial_highest = 10;                    // The dial goes from 0 to this.
inline constexpr int fewest_taps = 3, most_taps = 8;       // "Tap 5 times".
inline constexpr int fewest_clicks = 6, most_clicks = 12;  // "Twist right", exactly this many clicks.
inline constexpr int fewest_back = 3, most_back = 7;       // Each way, where it is one way and then back.
inline constexpr int64_t rest_ms = 500;                    // How long a twist must rest on its last click.
inline constexpr int steps = 3;                            // Swipes in a row, and spots in a row.
inline constexpr int spot_reach = 60;                      // How near a spot a tap must land, in pixels.
inline constexpr int64_t hands_off_ms = 2000;              // How long the knob must be left alone.

// Where a spot may be, from the middle of the glass.
inline constexpr int spot_places = 8;
inline constexpr int spot_across[spot_places] = {0, 71, 100, 71, 0, -71, -100, -71};
inline constexpr int spot_down[spot_places] = {-100, -71, 0, 71, 100, 71, 0, -71};

enum class Kind {
  dial,       // Twist to a number, then tap.
  taps,       // Tap so many times.
  swipes,     // Swipe three ways in order. A wrong one starts them again.
  spots,      // Tap three spots as each appears.
  wind,       // Twist exactly so many clicks one way, and sometimes then so many back. A click
              // too many starts it again, and a click the other way undoes one.
  hands_off,  // Touch nothing for a while. Any twist or touch starts the wait again.
};
inline constexpr int kinds = 6;

// What something done to the knob came to.
enum class Did { nothing, moved, wrong, done, bang };

struct Task {
  Kind kind = Kind::taps;
  int need = 0, done = 0;  // Taps, clicks, swipes or spots: how many it takes, and how many are done.
  int at = 0, to = 0;      // The dial: where it is, and where it is to go.
  int way = 1;             // Winding: 1 clockwise first, -1 the other way.
  int then = 0, leg = 0;   // Winding: the clicks back the other way, if any, and whether it is on them.
  bool far = false;        // Winding: the last twist went a click too far, and it began again.
  int step[steps] = {};    // Each swipe (0 up, 1 right, 2 down, 3 left), or each spot's place.
  int64_t since = 0;       // Hands off: when the knob was last touched.

  // A task made from one random number, of any kind but the `last` (-1 for none before it).
  static Task dealt(uint32_t random, int last, int64_t now) {
    const auto pick = [&random](int of) { return static_cast<int>(std::exchange(random, random / of) % of); };
    Task task;
    task.kind = static_cast<Kind>((last + 1 + pick(kinds - 1)) % kinds);

    switch (task.kind) {
      case Kind::dial:
        // It starts at least three clicks from where it is to go.
        task.to = 1 + pick(dial_highest - 1);
        task.at = (task.to + 3 + pick(5)) % (dial_highest + 1);
        break;
      case Kind::taps:
        task.need = fewest_taps + pick(most_taps - fewest_taps + 1);
        break;
      case Kind::swipes:
        task.need = steps;
        for (int &towards : task.step) towards = pick(4);
        break;
      case Kind::spots:
        // No spot is where the one before it was.
        task.need = steps;
        task.step[0] = pick(spot_places);
        for (int spot = 1; spot < steps; ++spot) task.step[spot] = (task.step[spot - 1] + 1 + pick(spot_places - 1)) % spot_places;
        break;
      case Kind::wind:
        // Half are one way, and half are fewer clicks one way and then back.
        task.way = pick(2) ? 1 : -1;
        if (pick(2)) {
          task.need = fewest_clicks + pick(most_clicks - fewest_clicks + 1);
        } else {
          task.need = fewest_back + pick(most_back - fewest_back + 1);
          task.then = fewest_back + pick(most_back - fewest_back + 1);
        }
        break;
      case Kind::hands_off:
        task.since = now;
        break;
    }
    return task;
  }

  Did turned(int detents, int64_t now) {
    if (kind == Kind::dial) {
      const int was = std::exchange(at, std::clamp(at + detents, 0, dial_highest));
      return at == was ? Did::nothing : Did::moved;
    }
    return kind == Kind::wind ? wound(detents, now) : fumbled(now);
  }

  // A tap at this place on the glass, which is 360 pixels across.
  Did tapped(int x, int y, int64_t now) {
    if (kind == Kind::dial) return at == to ? Did::done : Did::wrong;
    if (kind == Kind::taps) return stepped();
    if (kind != Kind::spots) return fumbled(now);

    const int across = x - 180 - spot_across[step[done]], down = y - 180 - spot_down[step[done]];
    return across * across + down * down > spot_reach * spot_reach ? Did::wrong : stepped();
  }

  // A swipe: 0 up, 1 right, 2 down, 3 left.
  Did swiped(int towards, int64_t now) {
    if (kind != Kind::swipes) return fumbled(now);
    if (towards == step[done]) return stepped();
    done = 0;
    return Did::wrong;
  }

  // Anything done to the knob that is no part of the task. Only hands off minds.
  Did fumbled(int64_t now) {
    if (kind != Kind::hands_off) return Did::nothing;
    since = now;
    return Did::wrong;
  }

  // Winding: the clicks this way, which way that is, and whether no turn back follows.
  int goal() const { return leg ? then : need; }
  int heading() const { return leg ? -way : way; }
  bool last() const { return leg == 1 || then == 0; }

  // When waiting will have finished the task, or -1 while waiting does nothing for it: the
  // knob left alone for long enough, or a twist resting on its last click.
  int64_t due() const {
    if (kind == Kind::hands_off) return since + hands_off_ms;
    return kind == Kind::wind && last() && done == goal() ? since + rest_ms : -1;
  }
  bool waited(int64_t now) const { return due() >= 0 && now >= due(); }

 private:
  Did stepped() { return ++done >= need ? Did::done : Did::moved; }

  // A twist, click by click. It is never done by twisting: it must rest on its last click.
  Did wound(int detents, int64_t now) {
    since = now, far = false;
    for (int click = std::abs(detents); click > 0; --click) {
      const bool onward = (detents > 0) == (heading() > 0);
      if (onward && done == goal()) {
        // A click too many, on either leg, and it all starts again.
        leg = 0, done = 0, far = true;
        return Did::wrong;
      }
      if (onward) ++done;
      else if (done == goal() && !last()) leg = 1, done = 1;  // The turn back, made on the right click.
      else done = std::max(0, done - 1);
    }
    return Did::moved;
  }
};

enum class Phase {
  ready,  // Whoever holds the knob is to light the fuse, or start their time.
  task,   // A task is up, and the fuse is burning.
  swap,   // The knob is changing hands, to a count. Nothing done to it counts.
  bang,   // The fuse went off, and whoever held the knob has lost a life.
  over,   // Someone has no lives left, or one person's time is up.
};

// The functions that may set a task are given `random`, which is called for each number they
// need: one for a task, and one before it for a fuse.
struct Game {
  Phase phase = Phase::ready;
  std::vector<int> lives;  // Only named players have lives.
  bool passing = false;    // One shared knob, with no names or elimination.
  int holder = 0;          // The seat whose hands the knob is in, or is on its way to.
  Task task;
  int last = -1;           // The kind of the task before, so that none comes twice running.
  int done = 0;            // Tasks done since the fuse was lit.
  int64_t fuse = 0;        // The whole fuse, or one person's whole time.
  int64_t left = 0;        // What is left of it while the knob changes hands.
  int64_t bang_at = 0;     // When it goes off, while a task is up.
  int64_t until = 0;       // When the knob has changed hands, or a bang's taps count again.

  bool solo() const { return lives.empty() && !passing; }
  int players() const { return std::max<int>(1, static_cast<int>(lives.size())); }
  int next() const { return (holder + 1) % players(); }
  // Whoever lost the last life has none left.
  bool out() const { return !lives.empty() && lives[holder] == 0; }
  // The count while the knob changes hands: 3, 2, 1.
  int beat(int64_t now) const { return static_cast<int>(std::clamp<int64_t>((until - now + beat_ms - 1) / beat_ms, 1, beats)); }
  // How long until the fuse's next tick: shorter the more of it has burnt.
  int64_t tick_ms(int64_t now) const {
    const int64_t burnt = std::clamp<int64_t>(fuse - (bang_at - now), 0, fuse);
    return slowest_tick_ms - (slowest_tick_ms - fastest_tick_ms) * burnt / std::max<int64_t>(fuse, 1);
  }

  // A game for everyone at the table, with the knob in the hands of `first`. One person, or
  // nobody, plays alone.
  void begin(int at_table, int first) {
    *this = {};
    if (at_table < 2) return;
    lives.assign(at_table, lives_each);
    holder = first % at_table;
  }

  template <typename Random> Did turned(int detents, int64_t now, Random &&random) {
    return phase == Phase::task ? after(task.turned(detents, now), now, random) : Did::nothing;
  }
  template <typename Random> Did swiped(int towards, int64_t now, Random &&random) {
    return phase == Phase::task ? after(task.swiped(towards, now), now, random) : Did::nothing;
  }
  template <typename Random> Did fumbled(int64_t now, Random &&random) {
    return phase == Phase::task ? after(task.fumbled(now), now, random) : Did::nothing;
  }

  // A tap lights the fuse, is part of a task, or moves on from a bang once it has settled.
  template <typename Random> Did tapped(int x, int y, int64_t now, Random &&random) {
    if (phase == Phase::task) return after(task.tapped(x, y, now), now, random);
    if (phase == Phase::ready) {
      fuse = solo() ? solo_ms : fuse_shortest_ms + static_cast<int64_t>(random() % (fuse_longest_ms - fuse_shortest_ms + 1));
      bang_at = now + fuse, done = 0;
      deal(now, random);
      return Did::done;
    }
    if (phase != Phase::bang || now < until) return Did::nothing;
    phase = out() ? Phase::over : Phase::ready;
    return Did::moved;
  }

  // Time has passed: the fuse goes off, the knob has changed hands, or a task that is
  // finished by waiting has waited long enough.
  template <typename Random> Did tick(int64_t now, Random &&random) {
    if (phase == Phase::swap && now >= until) {
      bang_at = now + left;
      deal(now, random);
      return Did::moved;
    }
    if (phase != Phase::task) return Did::nothing;

    if (now >= bang_at) {
      if (solo()) {
        phase = Phase::over;
      } else {
        if (!passing) --lives[holder];
        phase = Phase::bang, until = now + settle_ms;
      }
      return Did::bang;
    }
    return task.waited(now) ? after(Did::done, now, random) : Did::nothing;
  }

 private:
  template <typename Random> void deal(int64_t now, Random &&random) {
    task = Task::dealt(random(), last, now);
    last = static_cast<int>(task.kind);
    phase = Phase::task;
  }

  // A task that is done sends the knob on, and the fuse waits until it has got there. One
  // person alone is set the next at once.
  template <typename Random> Did after(Did did, int64_t now, Random &&random) {
    if (did != Did::done) return did;
    ++done;
    if (solo()) {
      deal(now, random);
    } else {
      left = bang_at - now, holder = next();
      phase = Phase::swap, until = now + beats * beat_ms;
    }
    return did;
  }
};

}  // namespace hotpotato
