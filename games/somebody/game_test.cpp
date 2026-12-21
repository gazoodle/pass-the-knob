// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Well, Somebody Did (game.h). Prints nothing and exits 0 when it passes. Run it
// with tools/test.
#undef NDEBUG
#include <cassert>
#include "game.h"

using namespace somebody;

namespace {

// A question played through: the first `yes` seats say yes and the rest no, and the table
// sets `guess`. It is left at the reveal.
void play(Game &game, int yes, int guess) {
  assert(game.phase == Phase::asking);
  for (int seat = 0; seat < game.players; ++seat) assert(game.vote(seat, seat < yes));
  assert(game.phase == Phase::guessing && game.pointer == 0 && game.yeses == yes);
  game.turn(guess);
  assert(game.tap(game.players) && game.phase == Phase::reveal && game.guess == guess);
}

void it_takes_three() {
  Game game;
  assert(!game.begin(0) && !game.begin(2) && game.phase == Phase::waiting);
  assert(!game.tap(2) && !game.turn(1) && !game.vote(0, true) && !game.skip());
  assert(game.begin(3) && game.phase == Phase::asking && game.players == 3);
}

void the_answering_closes_when_everyone_has_answered() {
  Game game;
  game.begin(4);
  assert(game.vote(0, true) && game.vote(1, false) && game.vote(2, true));
  assert(game.phase == Phase::asking && game.in() == 3);
  assert(game.has_answered(0) && !game.has_answered(3));
  assert(game.vote(3, false) && game.phase == Phase::guessing);
  assert(game.answered == 4 && game.yeses == 2 && game.in() == 4);
  assert(!game.vote(0, false));  // Too late to change it.
}

void an_answer_can_be_changed_while_the_question_is_out() {
  Game game;
  game.begin(3);
  game.vote(0, true);
  assert(game.answer_of(0) == 1 && game.answer_of(1) == -1);
  game.vote(0, false);
  assert(game.in() == 1 && game.answer_of(0) == 0);
  game.vote(1, false);
  game.vote(2, false);
  assert(game.yeses == 0);
  // Once the answering has closed, nobody's answer is to be had.
  assert(game.answer_of(0) == -1 && game.answer_of(1) == -1 && !game.has_answered(0));
}

void only_those_at_the_table_when_it_began_answer() {
  Game game;
  game.begin(3);
  assert(!game.vote(3, true) && !game.vote(-1, true) && !game.has_answered(7));
  assert(game.in() == 0);
}

void a_tap_closes_the_answering_once_three_have_answered() {
  Game game;
  game.begin(5);
  game.vote(0, true);
  game.vote(4, true);
  assert(!game.can_close() && !game.tap(5) && game.phase == Phase::asking);
  game.vote(2, false);
  assert(game.can_close() && game.tap(5) && game.phase == Phase::guessing);
  assert(game.answered == 3 && game.yeses == 2);
  // The dial goes no higher than those who answered.
  assert(game.turn(9) && game.pointer == 3 && !game.turn(1));
  assert(game.turn(-9) && game.pointer == 0 && !game.turn(-1));
}

void a_skipped_question_keeps_nothing_and_is_not_counted() {
  Game game;
  game.begin(3);
  game.vote(0, true);
  assert(game.skip() && game.phase == Phase::asking && game.in() == 0 && !game.has_answered(0));
  play(game, 0, 0);
  assert(game.asked == 1 && game.yeses == 0);
  assert(!game.skip());  // Only while a question is out.
}

void the_table_scores_for_how_near_it_was() {
  Game game;
  game.begin(6);
  play(game, 4, 4);
  assert(game.points() == bullseye && game.score == bullseye);
  game.tap(6);
  play(game, 0, 1);
  assert(game.points() == one_out && game.score == bullseye + one_out);
  game.tap(6);
  play(game, 6, 3);
  assert(game.points() == 0 && game.score == bullseye + one_out);
}

void a_round_is_eight_questions_and_then_another_begins() {
  Game game;
  game.begin(3);
  for (int question = 0; question < questions; ++question) {
    play(game, 1, 1);
    assert(game.tap(3));
    assert(game.phase == (question + 1 < questions ? Phase::asking : Phase::summary));
  }
  assert(game.score == game.most() && game.asked == questions);
  // Someone has sat down since: they are in the next round.
  assert(game.tap(4) && game.phase == Phase::asking && game.players == 4 && game.score == 0);
  // And with too few left, nothing begins.
  play(game, 0, 0);
  game.asked = questions;
  game.tap(4);
  assert(game.phase == Phase::summary && game.tap(2) && game.phase == Phase::waiting);
}

}  // namespace

int main() {
  it_takes_three();
  the_answering_closes_when_everyone_has_answered();
  an_answer_can_be_changed_while_the_question_is_out();
  only_those_at_the_table_when_it_began_answer();
  a_tap_closes_the_answering_once_three_have_answered();
  a_skipped_question_keeps_nothing_and_is_not_counted();
  the_table_scores_for_how_near_it_was();
  a_round_is_eight_questions_and_then_another_begins();
}
