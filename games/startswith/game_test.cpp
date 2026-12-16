// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Starts With… (game.h). Prints nothing and exits 0 when it passes.
#undef NDEBUG
#include <cassert>
#include <set>
#include "game.h"

using namespace startswith;

namespace {

// A game with this many players, writing its first round.
Game writing(int players) {
  Game game;
  for (int player = 0; player < players; ++player) assert(game.join() == player);
  assert(game.start() && game.spin(0, 0) && game.phase() == Phase::countdown);
  game.tick(countdown_ms);
  assert(game.phase() == Phase::writing && game.round() == 1);
  return game;
}

Mark mark(const Game &game, int player, int question = 0) { return game.players()[player].marks[question]; }

// Marks whatever is left of the round, with nothing doubted.
void mark_the_rest(Game &game) {
  while (game.phase() == Phase::marking) assert(game.next());
  assert(game.phase() == Phase::marked);
}

void a_round_is_spun_written_and_marked() {
  Game game;
  assert(!game.start());  // Nobody to play.
  game.join();
  assert(!game.start() && !game.can_start());  // Nobody to differ from.
  game.join(), game.join();
  assert(!game.spin(0, 0));  // Not before the game has started.
  assert(game.start() && !game.start());

  assert(game.spinner() == 0 && game.spin(1000, 0) && !game.spin(1000, 0) && game.spinner() == 0);
  assert(game.letter() == 'A' && game.go_at() == 1000 + countdown_ms && game.ends_at() == game.go_at() + writing_ms);
  assert(!game.answer(0, 0, "Ant"));  // Not before the off.
  game.tick(game.go_at() - 1);
  assert(game.phase() == Phase::countdown);
  game.tick(game.go_at());
  assert(game.phase() == Phase::writing);

  assert(game.answer(0, 0, "Adam") && game.answer(1, 0, "Alan") && game.answer(2, 0, "Abel"));
  assert(game.filled(0) == 1 && game.filled() == 3);
  game.tick(game.ends_at() - 1);
  assert(game.phase() == Phase::writing);
  game.tick(game.ends_at());
  assert(game.phase() == Phase::marking && game.question() == 0);
  assert(!game.answer(0, 1, "Too late") && game.filled() == 3);

  // Everyone's answer stands unless someone doubts it, and nothing is doubted.
  assert(game.mark(0) == Mark::valid && game.mark(1) == Mark::valid && game.mark(2) == Mark::valid && !game.dispute() && !game.rule(true));

  // A question counts once it has been seen and passed. Nobody answered the rest, so they
  // are passed over and the round is marked.
  assert(game.points(0) == 0);
  assert(game.next() && game.points(0) == 1 && game.points(1) == 1 && game.points(2) == 1);
  assert(game.phase() == Phase::marked && mark(game, 0) == Mark::valid && mark(game, 0, 1) == Mark::nothing);

  // The points are kept, and the next spin is the next player's.
  assert(game.next() && game.phase() == Phase::spin && game.points(0) == 1 && game.spinner() == 1);
  assert(game.spin(0, 0) && game.round() == 2 && game.filled() == 0 && game.points(0) == 1);
}

void a_round_everyone_has_finished_ends_early() {
  Game game;
  game.join(), game.join();
  assert(game.start() && game.spin(0, 0));
  game.tick(game.go_at());
  const int64_t whole = game.ends_at(), start = game.go_at();
  const int boxes = game.length().questions;

  // Every box but one is filled, and the round has its whole time.
  for (int player = 0; player < 2; ++player)
    for (int question = 0; question < boxes; ++question)
      if (player + question > 0) assert(game.answer(player, question, "Apple"));
  game.settle(start + 1000);
  assert(!game.all_done() && game.ends_at() == whole);

  // The last box is filled, and each change after it starts the wait again.
  assert(game.answer(0, 0, "A"));
  game.settle(start + 2000);
  assert(game.all_done() && game.ends_at() == start + 2000 + all_done_ms);
  assert(game.answer(0, 0, "Ant"));
  game.settle(start + 3000);
  assert(game.ends_at() == start + 3000 + all_done_ms);

  // A box emptied gives the time back, and filling it near the end never adds any.
  assert(game.answer(0, 0, ""));
  game.settle(start + 4000);
  assert(!game.all_done() && game.ends_at() == whole);
  assert(game.answer(0, 0, "Ant"));
  game.settle(whole - 1000);
  assert(game.ends_at() == whole);

  game.tick(whole);
  assert(game.phase() == Phase::marking && !game.all_done());
}

void a_letter_never_comes_twice() {
  Game game(10);
  game.join(), game.join();
  game.start();

  std::set<char> had;
  for (int round = 1; round <= long_game.rounds; ++round) {
    assert(game.spin(0, 4000000000u - static_cast<uint32_t>(round) * 7919));
    assert(letters.find(game.letter()) != std::string_view::npos && had.insert(game.letter()).second);
    // The sets of questions follow on from the one the game was given, and go round.
    assert(game.set() == (10 + round - 1) % sets);

    game.tick(game.ends_at());
    mark_the_rest(game);
    assert(game.next());
    assert(game.phase() == (round == long_game.rounds ? Phase::finished : Phase::spin));
  }
  assert(!game.spin(0, 0) && !game.next() && !game.finish() && game.join() == nobody);
}

void a_short_game_has_fewer_rounds_of_fewer_questions() {
  Game game;
  game.join(), game.join();
  assert(game.length().rounds == 12 && game.length().questions == 18);
  assert(game.choose(short_game) && game.start() && !game.choose(long_game));

  for (int round = 1; round <= 8; ++round) {
    assert(game.spin(0, 0));
    game.tick(game.go_at());
    // Twelve boxes and no more, and the marking stops at the twelfth.
    assert(game.answer(0, 11, "Ant") && !game.answer(0, 12, "Ant"));
    game.tick(game.ends_at());
    mark_the_rest(game);
    assert(game.question() == 11 && game.points(0) == round && game.next());
  }
  assert(game.phase() == Phase::finished && game.points(0) == 8);
}

void an_answer_is_tidied_and_hinted_at() {
  assert(tidy("  Mongoose  ") == "Mongoose" && tidy("   ").empty() && tidy("").empty());
  // 39 letters and a two-byte one: the cut comes before it, not through it.
  const std::string cut = tidy(std::string(39, 'm') + "\xC3\xA9" "tail");
  assert(cut == std::string(39, 'm'));

  assert(plain("St. John's Wood") == plain("st johns wood") && plain("Tom") != plain("Thomas"));

  assert(starts_with("mango", 'M') && starts_with("Mango", 'm') && !starts_with("apple", 'M') && !starts_with("", 'M'));
  assert(starts_with("a mango", 'M') && starts_with("An  owl", 'O') && starts_with("The Mikado", 'M'));
  assert(starts_with("A Christmas Carol", 'A') && starts_with("A Christmas Carol", 'C'));
  assert(!starts_with("the", 'M') && !starts_with("anteater", 'T'));

  Game game = writing(2);  // The letter is A.
  assert(!game.answer(2, 0, "Ant") && !game.answer(0, most_questions, "Ant") && !game.answer(0, -1, "Ant"));
  assert(game.answer(0, 0, " Ant ") && game.players()[0].answers[0] == "Ant" && !game.off_letter(0, 0));
  assert(game.answer(0, 1, "Bee") && game.off_letter(0, 1) && !game.off_letter(0, 2));
  // A box may be emptied again.
  assert(game.answer(0, 1, "  ") && game.filled(0) == 1 && !game.off_letter(0, 1));
}

void the_same_answer_scores_nobody() {
  Game game = writing(4);
  game.answer(0, 0, "Thomas"), game.answer(1, 0, "Tom"), game.answer(2, 0, "Danny"), game.answer(3, 0, "Dan");
  assert(!game.claim(0, 1));  // Not while writing.
  assert(game.stop() && !game.stop());

  // Thomas says it is the same name as Tom, and the table agrees. Nobody says it of
  // themselves, of someone who is not there, or twice while it waits.
  assert(!game.claim(0, 0) && !game.claim(0, 4) && game.claim(0, 1) && !game.claim(0, 1));
  assert(game.dispute()->same && game.dispute()->by == 0 && game.dispute()->about == 1);
  assert(!game.next());  // Not while something waits to be decided.
  assert(game.rule(true) && !game.dispute());
  assert(game.mark(0) == Mark::same && game.mark(1) == Mark::same && !game.claim(1, 0));

  // Dan says the same of Danny, and the table will not have it.
  assert(game.claim(3, 2) && game.rule(false));
  assert(game.mark(2) == Mark::valid && game.mark(3) == Mark::valid);

  assert(game.next() && game.phase() == Phase::marked);
  assert(game.points(0) == 0 && game.points(1) == 0 && game.points(2) == 1 && game.points(3) == 1);
}

void an_exact_match_is_paired_at_once() {
  Game game = writing(3);
  game.answer(0, 0, "New York"), game.answer(1, 0, "Nantes"), game.answer(2, 0, "new-york");
  game.stop();

  // Nobody has to own up: the knob knows.
  assert(game.mark(0) == Mark::same && game.mark(2) == Mark::same && game.mark(1) == Mark::valid);
  assert(game.groups() == (std::vector<int>{0, 1, 0}));
  assert(game.next() && game.points(0) == 0 && game.points(1) == 1 && game.points(2) == 0);
}

void an_answer_not_allowed_costs_nobody_else() {
  Game game = writing(3);
  game.answer(0, 0, "Xylophone"), game.answer(1, 0, "Xylophone"), game.answer(2, 0, "Ant");
  game.stop();

  // One of the two is doubted and refused, and the other, being the same, goes with it.
  assert(!game.challenge(0, 3) && game.challenge(2, 1) && !game.challenge(0, 1) && game.rule(false));
  assert(game.mark(0) == Mark::invalid && game.mark(1) == Mark::invalid && game.mark(2) == Mark::valid);

  // A decision is put right by raising it again.
  assert(game.challenge(1, 1) && game.rule(true) && game.mark(0) == Mark::same);
  assert(game.challenge(2, 0) && game.rule(false));
  assert(game.next() && game.points(0) == 0 && game.points(1) == 0 && game.points(2) == 1);
}

void what_is_doubted_is_decided_in_turn_and_empty_boxes_are_not() {
  Game game = writing(3);
  game.answer(0, 0, "Ant"), game.answer(2, 0, "Asp"), game.answer(0, 2, "Cat");
  game.stop();

  // An empty box can't be doubted. Two things are raised, and decided in the order they came.
  assert(game.mark(1) == Mark::nothing && !game.challenge(0, 1) && !game.claim(1, 0));
  assert(game.challenge(2, 0) && game.claim(2, 0));
  assert(!game.dispute()->same && game.rule(true) && game.dispute()->same && game.rule(true) && !game.dispute());

  // Nobody answered the second question, so the third follows the first, with nothing
  // carried over from it.
  assert(game.next() && game.phase() == Phase::marking && game.question() == 2);
  assert(mark(game, 0) == Mark::same && mark(game, 0, 1) == Mark::nothing && game.mark(0) == Mark::valid);
}

void a_side_scores_the_average_of_its_members() {
  Game game = writing(5);
  assert(!game.side(5, 1) && !game.side(0, -1));
  // A side of three and a side of two.
  assert(game.side(0, 1) && game.side(1, 1) && game.side(2, 1) && game.side(3, 2) && game.side(4, 2));

  // Players 0 and 3 answer two questions, player 1 one, and the others none.
  game.answer(0, 0, "Ant"), game.answer(0, 1, "Bee"), game.answer(1, 0, "Asp");
  game.answer(3, 0, "Ape"), game.answer(3, 1, "Bat");
  game.stop();
  mark_the_rest(game);

  assert(game.points(0) == 2 && game.points(1) == 1 && game.points(2) == 0 && game.points(3) == 2 && game.points(4) == 0);
  // Three points among three is 1.0, and two among two is 1.0: the bigger side is no better off.
  assert(game.side_tenths(1) == 10 && game.side_tenths(2) == 10 && game.side_tenths(3) == 0);

  // Moved to the other side, a player takes their points with them: 1 of 2 is 0.5, 4 of 3 is 1.3.
  assert(game.side(0, 2) && game.side_tenths(1) == 5 && game.side_tenths(2) == 13);
}

void a_game_finished_part_way_keeps_what_was_marked() {
  Game game = writing(2);
  game.answer(0, 0, "Ant"), game.answer(1, 0, "Asp"), game.answer(0, 1, "Bee"), game.answer(1, 1, "Bat"), game.answer(0, 2, "Cat");
  game.stop();

  // The first question is passed, and the second is showing with nothing doubted, so it
  // counts too.
  assert(game.next() && game.question() == 1);
  Game sooner = game;
  assert(game.finish() && game.phase() == Phase::finished && game.points(0) == 2 && game.points(1) == 2);

  // Finished with something about it still to decide, it doesn't count.
  assert(sooner.challenge(0, 1) && sooner.finish() && sooner.points(0) == 1 && sooner.points(1) == 1);

  // And finished while writing, there is nothing to count.
  Game early = writing(2);
  early.answer(0, 0, "Ant");
  assert(early.finish() && early.points(0) == 0);
}

void someone_may_sit_down_part_way() {
  Game game = writing(2);
  game.answer(0, 0, "Ant"), game.answer(1, 0, "Asp");

  // During the writing they answer as anyone does.
  assert(game.join() == 2 && game.answer(2, 0, "Ape"));
  game.stop();

  // During the marking they have no answers, for this question or the rest.
  assert(game.join() == 3 && game.mark(3) == Mark::nothing && mark(game, 3, 5) == Mark::nothing);
  mark_the_rest(game);
  assert(game.points(2) == 1 && game.points(3) == 0);

  // And they write the next round with everyone.
  assert(game.next() && game.spin(0, 0));
  game.tick(game.go_at());
  assert(game.answer(3, 0, "Bat"));
}

}  // namespace

int main() {
  a_round_is_spun_written_and_marked();
  a_round_everyone_has_finished_ends_early();
  a_letter_never_comes_twice();
  a_short_game_has_fewer_rounds_of_fewer_questions();
  an_answer_is_tidied_and_hinted_at();
  the_same_answer_scores_nobody();
  an_exact_match_is_paired_at_once();
  an_answer_not_allowed_costs_nobody_else();
  what_is_doubted_is_decided_in_turn_and_empty_boxes_are_not();
  a_side_scores_the_average_of_its_members();
  a_game_finished_part_way_keeps_what_was_marked();
  someone_may_sit_down_part_way();
}
