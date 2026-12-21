// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Pub Quiz (game.h). Prints nothing and exits 0 when it passes.
#undef NDEBUG
#include <cassert>
#include "game.h"

using namespace pubquiz;

namespace {

// A game for this many teams, with the knob taken by the first, its category picked and its
// first question read out: the answer is "The Beatles".
Game huddling(int teams) {
  Game game;
  for (int team = 0; team < teams; ++team) assert(game.join() == team);
  assert(game.start() && game.phase() == Phase::passing && game.quizmaster() == 0);
  assert(game.taken() && game.phase() == Phase::picking && !game.due());
  assert(game.pick() && game.due() && game.ask("The Beatles") && game.phase() == Phase::reading);
  assert(game.asked() == 1 && game.number() == 1 && !game.answer(1, "Beatles"));  // Not before it is read out.
  assert(game.read(1000) && game.phase() == Phase::huddle && game.ends_at() == 1000 + huddle_ms);
  return game;
}

// The rest of a question that nobody answers, and on from its answer.
void unanswered(Game &game, int64_t now) {
  assert(game.read(now) && game.tick(now + huddle_ms) && game.phase() == Phase::clue);
  assert(game.tick(now + huddle_ms + clue_ms) && game.phase() == Phase::reveal && game.next());
}

void an_answer_is_compared_by_its_letters() {
  assert(plain("The Beatles") == "beatles" && same("the beatles", "BEATLES!") && same("Beatles, The", "Beatles the"));
  assert(same("Gavin & Stacey", "gavin and stacey") && same("A star", "star") && same("An owl", "owl"));
  assert(same("Pel\xC3\xA9", "pele") && same("BRONT\xC3\x8B", "bronte") && same("O\xE2\x80\x99""Brien", "O'Brien") && same("O'Brien", "obrien"));
  assert(same("20p", "20 P") && !same("20p", "50p"));
  // One slip in the spelling is still the answer, but not in a short one or a number.
  assert(same("Micheal Jackson", "Michael Jackson") && same("Hummingbird", "Hummingbirds") && same("Shakespere", "Shakespeare"));
  assert(same("Einstien", "Einstein") && same("Mozzart", "Mozart") && same("Dickons", "Dickens"));
  assert(!same("Iran", "Iraq") && !same("1966", "1976") && !same("Apollo 11", "Apollo 13") && !same("Austria", "Australia"));
  assert(!same("Micheal Jakson", "Michael Jackson") && !same("Paris", "London"));
  // An article alone is the whole answer, and nothing written is nothing.
  assert(plain("A") == "a" && plain("The") == "the" && plain(" ?! ").empty() && plain("").empty());

  // An answer is cut to its length between characters.
  assert(cut(std::string(60, 'x')).size() == longest && cut("short") == "short");
  std::string accents;
  for (int letter = 0; letter < 50; ++letter) accents += "\xC3\xA9";
  assert(cut(accents).size() == longest * 2);
}

void a_game_takes_two_teams_and_a_length_the_rules_allow() {
  Game game;
  assert(game.length() == 1 && !game.start());
  game.join();
  assert(!game.start() && game.teams() == 1);
  game.join(), game.join();
  // A phone that is nobody's team sits out, which leaves too few.
  assert(game.sit(2, true) && game.teams() == 2 && !game.plays(2) && game.sit(1, true) && !game.start());
  assert(game.sit(1, false) && !game.sit(5, true));
  assert(!game.choose(4) && game.choose(3) && game.rounds() == 6);
  assert(!game.taken() && !game.pick() && !game.ask("Bamboo") && !game.end());
  assert(game.start() && !game.start() && !game.choose(1) && !game.sit(2, false));
}

void a_right_answer_unaided_is_two_points_and_after_the_clue_one() {
  Game game = huddling(4);
  // Nothing written is no answer, and an answer is given once.
  assert(!game.answer(1, "  ") && !game.answer(4, "Beatles") && !game.stick(1));
  assert(game.answer(0, "the beatles") && game.answer(1, "The Rolling Stones") && !game.answer(1, "Beatles"));
  assert(game.settled(0) && game.awaited(2) && !game.all_settled() && !game.tick(1000 + huddle_ms - 1));
  assert(game.tick(1000 + huddle_ms) && game.phase() == Phase::clue && game.ends_at() == 1000 + huddle_ms + clue_ms);

  // After the clue every team but the quizmaster's may answer again, or stick.
  assert(!game.may_again(0) && !game.answer(0, "Beatles") && !game.stick(0) && !game.awaited(0));
  assert(game.answer(1, "Beatles") && game.stick(2) && !game.stick(2) && !game.all_settled());
  assert(game.answer(3, "the BEATLES") && game.all_settled() && game.close(5000));
  // The wrong first answer is the quizmaster's to rule on, though the second was right.
  assert(game.phase() == Phase::marking && game.pending().seat == 1 && !game.pending().second && game.mark(false) && game.phase() == Phase::reveal);
  assert(game.gained(0) == unaided && game.gained(1) == clued && game.gained(2) == 0 && game.gained(3) == clued);
  assert(game.points(0) == 2 && game.points(1) == 1 && game.first_mark(2) == Mark::blank && game.second_mark(1) == Mark::right);
}

void with_two_teams_the_one_with_the_knob_only_asks() {
  Game game = huddling(2);
  assert(!game.answers(0) && game.answers(1) && !game.awaited(0) && !game.answer(0, "Beatles"));
  // The other team's answer is all the time waits for, before the clue and after it.
  assert(game.answer(1, "The Rolling Stones") && game.all_settled() && game.close(2000) && game.phase() == Phase::clue);
  assert(game.answer(1, "Beatles") && game.all_settled() && game.close(3000) && game.mark(false) && game.phase() == Phase::reveal);
  assert(game.gained(0) == 0 && game.gained(1) == clued);
  // With three it answers, as ever.
  assert(huddling(3).answers(0));
}

void the_clue_is_passed_over_when_nobody_could_gain_by_it() {
  Game game = huddling(3);
  // The quizmaster's team is wrong, and the others, who could have answered again, are right.
  assert(game.answer(0, "Oasis") && game.answer(1, "Beatles") && game.answer(2, "The Beatles") && game.all_settled());
  assert(game.close(2000) && game.phase() == Phase::marking);
  assert(game.pending().seat == 0 && !game.pending().second && game.mark(false) && game.phase() == Phase::reveal);
  assert(game.points(0) == 0 && game.points(1) == 2 && game.points(2) == 2);
}

void the_quizmaster_rules_on_what_is_not_plainly_right() {
  Game game = huddling(3);
  assert(game.pending().seat == nobody && !game.mark(true));
  assert(game.answer(0, "Beetels") && game.answer(1, "The Fab Four") && game.tick(1000 + huddle_ms) && game.phase() == Phase::clue);
  // A first answer sent again is no second answer. A new one is.
  assert(game.answer(1, "the fab four!") && game.answer(2, "Beetlz") && game.close(9000) && game.phase() == Phase::marking);

  // In seat order: each team's first answer, and its second only if the first was not right.
  assert(game.pending().seat == 0 && !game.pending().second && game.mark(true));
  assert(game.pending().seat == 1 && !game.pending().second && game.mark(false) && game.second_mark(1) == Mark::blank);
  assert(game.pending().seat == 2 && game.pending().second && game.phase() == Phase::marking && game.mark(true));
  assert(game.phase() == Phase::reveal && game.points(0) == unaided && game.points(1) == 0 && game.points(2) == clued);
  assert(game.first_mark(0) == Mark::right && game.first_mark(1) == Mark::wrong && game.second_mark(2) == Mark::right);
}

void the_knob_goes_round_the_teams_and_a_rematch_carries_on_round() {
  Game game;
  for (int seat = 0; seat < 4; ++seat) game.join();
  assert(game.sit(1, true) && game.choose(2) && game.rounds() == 6 && game.start() && game.quizmaster() == 0);

  const int order[] = {0, 2, 3, 0, 2, 3};
  int64_t now = 0;
  for (int round = 0; round < 6; ++round) {
    assert(game.phase() == Phase::passing && game.quizmaster() == order[round] && game.round() == round && game.taken() && game.pick());
    for (int question = 1; question <= round_size; ++question) {
      assert(game.due() && !game.next() && game.ask("Bamboo") && game.number() == question && !game.end());
      unanswered(game, now += 1000000);
    }
  }
  assert(game.phase() == Phase::finished && game.asked() == 18 && !game.next() && !game.end());

  // Someone who sat down part way is nobody's team until they say so, between games. The
  // rematch's first quizmaster is the next team round from the last.
  assert(game.join() == 4 && !game.plays(4) && game.sit(4, false) && game.sit(0, true));
  assert(game.again() && game.phase() == Phase::passing && game.quizmaster() == 4 && game.rounds() == 6 && game.asked() == 0 && game.points(2) == 0);
}

void a_game_may_be_ended_between_questions() {
  Game game = huddling(2);
  assert(!game.end() && game.answer(1, "Beatles") && game.close(2000) && game.phase() == Phase::reveal);
  assert(game.end() && game.phase() == Phase::finished && game.points(0) == 0 && game.points(1) == 2);
  // With too few teams there is no rematch.
  assert(game.sit(1, true) && !game.again() && game.sit(1, false) && game.again() && game.quizmaster() == 1);
  assert(!game.end());  // Not before a question has been asked.
}

}  // namespace

int main() {
  an_answer_is_compared_by_its_letters();
  a_game_takes_two_teams_and_a_length_the_rules_allow();
  with_two_teams_the_one_with_the_knob_only_asks();
  a_right_answer_unaided_is_two_points_and_after_the_clue_one();
  the_clue_is_passed_over_when_nobody_could_gain_by_it();
  the_quizmaster_rules_on_what_is_not_plainly_right();
  the_knob_goes_round_the_teams_and_a_rematch_carries_on_round();
  a_game_may_be_ended_between_questions();
}
