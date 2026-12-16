// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Round the Houses (game.h). Prints nothing and exits 0 when it passes. Run it with
// tools/test.
#undef NDEBUG
#include <cassert>
#include "game.h"

using namespace describe;

namespace {

// Six at the table: seats 0 and 1 are a pair, and 2 and 3. The other two sit out, so the game
// is in pairs.
Game paired() {
  Game game;
  assert(game.pair(0, 1, 6) && game.pair(2, 3, 6) && game.sit_out(4, true, 6) && game.sit_out(5, true, 6));
  return game;
}

// Four at the table, and seat 1 sits out, so 0, 2 and 3 play each for themselves.
Game alone() {
  Game game;
  assert(game.sit_out(1, true, 4) && game.begin(4) && game.solo() && game.players().size() == 3);
  return game;
}

// A whole turn in which `right` are guessed, from the knob in the describer's hand to time up.
void turn(Game &game, int right) {
  assert(game.start(0, nobody));
  for (int guess = 0; guess < right; ++guess) assert(game.correct());
  assert(game.tick(turn_ms) && game.phase() == Phase::over);
}

// A game that has reached a turn, with the clock at 1000.
Game playing() {
  Game game = paired();
  assert(game.begin(6) && game.passed() && game.start(1000, nobody));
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
  assert(game.sit_out(4, false, 6) && game.sit_out(5, false, 6));
  assert(game.ask(4, 0, 6) == false && game.ask(4, 5, 6) && game.ask(5, 4, 6) && game.pairs().size() == 3);
  // Two taken from other pairs leave their partners with nobody, and nobody asking for them.
  assert(game.pair(0, 2, 6) && game.pairs().size() == 2 && game.partner(0) == 2 && game.partner(1) == nobody && game.partner(3) == nobody);
  assert(game.ask(1, 3, 6) && game.pair(3, 5, 6) && game.asked(1) == nobody && game.partner(4) == nobody);
  assert(!game.pair(1, 1, 6) && !game.pair(1, 6, 6));
}

void a_game_in_pairs_needs_two_and_keeps_them_once_started() {
  Game game;
  // One pair is not a game in pairs, and nor is one person a game.
  assert(!game.can_start(1) && !game.begin(1));
  assert(game.pair(0, 1, 2) && !game.in_pairs(2) && game.can_start(2));
  assert(game.pair(2, 3, 4) && game.in_pairs(4) && game.begin(4) && !game.solo() && game.phase() == Phase::passing);
  assert(!game.pair(0, 2, 4) && !game.ask(0, 2, 4) && !game.split(0) && !game.sit_out(0, true, 4) && game.pairs().size() == 2);
}

void it_is_each_for_themselves_unless_everyone_has_a_partner() {
  Game game;
  // Five can't all have partners, however many pairs they make.
  assert(game.can_start(3) && !game.in_pairs(3));
  assert(game.pair(0, 1, 5) && game.pair(2, 3, 5) && game.can_start(5) && !game.in_pairs(5));
  // With the fifth sitting out, they can, and the game would be in pairs.
  assert(game.sit_out(4, true, 5) && game.out(4) && game.in(5) == 4 && game.in_pairs(5) && !game.sit_out(4, true, 5));

  // Sitting out ends a pair and any asking, and nobody asks someone who is out.
  assert(game.sit_out(0, true, 5) && game.partner(1) == nobody && !game.in_pairs(5) && game.can_start(5));
  assert(!game.ask(1, 0, 5) && !game.ask(0, 1, 5) && !game.sit_out(5, true, 5) && !game.sit_out(-1, true, 5));
  // They come back in by saying so, or by the marshal pairing them.
  assert(game.sit_out(4, false, 5) && !game.out(4) && game.pair(0, 1, 5) && !game.out(0) && game.in(5) == 5);

  // The game takes everyone who is in, pairs or not, and leaves out whoever isn't.
  assert(game.sit_out(2, true, 5) && game.begin(5) && game.solo());
  const int seats[] = {0, 1, 3, 4};
  for (int player = 0; player < 4; ++player) assert(game.players()[player].seat == seats[player] && game.players()[player].points == 0);
}

void a_quizmaster_describes_to_each_of_the_others_and_then_the_next_does() {
  Game game = alone();
  // Who describes and who guesses, a turn at a time, and whether the knob is passed first.
  const int order[][4] = {{0, 2, 1, true}, {0, 3, 1, false}, {2, 3, 2, true}, {2, 0, 2, false}, {3, 0, 3, true}, {3, 2, 3, false}, {0, 2, 4, true}};
  for (const auto &[describer, guesser, round, pass] : order) {
    assert(game.describer() == describer && game.guesser() == guesser && game.round() == round);
    assert(game.phase() == (pass ? Phase::passing : Phase::ready) && game.passed() == static_cast<bool>(pass));
    turn(game, 0);
    assert(game.next());
  }
}

void a_guesser_scores_their_own_and_the_quizmaster_the_average() {
  Game game = alone();
  assert(game.passed());
  // Seat 2 gets three and seat 3 two. The quizmaster is paid when their round ends: two and
  // a half, which is three to the nearest point.
  turn(game, 3);
  assert(game.points() == 3 && game.players()[0].points == 0 && game.next());
  turn(game, 2);
  assert(game.players()[0].points == 3 && game.players()[1].points == 3 && game.players()[2].points == 2);

  // The next quizmaster's round is cut short by the table finishing, and they are paid for
  // the one turn there was. Nobody is paid twice.
  assert(game.next() && game.passed());
  turn(game, 1);
  assert(game.players()[1].points == 3 && game.finish());
  assert(game.players()[0].points == 3 && game.players()[1].points == 4 && game.players()[2].points == 3);

  // A game finished at the end of a round has paid its quizmaster already.
  Game whole = alone();
  assert(whole.passed());
  turn(whole, 4);
  assert(whole.next());
  turn(whole, 4);
  assert(whole.finish() && whole.players()[0].points == 4);
  // Played again, the points start again.
  assert(whole.again() && whole.begin(4) && whole.players()[0].points == 0 && whole.players()[1].points == 0);
}

void two_describe_to_each_other_and_only_the_guesser_scores() {
  Game game;
  assert(game.begin(2) && game.solo() && game.describer() == 0 && game.guesser() == 1 && game.passed());
  turn(game, 3);
  assert(game.players()[0].points == 0 && game.players()[1].points == 3);

  // The knob goes to the other, and a round is the one turn.
  assert(game.next() && game.phase() == Phase::passing && game.describer() == 1 && game.guesser() == 0 && game.round() == 2 && game.passed());
  turn(game, 1);
  assert(game.finish() && game.players()[0].points == 1 && game.players()[1].points == 3);
}

void the_knob_goes_to_each_of_a_pair_and_then_to_the_next() {
  Game game = paired();
  assert(game.begin(6) && !game.solo());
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

void a_turn_is_a_minute_of_points_and_skips() {
  Game game = playing();
  assert(game.left(1000) == 60 && game.left(1001) == 60 && game.left(2000) == 59 && game.left(60001) == 1 && game.left(61000) == 0);
  assert(game.right() == 0 && game.adjudicator() == nobody);

  // Each right answer is a point and a new word. Any word may be skipped, for no points.
  const int word = game.word();
  assert(game.correct() && game.correct() && game.right() == 2 && game.pairs()[0].points == 2 && game.word() == word + 2);
  assert(game.skip() && game.skip() && game.right() == 2 && game.word() == word + 4);
  // A foul loses the word and nothing else.
  assert(game.foul() && game.fouls() == 1 && game.right() == 2 && game.word() == word + 5);

  // The clock ends the turn, and nothing counts after it.
  assert(!game.tick(60999) && game.tick(61000) && game.phase() == Phase::over && game.left(61000) == 0);
  assert(!game.correct() && !game.skip() && !game.foul() && game.pairs()[0].points == 2);

  // The partner's turn starts afresh, and adds to the pair's points.
  assert(game.next() && game.passed() && game.start(70000, nobody));
  assert(game.right() == 0 && game.fouls() == 0 && game.correct() && game.pairs()[0].points == 3);
}

void an_adjudicator_is_only_for_a_table_that_wants_one() {
  Game game = paired();
  assert(!game.adjudicated() && game.begin(6) && game.passed() && game.start(0, 3) && game.adjudicator() == nobody);
  // It is not changed in the middle of a turn.
  assert(!game.adjudicate(true) && game.tick(turn_ms) && game.adjudicate(true) && game.adjudicated());
  assert(game.next() && game.passed() && game.start(0, 3) && game.adjudicator() == 3);
}

void the_table_finishes_when_it_likes_and_may_play_again() {
  Game game = playing();
  assert(game.correct() && !game.finish() && game.tick(61000) && game.finish() && game.phase() == Phase::finished);
  assert(!game.next() && !game.begin(6) && game.pairs()[0].points == 1);
  // The same pairs, or new ones, and the points start again.
  assert(game.again() && game.phase() == Phase::pairing && game.split(0) && game.pair(0, 4, 6) && game.pair(1, 5, 6));
  assert(game.begin(6) && !game.solo() && game.pairs().size() == 3 && game.pairs()[0].one == 2 && game.pairs()[0].points == 0 && game.turn() == 0);
}

}  // namespace

int main() {
  people_pair_by_asking_each_other();
  the_first_at_the_table_pairs_any_two();
  a_game_in_pairs_needs_two_and_keeps_them_once_started();
  it_is_each_for_themselves_unless_everyone_has_a_partner();
  a_quizmaster_describes_to_each_of_the_others_and_then_the_next_does();
  a_guesser_scores_their_own_and_the_quizmaster_the_average();
  two_describe_to_each_other_and_only_the_guesser_scores();
  the_knob_goes_to_each_of_a_pair_and_then_to_the_next();
  a_turn_is_a_minute_of_points_and_skips();
  an_adjudicator_is_only_for_a_table_that_wants_one();
  the_table_finishes_when_it_likes_and_may_play_again();
}
