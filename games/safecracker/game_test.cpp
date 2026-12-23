// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Safecracker (game.h): the wheels and what is felt at them, a turn's time, the
// loot shared and pocketed, the alarm, and naming the thief. Prints nothing and exits 0 when
// it passes. tools/test runs it.
#include "game.h"
#include <cassert>

using namespace safecracker;

namespace {

uint32_t next = 0;
uint32_t dice() { return next++; }

// How far to turn, this way, from the number at the top to another. A whole turn if it is there already.
int to(const Game &game, int number, int way) {
  const int far = ((number - game.dial.position) * way % numbers + numbers) % numbers;
  return way * (far ? far : numbers);
}

// Dials the whole combination, a step at a time, and says whether every click was as the safe's kind has it.
bool dial_it(Game &game) {
  bool as_expected = true;
  for (int wheel = 0; wheel < wheels; ++wheel) {
    const int way = Dial::way(wheel), steps = to(game, game.combination[wheel], way) * way;
    for (int step = 1; step <= steps; ++step) {
      const bool click = game.turned(way), on_it = step == steps;
      if (click != (game.quiet ? on_it : !on_it)) as_expected = false;
    }
  }
  return as_expected;
}

Game table(int players, uint32_t seed = 0) {
  next = seed;
  Game game;
  game.begin(players, 0, dice);
  return game;
}

void a_safe_is_felt_and_opened() {
  for (const uint32_t seed : {0u, 1u}) {  // A noisy safe and a quiet one.
    Game game = table(4, seed);
    assert(game.phase == Phase::ready && !game.turned(1));  // Nothing until their time starts.
    game.start(1000);
    assert(game.phase == Phase::cracking && game.ends == 1000 + turn_ms);

    assert(dial_it(game));
    assert(game.handle() == Handle::loot && game.phase == Phase::choosing);
  }
}

void a_wheel_set_wrong_hides_the_rest() {
  Game game = table(4, 0);
  assert(!game.quiet);
  game.start(0);

  // One past the first number, and back: that sets the first wheel wrong.
  game.turned(to(game, game.combination[0], 1) + 1);
  for (int step = 0; step < numbers; ++step) assert(game.turned(-1));  // Every number clicks.
  assert(game.handle() == Handle::locked && game.phase == Phase::cracking);

  // The handle let the wheels fall, so it can be dialled again from the start.
  assert(dial_it(game) && game.handle() == Handle::loot);
}

void a_quick_twist_feels_like_any_other() {
  Game game = table(4, 0);
  game.start(0);
  assert(game.turned(to(game, game.combination[0], 1) + 3));  // Across the number, on a noisy safe.
}

void shared() {
  Game game = table(4);
  game.start(0);
  dial_it(game), game.handle();
  game.choose(false);
  assert(game.phase == Phase::opened && game.opener == 0);
  assert((game.points == std::vector<int>{2 * share, share, share, share}));

  game.next(dice);
  assert(game.phase == Phase::passing && game.safe == 1 && game.holder == 1 && game.thief < 0);
}

void dithering_shares() {
  Game game = table(4);
  game.start(0);
  dial_it(game), game.handle();
  assert(game.tick(turn_ms) && game.phase == Phase::opened);
}

void the_alarm_with_the_loot_inside() {
  Game game = table(4);
  assert(game.limit == rounds * 4);
  int strongest = 0;
  for (int turn = 0; turn < game.limit; ++turn) {
    assert(game.holder == turn % 4);
    assert(game.level() >= strongest && game.level() < levels);  // The clicks never weaken.
    strongest = game.level();
    game.start(0);
    assert(!game.tick(turn_ms - 1) && game.tick(turn_ms));
    if (turn + 1 < game.limit) assert(game.phase == Phase::passing), game.taken();
  }
  assert(strongest == levels - 1);
  assert(game.phase == Phase::alarm && game.points == std::vector<int>(4, 0));
}

// Seat 1 pockets the loot on their first turn.
Game robbed() {
  Game game = table(4);
  game.start(0), game.tick(turn_ms), game.taken();
  game.start(0);
  dial_it(game), game.handle();
  game.choose(true);
  return game;
}

void pocketed_and_caught() {
  Game game = robbed();
  // Nothing shows: their turn goes on, and the alarm is once more round the table away.
  assert(game.phase == Phase::cracking && game.thief == 1 && game.limit == 2 + 4 && game.planned == 12 && game.level() == 0);
  game.tick(turn_ms), game.taken();

  // Seat 2 opens it and finds it empty.
  game.start(0);
  dial_it(game);
  assert(game.handle() == Handle::empty && game.phase == Phase::accusing && game.found_empty);
  game.accuse(1);
  assert(game.phase == Phase::verdict && game.caught());
  assert((game.points == std::vector<int>{share, 0, share, share}));
}

void pocketed_and_got_away_with() {
  Game game = robbed();
  for (int turn = 0; turn < 5; ++turn) {
    assert(game.phase == Phase::cracking || (game.start(0), true));
    game.tick(turn_ms), game.taken();
  }
  assert(game.phase == Phase::accusing && !game.found_empty);
  game.accuse(7);  // Nobody sits there.
  assert(game.phase == Phase::accusing);
  game.accuse(3);
  assert(!game.caught() && (game.points == std::vector<int>{0, 5 * share, 0, 0}));
}

void a_game_is_three_safes() {
  Game game = table(2);
  assert(game.limit == fewest_turns);
  for (int safe = 0; safe < safes; ++safe) {
    assert(game.phase != Phase::over);
    game.taken(), game.start(0);
    dial_it(game), game.handle(), game.choose(false);
    game.next(dice);
  }
  assert(game.phase == Phase::over && game.points[0] + game.points[1] == safes * 3 * share);
}

void one_person_alone() {
  Game game = table(0);
  assert(game.solo());
  game.start(0);
  assert(game.tick(turn_ms) && game.phase == Phase::ready);  // Nobody to pass it to.
  game.start(0);
  dial_it(game);
  assert(game.handle() == Handle::shared && game.phase == Phase::opened && game.points[0] == 2 * share);
}

}  // namespace

int main() {
  a_safe_is_felt_and_opened();
  a_wheel_set_wrong_hides_the_rest();
  a_quick_twist_feels_like_any_other();
  shared();
  dithering_shares();
  the_alarm_with_the_loot_inside();
  pocketed_and_caught();
  pocketed_and_got_away_with();
  a_game_is_three_safes();
  one_person_alone();
}
