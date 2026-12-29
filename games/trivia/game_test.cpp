// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Trivia (game.h). Prints nothing and exits 0 when it passes.
#undef NDEBUG
#include <cassert>
#include "game.h"

using namespace trivia;

namespace {

// A question is asked, and its Get Ready goes by: nobody can answer until it has.
bool asked(Game &game, int answers, int right, int64_t now) {
  if (!game.ask(answers, right, now)) return false;
  assert(game.phase() == Phase::ready && !game.answer(0, 0) && !game.close(now));
  assert(!game.tick(now + ready_ms - 1, false) && game.tick(now + ready_ms, false) && game.phase() == Phase::asking);
  return true;
}

// A game of ten for this many, with its first round picked and its first question asked: it
// has four answers and the second is right.
Game asking(int players) {
  Game game;
  for (int player = 0; player < players; ++player) assert(game.join() == player);
  assert(game.choose(10) && game.start() && game.phase() == Phase::picking && game.picker() == 0);
  assert(!game.due() && game.pick() && game.due() && asked(game, 4, 1, 1000));
  assert(game.asked() == 1 && game.asked_at() == 1000 + ready_ms && game.ends_at() == 1000 + ready_ms + answer_ms);
  return game;
}

void a_game_is_of_a_length_the_rules_allow() {
  Game game;
  assert(game.length() == 20);
  game.join();
  assert(!game.choose(15) && game.choose(40) && game.length() == 40);
  assert(!game.pick() && !game.ask(4, 0, 0));  // Not before it has started.
  assert(game.start() && !game.start() && !game.choose(10));
}

void a_right_answer_is_a_point_and_an_answer_is_given_once() {
  Game game = asking(3);
  assert(!game.answer(0, 4) && !game.answer(0, -1) && !game.answer(3, 1) && !game.answer(-2, 1));
  assert(game.answer(0, 1) && !game.answer(0, 2) && game.answer(0) == 1);  // It can't be changed.
  assert(game.answer(1, 0) && !game.answered(2));

  // The clock closes it, and not before its time.
  assert(!game.tick(1000 + ready_ms + answer_ms - 1, false) && game.phase() == Phase::asking);
  assert(game.tick(1000 + ready_ms + answer_ms, false) && game.phase() == Phase::reveal);
  assert(game.points(0) == 1 && game.points(1) == 0 && game.points(2) == 0);
  assert(!game.answer(2, 1) && !game.close(0));  // Too late.
}

void whoever_holds_the_knob_is_in_from_their_first_answer() {
  Game game = asking(2);
  assert(!game.holder_plays() && game.answer(on_knob, 1) && game.holder_plays());
  assert(game.close(5000) && game.points(on_knob) == 1 && game.ends_at() == 5000 + reveal_ms);
}

void the_dial_may_change_its_answer_and_the_last_is_the_one_that_counts() {
  Game game = asking(2);
  assert(game.answer(on_knob, 0) && !game.answer(on_knob, 0) && game.answer(on_knob, 1));  // The same again is nothing.
  assert(game.close(6000) && game.points(on_knob) == 1 && !game.answer(on_knob, 0));
}

void the_pick_goes_round_the_table_and_the_game_ends_at_its_length() {
  Game game = asking(2);
  int64_t now = 1000;
  for (int question = 1; question <= 10; ++question) {
    assert(game.asked() == question && game.answer(question % 2, 1));
    assert(game.close(now) && !game.tick(now + reveal_ms - 1, false) && game.tick(now += reveal_ms, false));
    if (question == 10) break;
    if (question % round_size == 0) {
      // A round is over: the next person picks, and then its first question is due.
      assert(game.phase() == Phase::picking && game.picker() == 1 && !game.due() && !game.ask(4, 1, now));
      assert(game.pick());
    }
    assert(game.due() && !game.ask(1, 0, now) && !game.ask(4, 4, now) && asked(game, question % 2 ? 2 : 4, 1, now));
  }
  assert(game.phase() == Phase::finished && game.points(0) == 5 && game.points(1) == 5);
  assert(game.again() && game.phase() == Phase::lobby && game.length() == 10 && game.start() && game.points(0) == 0);
}

void a_break_comes_after_the_question_and_never_after_the_last() {
  Game game = asking(2);
  assert(game.close(0) && game.tick(reveal_ms, true) && game.phase() == Phase::resting && !game.due());
  assert(!game.tick(reveal_ms * 9, true));  // It waits for as long as it takes.
  assert(game.carry_on() && game.due() && !game.carry_on() && asked(game, 2, 0, 0));

  // After a round's last question the break comes before the pick, and after the game's
  // last there is none.
  for (int question = 2; question < 5; ++question) assert(game.close(0) && game.tick(reveal_ms, false) && asked(game, 4, 0, 0));
  assert(game.close(0) && game.tick(reveal_ms, true) && game.carry_on() && game.phase() == Phase::picking && game.picker() == 1);
  assert(game.pick());
  for (int question = 6; question <= 10; ++question) assert(asked(game, 4, 0, 0) && game.close(0) && game.tick(reveal_ms, question == 10));
  assert(game.phase() == Phase::finished);
}

void someone_who_sits_down_late_plays_from_there() {
  Game game = asking(2);
  assert(game.join() == 2 && game.watching(2) && !game.answer(2, 1));
  assert(game.close(0) && game.points(2) == 0 && game.tick(reveal_ms, false));
  assert(asked(game, 4, 1, 0) && !game.watching(2) && game.answer(2, 1));
  assert(game.close(0) && game.points(2) == 1);
}

}  // namespace

int main() {
  a_game_is_of_a_length_the_rules_allow();
  a_right_answer_is_a_point_and_an_answer_is_given_once();
  whoever_holds_the_knob_is_in_from_their_first_answer();
  the_dial_may_change_its_answer_and_the_last_is_the_one_that_counts();
  the_pick_goes_round_the_table_and_the_game_ends_at_its_length();
  a_break_comes_after_the_question_and_never_after_the_last();
  someone_who_sits_down_late_plays_from_there();
}
