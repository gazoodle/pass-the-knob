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

// A time long after any wait is over.
constexpr int64_t later = int64_t{1} << 40;

// Marks whatever is left of the round, with nothing doubted and each question's wait over.
void mark_the_rest(Game &game) {
  for (int64_t at = later; game.phase() == Phase::marking; at += review_ms) assert(game.next(at));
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
  assert(game.mark(0) == Mark::valid && game.mark(1) == Mark::valid && game.mark(2) == Mark::valid && !game.dispute());

  // A question counts once it has been seen and passed, which the knob may do only once there
  // has been time to read it. Nobody answered the rest, so they are passed over and the round
  // is marked.
  assert(game.points(0) == 0 && game.review_ends() == game.ends_at() + review_ms && !game.next(game.review_ends() - 1));
  assert(game.next(game.review_ends()) && game.points(0) == 1 && game.points(1) == 1 && game.points(2) == 1);
  assert(game.phase() == Phase::marked && mark(game, 0) == Mark::valid && mark(game, 0, 1) == Mark::nothing);

  // The points are kept, and the next spin is the next player's.
  assert(game.next(later) && game.phase() == Phase::spin && game.points(0) == 1 && game.spinner() == 1);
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
    assert(game.next(later));
    assert(game.phase() == (round == long_game.rounds ? Phase::finished : Phase::spin));
  }
  assert(!game.spin(0, 0) && !game.next(later) && !game.finish() && game.join() == nobody);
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
    assert(game.question() == 11 && game.points(0) == round && game.next(later));
  }
  assert(game.phase() == Phase::finished && game.points(0) == 8);
}

// Two answers one slip apart are put to the table by the game, and a vote decides.
void a_slip_apart_is_put_to_the_table() {
  Game game = writing(4);
  assert(game.answer(0, 0, "Giraffe") && game.answer(1, 0, "girafe") && game.answer(2, 0, "Gorilla") && game.answer(3, 0, "The Giraffe"));
  assert(game.stop(0));

  // Players 0 and 3 are the same already, so the table is asked once, and not by anyone.
  const Dispute *asked = game.dispute();
  assert(asked && asked->same && asked->spotted && asked->by == 1 && asked->about == 0 && game.queued() == 0);
  assert(game.mark(1) == Mark::valid && !game.next(0));

  assert(game.vote(2, true, 0) && game.vote(3, true, 0) && !game.dispute());
  assert(game.mark(0) == Mark::same && game.mark(1) == Mark::same && game.mark(3) == Mark::same && game.mark(2) == Mark::valid);
}

void an_answer_is_tidied_and_hinted_at() {
  assert(tidy("  Mongoose  ") == "Mongoose" && tidy("   ").empty() && tidy("").empty());
  // 39 letters and a two-byte one: the cut comes before it, not through it.
  const std::string cut = tidy(std::string(39, 'm') + "\xC3\xA9" "tail");
  assert(cut == std::string(39, 'm'));

  assert(plain("St. John's Wood") == plain("st johns wood") && plain("Tom") != plain("Thomas"));
  // An iPhone's curly apostrophe, an accent and a leading "the" keep no two answers apart.
  assert(plain("O\xE2\x80\x99" "Brien") == plain("O'Brien") && plain("O'Brien") == plain("obrien"));
  assert(plain("Caf\xC3\xA9") == plain("cafe") && plain("\xC5\x81\xC3\xB3" "d\xC5\xBA") == plain("lodz"));
  assert(plain("The Mouse") == plain("mouse") && plain("A mouse") == plain("Mouse") && plain("The") == "the");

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
  assert(!game.claim(0, 1, 0));  // Not while writing.
  assert(game.stop(0) && !game.stop(0));

  // Thomas says it is the same name as Tom. Nobody says it of themselves, of someone who is
  // not there, or twice while it waits, either way round.
  assert(!game.claim(0, 0, 0) && !game.claim(0, 4, 0) && game.claim(0, 1, 0) && !game.claim(0, 1, 0) && !game.claim(1, 0, 0));
  assert(game.dispute()->same && game.dispute()->by == 0 && game.dispute()->about == 1);
  assert(!game.next(later));  // Not while something waits to be decided.

  // The two it is about don't vote. The others agree, and the vote ends once both have.
  assert(!game.vote(0, true, 0) && !game.vote(1, true, 0) && game.can_vote(2) && game.can_vote(3));
  assert(game.vote(2, true, 0) && game.dispute() && game.tally() == std::pair(1, 0));
  assert(game.vote(3, true, 0) && !game.dispute());
  assert(game.mark(0) == Mark::same && game.mark(1) == Mark::same && !game.claim(1, 0, 0));

  // Dan says the same of Danny, and the table will not have it, which is final.
  assert(game.claim(3, 2, 0) && game.vote(0, false, 0) && game.vote(1, false, 0) && !game.dispute());
  assert(game.mark(2) == Mark::valid && game.mark(3) == Mark::valid && !game.claim(3, 2, 0) && !game.claim(2, 3, 0));

  assert(game.next(later) && game.phase() == Phase::marked);
  assert(game.points(0) == 0 && game.points(1) == 0 && game.points(2) == 1 && game.points(3) == 1);
}

void an_exact_match_is_paired_at_once() {
  Game game = writing(3);
  game.answer(0, 0, "New York"), game.answer(1, 0, "Nantes"), game.answer(2, 0, "new-york");
  game.stop(0);

  // Nobody has to own up: the knob knows.
  assert(game.mark(0) == Mark::same && game.mark(2) == Mark::same && game.mark(1) == Mark::valid);
  assert(game.groups() == (std::vector<int>{0, 1, 0}));
  assert(game.next(later) && game.points(0) == 0 && game.points(1) == 1 && game.points(2) == 0);
}

void an_answer_not_allowed_costs_nobody_else() {
  Game game = writing(3);
  game.answer(0, 0, "Xylophone"), game.answer(1, 0, "Xylophone"), game.answer(2, 0, "Ant");
  game.stop(0);

  // One of the two is doubted. Whoever doubted it has voted against it, and the vote waits
  // for the other who may vote. Nothing else about it is raised meanwhile.
  assert(!game.challenge(0, 3, 0) && !game.challenge(1, 1, 0) && game.challenge(2, 1, 0) && !game.challenge(0, 1, 0));
  assert(game.tally() == std::pair(0, 1) && !game.vote(1, true, 0));
  // It is refused, and the other, being the same, goes with it. A vote is final: neither
  // can be doubted again, nor said to be the same as another.
  assert(game.vote(0, false, 0) && !game.dispute());
  assert(game.mark(0) == Mark::invalid && game.mark(1) == Mark::invalid && game.mark(2) == Mark::valid);
  assert(!game.challenge(2, 1, 0) && !game.challenge(2, 0, 0) && !game.claim(2, 0, 0) && !game.claim(0, 2, 0));
  assert(game.next(later) && game.points(0) == 0 && game.points(1) == 0 && game.points(2) == 1);
}

void a_tied_vote_or_one_nobody_finishes_leaves_the_answer_standing() {
  Game game = writing(4);
  game.answer(0, 0, "Ant"), game.answer(1, 0, "Asp"), game.answer(2, 0, "Ape");
  game.stop(1000);
  const int64_t wait = game.review_ends();

  // Rowan doubts Hazel's, one other allows it and the last says nothing. The vote ends at its
  // time, one each, and the answer stands. The wait to read was held while it was open.
  assert(game.challenge(0, 1, 2000) && game.vote(2, true, 3000) && game.dispute());
  assert(!game.tick(2000 + vote_ms - 1) && game.dispute());
  assert(game.tick(2000 + vote_ms) && !game.dispute() && game.mark(1) == Mark::valid && !game.challenge(2, 1, 0));
  assert(game.review_ends() == wait + vote_ms && !game.next(wait + vote_ms - 1));

  // Whoever has no page open is not waited for: here the last, so Rowan's vote ends it.
  assert(game.challenge(1, 2, 30000, {true, true, true, false}) && game.dispute());
  assert(game.vote(0, false, 30000, {true, true, true, false}) && !game.dispute() && game.mark(2) == Mark::invalid);
}

void the_answers_are_read_before_the_knob_goes_on() {
  Game game = writing(3);
  game.answer(0, 0, "Ant"), game.answer(0, 1, "Bee");
  game.stop(1000);

  // The table may not be moved on until the wait is over. When everyone with a page open has
  // said the answers look fine, the next question comes by itself. The third has no page,
  // and is not waited for.
  assert(game.review_ends() == 1000 + review_ms && !game.next(1001) && !game.fine(3, 1001));
  assert(game.fine(0, 1001, {true, true, false}) && game.question() == 0 && game.fine(1, 1001, {true, true, false}));
  assert(game.question() == 1);

  // The next question waits afresh, and is moved on from when its wait is over.
  assert(game.review_ends() == 1001 + review_ms && !game.next(1002) && game.next(1001 + review_ms));

  // What everyone called fine goes on when the vote that held it is decided.
  Game voted = writing(3);
  voted.answer(0, 0, "Ant"), voted.answer(1, 0, "Asp"), voted.answer(0, 1, "Bee");
  voted.stop(0);
  assert(voted.challenge(1, 0, 0) && voted.fine(0, 0) && voted.fine(1, 0) && voted.fine(2, 0) && voted.question() == 0);
  assert(voted.vote(2, true, 0) && voted.question() == 1);
}

void what_is_doubted_is_decided_in_turn_and_empty_boxes_are_not() {
  Game game = writing(3);
  game.answer(0, 0, "Ant"), game.answer(2, 0, "Asp"), game.answer(0, 2, "Cat");
  game.stop(0);

  // An empty box can't be doubted. Two things are raised, and voted on in the order they
  // came: the doubt is tied and stands, and then the second is the same.
  assert(game.mark(1) == Mark::nothing && !game.challenge(0, 1, 0) && !game.claim(1, 0, 0));
  assert(game.challenge(2, 0, 0) && game.claim(2, 0, 0) && game.queued() == 1);
  assert(!game.dispute()->same && game.vote(1, true, 0) && game.dispute()->same && game.queued() == 0);
  assert(game.vote(1, true, 0) && !game.dispute());

  // Nobody answered the second question, so the third follows the first, with nothing
  // carried over from it.
  assert(game.next(later) && game.phase() == Phase::marking && game.question() == 2);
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
  game.stop(0);
  mark_the_rest(game);

  assert(game.points(0) == 2 && game.points(1) == 1 && game.points(2) == 0 && game.points(3) == 2 && game.points(4) == 0);
  // Three points among three is 1.0, and two among two is 1.0: the bigger side is no better off.
  assert(game.side_tenths(1) == 10 && game.side_tenths(2) == 10 && game.side_tenths(3) == 0);

  // Moved to the other side, a player takes their points with them: 1 of 2 is 0.5, 4 of 3 is 1.3.
  assert(game.side(0, 2) && game.side_tenths(1) == 5 && game.side_tenths(2) == 13);
}

void a_game_finished_part_way_keeps_what_was_marked() {
  Game game = writing(3);
  game.answer(0, 0, "Ant"), game.answer(1, 0, "Asp"), game.answer(0, 1, "Bee"), game.answer(1, 1, "Bat"), game.answer(0, 2, "Cat");
  game.stop(0);

  // The first question is passed, and the second is showing with nothing doubted, so it
  // counts too.
  assert(game.next(later) && game.question() == 1);
  Game sooner = game;
  assert(game.finish() && game.phase() == Phase::finished && game.points(0) == 2 && game.points(1) == 2);

  // Finished with something about it still to decide, it doesn't count.
  assert(sooner.challenge(0, 1, later) && sooner.finish() && sooner.points(0) == 1 && sooner.points(1) == 1);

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
  game.stop(0);

  // During the marking they have no answers, for this question or the rest.
  assert(game.join() == 3 && game.mark(3) == Mark::nothing && mark(game, 3, 5) == Mark::nothing);
  mark_the_rest(game);
  assert(game.points(2) == 1 && game.points(3) == 0);

  // And they write the next round with everyone.
  assert(game.next(later) && game.spin(0, 0));
  game.tick(game.go_at());
  assert(game.answer(3, 0, "Bat"));
}

}  // namespace

int main() {
  a_round_is_spun_written_and_marked();
  a_round_everyone_has_finished_ends_early();
  a_letter_never_comes_twice();
  a_short_game_has_fewer_rounds_of_fewer_questions();
  a_slip_apart_is_put_to_the_table();
  an_answer_is_tidied_and_hinted_at();
  the_same_answer_scores_nobody();
  an_exact_match_is_paired_at_once();
  an_answer_not_allowed_costs_nobody_else();
  a_tied_vote_or_one_nobody_finishes_leaves_the_answer_standing();
  the_answers_are_read_before_the_knob_goes_on();
  what_is_doubted_is_decided_in_turn_and_empty_boxes_are_not();
  a_side_scores_the_average_of_its_members();
  a_game_finished_part_way_keeps_what_was_marked();
  someone_may_sit_down_part_way();
}
