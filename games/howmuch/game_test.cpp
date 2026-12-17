// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of How Much of a Knob? (game.h). Prints nothing and exits 0 when it passes. Run
// it with tools/test.
#undef NDEBUG
#include <cassert>
#include <tuple>
#include "game.h"

using namespace howmuch;

namespace {

// A turn played through: the rater reads, sets `secret` and hands the knob on, and the table
// sets `guess`. It is left at the reveal.
void play(Game &game, int secret, int guess) {
  assert(game.phase == Phase::reading && game.tap(game.players));
  assert(game.phase == Phase::rating && game.pointer == centre);
  game.turn(secret - centre);
  assert(game.tap(game.players) && game.phase == Phase::handing && game.secret == secret);
  game.taken();
  assert(game.phase == Phase::guessing && game.pointer == centre);
  game.turn(guess - centre);
  assert(game.tap(game.players) && game.phase == Phase::reveal && game.guess == guess);
}

void it_takes_two() {
  Game game;
  assert(!game.begin(0, 0) && !game.begin(1, 0) && game.phase == Phase::waiting);
  assert(!game.tap(1) && !game.turn(1));
  assert(game.begin(2, 5) && game.phase == Phase::handing && game.rater == 1 && game.holder() == 1);
}

void the_dial_stays_on_the_scale_and_turns_only_when_it_is_set() {
  Game game;
  game.begin(3, 0);
  assert(!game.turn(1));  // On its way to someone.
  game.taken();
  assert(!game.turn(1));  // While it is read out.
  game.tap(3);
  assert(game.turn(3) && game.pointer == 8);
  assert(game.turn(9) && game.pointer == highest && !game.turn(1));
  assert(game.turn(-40) && game.pointer == lowest && !game.turn(-1));
}

void a_guess_scores_for_the_whole_table() {
  for (const auto &[secret, guess, points] : {std::tuple{7, 7, 2}, {7, 6, 1}, {7, 8, 1}, {7, 5, 0}, {0, 10, 0}, {0, 0, 2}}) {
    Game game;
    game.begin(4, 0);
    game.taken();
    play(game, secret, guess);
    assert(game.points() == points && game.score == points && game.turns == 1);
  }
}

void the_knob_goes_round_and_whoever_guessed_scores_the_next() {
  Game game;
  game.begin(3, 2);
  assert(game.holder() == 2);
  game.taken();

  // Seat 2 scores it, and seat 0, the next round the table, sets the guess.
  assert(game.rater == 2 && game.guesser() == 0 && game.holder() == 2);
  play(game, 4, 4);
  assert(game.holder() == 0);

  // Seat 0 has the knob, so the next is theirs with nothing passed.
  assert(game.tap(3) && game.phase == Phase::reading && game.rater == 0 && game.secret == -1 && game.guess == -1);
  play(game, 9, 8);
  assert(game.tap(3) && game.rater == 1);
  play(game, 2, 6);
  assert(game.score == 3 && game.turns == 3 && game.most() == 6);

  // Everyone has scored one: the round is over, and the knob is where the next begins.
  assert(game.tap(3) && game.phase == Phase::summary && game.holder() == 2 && game.score == 3);
}

void the_next_round_takes_whoever_has_sat_down() {
  Game game;
  game.begin(2, 0);
  game.taken();
  play(game, 5, 5);
  game.tap(2);
  play(game, 5, 5);
  game.tap(2);
  assert(game.phase == Phase::summary && game.rater == 0);

  // A third sat down during the round. They are in the next, which starts where the knob is.
  assert(game.tap(3) && game.phase == Phase::reading && game.players == 3 && game.rater == 0 && game.score == 0 && game.turns == 0);
}

}  // namespace

int main() {
  it_takes_two();
  the_dial_stays_on_the_scale_and_turns_only_when_it_is_set();
  a_guess_scores_for_the_whole_table();
  the_knob_goes_round_and_whoever_guessed_scores_the_next();
  the_next_round_takes_whoever_has_sat_down();
}
