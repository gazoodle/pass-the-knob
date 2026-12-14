// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The rules of Round the Houses (game.h). Prints nothing and exits 0 when it passes. Run it with
// tools/test.
#undef NDEBUG
#include <cassert>
#include "game.h"

using namespace describe;

namespace {

// Six at the table: seats 0 and 1 are a pair, and 2 and 3.
Game paired() {
  Game game;
  assert(game.pair(0, 1, 6) && game.pair(2, 3, 6));
  return game;
}

// A game that has reached a turn, with the clock at 1000.
Game playing() {
  Game game = paired();
  assert(game.begin() && game.passed() && game.start(1000, nobody));
  return game;
}

void people_pair_by_asking_each_other() {
  Game game;
  // One asking is not a pair. The other asking back is.
  assert(game.ask(0, 1, 4) && game.asked(0) == 1 && game.partner(0) == nobody && game.pairs().empty());
  assert(game.ask(1, 0, 4) && game.partner(0) == 1 && game.partner(1) == 0 && game.asked(0) == nobody);
  assert(game.pairs().size() == 1 && game.pairs()[0].one == 1 && game.pairs()[0].other == 0);

  // Nobody asks themselves, a seat that isn't there, or someone who has a partner.
  assert(!game.ask(2, 2, 4) && !game.ask(2, 4, 4) && !game.ask(2, -1, 4) && !game.ask(2, 0, 4) && !game.ask(0, 2, 4));
  // An asking is changed by asking another, and taken back by splitting.
  assert(game.ask(2, 3, 4) && game.split(2) && game.asked(2) == nobody && !game.split(2));
  // A pair is split by either of them.
  assert(game.split(0) && game.pairs().empty() && game.partner(1) == nobody);
}

void the_first_at_the_table_pairs_any_two() {
  Game game = paired();
  assert(game.ask(4, 0, 6) == false && game.ask(4, 5, 6) && game.ask(5, 4, 6) && game.pairs().size() == 3);
  // Two taken from other pairs leave their partners with nobody, and nobody asking for them.
  assert(game.pair(0, 2, 6) && game.pairs().size() == 2 && game.partner(0) == 2 && game.partner(1) == nobody && game.partner(3) == nobody);
  assert(game.ask(1, 3, 6) && game.pair(3, 5, 6) && game.asked(1) == nobody && game.partner(4) == nobody);
  assert(!game.pair(1, 1, 6) && !game.pair(1, 6, 6));
}

void a_game_needs_two_pairs_and_keeps_them_once_started() {
  Game game;
  assert(!game.can_start() && !game.begin());
  assert(game.pair(0, 1, 4) && !game.begin());
  assert(game.pair(2, 3, 4) && game.can_start() && game.begin() && game.phase() == Phase::passing);
  assert(!game.pair(0, 2, 4) && !game.ask(0, 2, 4) && !game.split(0) && game.pairs().size() == 2);
}

void the_knob_goes_to_each_of_a_pair_and_then_to_the_next() {
  Game game = paired();
  assert(game.begin());
  // Who describes and who guesses, a turn at a time, for two rounds.
  const int order[][3] = {{0, 1, 1}, {1, 0, 1}, {2, 3, 1}, {3, 2, 1}, {0, 1, 2}, {1, 0, 2}, {2, 3, 2}, {3, 2, 2}};
  int64_t now = 0;
  for (const auto &[describer, guesser, round] : order) {
    assert(game.phase() == Phase::passing && game.describer() == describer && game.guesser() == guesser && game.round() == round);
    // Nothing starts until they have the knob, and nothing moves on while the turn is on.
    assert(!game.start(now, nobody) && game.passed() && game.phase() == Phase::ready && !game.passed());
    assert(game.start(now, nobody) && game.phase() == Phase::playing && !game.next() && !game.finish());
    now += turn_ms;
    assert(game.tick(now) && game.phase() == Phase::over && !game.tick(now));
    assert(game.next());
  }
}

void a_turn_is_a_minute_of_points_with_one_skip() {
  Game game = playing();
  assert(game.left(1000) == 60 && game.left(1001) == 60 && game.left(2000) == 59 && game.left(60001) == 1 && game.left(61000) == 0);
  assert(game.right() == 0 && game.can_skip() && game.adjudicator() == nobody);

  // Each right answer is a point and a new word. One word may be skipped, and only one.
  const int word = game.word();
  assert(game.correct() && game.correct() && game.right() == 2 && game.pairs()[0].points == 2 && game.word() == word + 2);
  assert(game.skip() && !game.can_skip() && !game.skip() && game.right() == 2 && game.word() == word + 3);
  // A foul loses the word and nothing else.
  assert(game.foul() && game.fouls() == 1 && game.right() == 2 && game.word() == word + 4);

  // The clock ends the turn, and nothing counts after it.
  assert(!game.tick(60999) && game.tick(61000) && game.phase() == Phase::over && game.left(61000) == 0);
  assert(!game.correct() && !game.skip() && !game.foul() && game.pairs()[0].points == 2);

  // The partner's turn starts afresh, with a skip of its own, and adds to the pair's points.
  assert(game.next() && game.passed() && game.start(70000, nobody));
  assert(game.right() == 0 && game.fouls() == 0 && game.can_skip() && game.correct() && game.pairs()[0].points == 3);
}

void an_adjudicator_is_only_for_a_table_that_wants_one() {
  Game game = paired();
  assert(!game.adjudicated() && game.begin() && game.passed() && game.start(0, 3) && game.adjudicator() == nobody);
  // It is not changed in the middle of a turn.
  assert(!game.adjudicate(true) && game.tick(turn_ms) && game.adjudicate(true) && game.adjudicated());
  assert(game.next() && game.passed() && game.start(0, 3) && game.adjudicator() == 3);
}

void the_table_finishes_when_it_likes_and_may_play_again() {
  Game game = playing();
  assert(game.correct() && !game.finish() && game.tick(61000) && game.finish() && game.phase() == Phase::finished);
  assert(!game.next() && !game.begin() && game.pairs()[0].points == 1);
  // The same pairs, or new ones, and the points start again.
  assert(game.again() && game.phase() == Phase::pairing && game.split(0) && game.pair(0, 4, 6) && game.pair(1, 5, 6));
  assert(game.begin() && game.pairs().size() == 3 && game.pairs()[0].one == 2 && game.pairs()[0].points == 0 && game.turn() == 0);
}

}  // namespace

int main() {
  people_pair_by_asking_each_other();
  the_first_at_the_table_pairs_any_two();
  a_game_needs_two_pairs_and_keeps_them_once_started();
  the_knob_goes_to_each_of_a_pair_and_then_to_the_next();
  a_turn_is_a_minute_of_points_with_one_skip();
  an_adjudicator_is_only_for_a_table_that_wants_one();
  the_table_finishes_when_it_likes_and_may_play_again();
}
