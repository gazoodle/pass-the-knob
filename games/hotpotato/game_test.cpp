// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Hot Potato (game.h). Prints nothing and exits 0 when it passes. Run it with
// tools/test.
#undef NDEBUG
#include <cassert>
#include <set>
#include "game.h"

using namespace hotpotato;

namespace {

// Random numbers a test can know: each is the count so far, scrambled.
struct Dice {
  uint32_t count = 0;
  uint32_t operator()() { return ++count * 2654435761u; }
};

// How long a task takes of itself: the knob left alone, or a twist resting on its last click.
int64_t waits(const Task &task) { return task.kind == Kind::hands_off ? hands_off_ms : task.kind == Kind::wind ? rest_ms : 0; }

// Does what the game's task asks, moving time on by waits(). What the last of it came to.
Did work(Game &game, int64_t &now, Dice &dice) {
  const Task task = game.task;
  Did did = Did::nothing;
  switch (task.kind) {
    case Kind::dial:
      game.turned(task.to - task.at, now, dice);
      return game.tapped(180, 180, now, dice);
    case Kind::taps:
      for (int tap = 0; tap < task.need; ++tap) did = game.tapped(180, 180, now, dice);
      return did;
    case Kind::swipes:
      for (const int towards : task.step) did = game.swiped(towards, now, dice);
      return did;
    case Kind::spots:
      for (const int place : task.step) did = game.tapped(180 + spot_across[place], 180 + spot_down[place], now, dice);
      return did;
    case Kind::wind:
      game.turned(task.way * task.need, now, dice);
      if (task.then > 0) game.turned(-task.way * task.then, now, dice);
      now += rest_ms;
      return game.tick(now, dice);
    case Kind::hands_off:
      now += hands_off_ms;
      return game.tick(now, dice);
  }
  return did;
}

void every_task_that_can_be_dealt_can_be_done() {
  std::set<Kind> seen;
  std::set<bool> ways;  // A twist one way, and one that turns back.
  for (uint32_t random = 0; random < 5000; ++random)
    for (int last = -1; last < kinds; ++last) {
      const Task task = Task::dealt(random * 2654435761u, last, 1000);
      assert(static_cast<int>(task.kind) != last);
      seen.insert(task.kind);

      if (task.kind == Kind::dial) assert(task.to >= 1 && task.to < dial_highest && task.at >= 0 && task.at <= dial_highest && std::abs(task.at - task.to) >= 3);
      if (task.kind == Kind::taps) assert(task.need >= fewest_taps && task.need <= most_taps);
      if (task.kind == Kind::wind) {
        const int fewest = task.then ? fewest_back : fewest_clicks, most = task.then ? most_back : most_clicks;
        assert(task.need >= fewest && task.need <= most && (task.way == 1 || task.way == -1) && (task.then == 0 || (task.then >= fewest_back && task.then <= most_back)));
        ways.insert(task.then > 0);
      }
      if (task.kind == Kind::spots) assert(task.step[0] != task.step[1] && task.step[1] != task.step[2]);
      if (task.kind == Kind::hands_off) assert(task.since == 1000);
    }
  assert(static_cast<int>(seen.size()) == kinds && ways.size() == 2);

  // One person alone is set the next task the moment one is done, so every kind comes up.
  Game game;
  Dice dice;
  int64_t now = 0;
  game.begin(1, 0);
  assert(game.solo() && game.tapped(180, 180, now, dice) == Did::done && game.phase == Phase::task);
  seen.clear();
  for (int task = 0; task < 200; ++task) {
    game.bang_at = now + solo_ms;
    seen.insert(game.task.kind);
    assert(work(game, now, dice) == Did::done && game.done == task + 1);
  }
  assert(static_cast<int>(seen.size()) == kinds);
}

void a_wrong_move_costs_time_and_not_the_task() {
  // A tap off the number does nothing, and the dial stops at its ends.
  Task dial;
  dial.kind = Kind::dial, dial.at = 2, dial.to = 7;
  assert(dial.tapped(180, 180, 0) == Did::wrong && dial.turned(-5, 0) == Did::moved && dial.at == 0 && dial.turned(-1, 0) == Did::nothing);
  assert(dial.turned(7, 0) == Did::moved && dial.tapped(180, 180, 0) == Did::done);

  // A wrong swipe starts the three again.
  Task swipes;
  swipes.kind = Kind::swipes, swipes.need = steps, swipes.step[0] = 1, swipes.step[1] = 3, swipes.step[2] = 0;
  assert(swipes.swiped(1, 0) == Did::moved && swipes.swiped(2, 0) == Did::wrong && swipes.done == 0);
  assert(swipes.swiped(1, 0) == Did::moved && swipes.swiped(3, 0) == Did::moved && swipes.swiped(0, 0) == Did::done);
  assert(swipes.tapped(180, 180, 0) == Did::nothing && swipes.turned(3, 0) == Did::nothing);

  // A tap that misses the spot is not counted. One near it is.
  Task spots;
  spots.kind = Kind::spots, spots.need = steps, spots.step[0] = 0, spots.step[1] = 4, spots.step[2] = 2;
  assert(spots.tapped(180, 280, 0) == Did::wrong && spots.done == 0);
  assert(spots.tapped(180 + spot_reach - 1, 80, 0) == Did::moved && spots.tapped(180, 280, 0) == Did::moved && spots.tapped(280, 180, 0) == Did::done);

  // A twist one way. A click the wrong way undoes one, and never more than have been done.
  Task wind;
  wind.kind = Kind::wind, wind.need = 6, wind.way = -1;
  assert(wind.turned(2, 0) == Did::moved && wind.done == 0 && wind.turned(-4, 0) == Did::moved && wind.turned(1, 0) == Did::moved && wind.done == 3);

  // It is done by resting on the last click, and not by reaching it.
  assert(wind.due() < 0 && wind.turned(-3, 100) == Did::moved && wind.done == 6 && wind.due() == 100 + rest_ms);
  assert(!wind.waited(100 + rest_ms - 1) && wind.waited(100 + rest_ms));

  // A click too many starts it again, however many came with it, and it says so until the
  // next twist. A click back from the last is one undone, and it rests there no longer.
  assert(wind.turned(-3, 200) == Did::wrong && wind.done == 0 && wind.far && wind.due() < 0);
  assert(wind.turned(-6, 300) == Did::moved && !wind.far && wind.turned(1, 400) == Did::moved && wind.done == 5 && wind.due() < 0);

  // One way and then back: the turn back must come on the right click.
  Task back;
  back.kind = Kind::wind, back.need = 3, back.then = 4, back.way = 1;
  assert(back.turned(2, 0) == Did::moved && back.turned(-1, 0) == Did::moved && back.done == 1 && back.leg == 0);
  assert(back.turned(2, 0) == Did::moved && back.done == 3 && !back.last() && back.due() < 0 && back.heading() == 1);
  assert(back.turned(-2, 0) == Did::moved && back.leg == 1 && back.done == 2 && back.heading() == -1 && back.goal() == 4);
  assert(back.turned(-2, 50) == Did::moved && back.last() && back.waited(50 + rest_ms));

  // A click too many on the way back starts the whole of it again, and so does one on the way out.
  assert(back.turned(-1, 60) == Did::wrong && back.leg == 0 && back.done == 0 && back.far);
  assert(back.turned(4, 70) == Did::wrong && back.done == 0);
  assert(back.turned(3, 80) == Did::moved && back.turned(-4, 90) == Did::moved && back.waited(90 + rest_ms));

  // Hands off: anything at all starts the wait again.
  Task off;
  off.kind = Kind::hands_off, off.since = 0;
  assert(!off.waited(hands_off_ms - 1) && off.waited(hands_off_ms));
  assert(off.turned(1, 500) == Did::wrong && off.tapped(1, 1, 900) == Did::wrong && off.swiped(2, 1000) == Did::wrong && off.fumbled(1500) == Did::wrong);
  assert(!off.waited(1500 + hands_off_ms - 1) && off.waited(1500 + hands_off_ms));
}

void the_fuse_burns_only_while_a_task_is_up() {
  Game game;
  Dice dice;
  int64_t now = 5000;
  game.begin(3, 4);
  assert(!game.solo() && game.holder == 1 && game.lives == std::vector<int>(3, lives_each));

  // Nothing but a tap lights it.
  assert(game.turned(3, now, dice) == Did::nothing && game.tick(now + 100000, dice) == Did::nothing && game.phase == Phase::ready);
  assert(game.tapped(180, 180, now, dice) == Did::done && game.phase == Phase::task);
  assert(game.fuse >= fuse_shortest_ms && game.fuse <= fuse_longest_ms && game.bang_at == now + game.fuse);
  assert(game.tick_ms(now) == slowest_tick_ms);

  // A task done three seconds in sends the knob to the next person, to a count of three.
  now += 3000 - waits(game.task);
  assert(work(game, now, dice) == Did::done && game.phase == Phase::swap && game.holder == 2 && game.done == 1);
  assert(game.left == game.fuse - 3000 && game.beat(now) == 3 && game.beat(now + beat_ms) == 2 && game.beat(now + 3 * beat_ms - 1) == 1);

  // Nothing done to it on the way counts, and the fuse can't go off.
  assert(game.tapped(180, 180, now, dice) == Did::nothing && game.turned(5, now, dice) == Did::nothing && game.swiped(1, now, dice) == Did::nothing);
  assert(game.tick(now + beats * beat_ms - 1, dice) == Did::nothing && game.phase == Phase::swap);

  // Then the next person has a task, of another kind, and as much fuse as was left.
  const int before = game.last;
  now += beats * beat_ms;
  assert(game.tick(now, dice) == Did::moved && game.phase == Phase::task && static_cast<int>(game.task.kind) != before);
  assert(game.bang_at == now + game.fuse - 3000 && game.tick_ms(now) < slowest_tick_ms);
  assert(game.tick_ms(game.bang_at) == fastest_tick_ms);
}

void a_bang_costs_a_life_and_the_game_ends_when_someone_has_none() {
  Game game;
  Dice dice;
  int64_t now = 0;
  game.begin(2, 0);

  for (int bang = 1; bang <= lives_each; ++bang) {
    assert(game.phase == Phase::ready && game.holder == 0);
    game.tapped(180, 180, now, dice);
    assert(game.tick(game.bang_at - 1, dice) != Did::bang);
    now = game.bang_at;
    assert(game.tick(now, dice) == Did::bang && game.phase == Phase::bang && game.lives[0] == lives_each - bang && game.lives[1] == lives_each);

    // The taps of someone still at their task count for nothing until it has settled.
    assert(game.tapped(180, 180, now + settle_ms - 1, dice) == Did::nothing && game.phase == Phase::bang);
    now += settle_ms;
    assert(game.out() == (bang == lives_each) && game.tapped(180, 180, now, dice) == Did::moved);
  }

  // Whoever lost the life lit each next fuse. Now they have none, and it is over.
  assert(game.phase == Phase::over && game.tapped(180, 180, now, dice) == Did::nothing && game.tick(now + 100000, dice) == Did::nothing);

  // Another game gives everyone their lives back, and takes in whoever has sat down since.
  game.begin(4, game.holder);
  assert(game.phase == Phase::ready && game.lives == std::vector<int>(4, lives_each) && game.done == 0);
}

void one_person_alone_has_thirty_seconds() {
  for (const int at_table : {0, 1}) {
    Game game;
    Dice dice;
    int64_t now = 100;
    game.begin(at_table, 3);
    assert(game.solo() && game.holder == 0 && game.players() == 1 && !game.out());

    // No fuse is drawn for it, so the one number asked for is the task's.
    game.tapped(180, 180, now, dice);
    assert(dice.count == 1 && game.fuse == solo_ms && game.bang_at == now + solo_ms);
    for (int task = 0; task < 5; ++task) {
      now += 1000 - waits(game.task);
      assert(work(game, now, dice) == Did::done && game.phase == Phase::task && game.holder == 0);
    }

    // Time is up, with a task half done.
    assert(game.tick(game.bang_at, dice) == Did::bang && game.phase == Phase::over && game.done == 5);
  }
}

}  // namespace

int main() {
  every_task_that_can_be_dealt_can_be_done();
  a_wrong_move_costs_time_and_not_the_task();
  the_fuse_burns_only_while_a_task_is_up();
  a_bang_costs_a_life_and_the_game_ends_when_someone_has_none();
  one_person_alone_has_thirty_seconds();
}
