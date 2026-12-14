// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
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

// Marks whatever is left of the round, with every answer allowed and nobody owning up.
void mark_the_rest(Game &game) {
  while (game.phase() == Phase::reading || game.phase() == Phase::owning || game.phase() == Phase::summary)
    assert(game.phase() == Phase::reading ? game.verdict(true) : game.next());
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
  assert(game.phase() == Phase::reading && game.question() == 0);
  assert(!game.answer(0, 1, "Too late") && game.filled() == 3);

  // In round 1 the second player reads the first question first, and the turn goes round.
  for (const int reader : {1, 2, 0}) {
    assert(game.reader() == reader && !game.next());
    assert(game.verdict(true) && game.phase() == Phase::owning && !game.verdict(true));
    assert(game.next());
  }
  assert(game.phase() == Phase::summary && game.reader() == nobody);
  assert(mark(game, 0) == Mark::valid && mark(game, 1) == Mark::valid && mark(game, 2) == Mark::valid);

  // A question counts once its marks have been seen and passed.
  assert(game.points(0) == 0);
  assert(game.next() && game.points(0) == 1 && game.points(1) == 1 && game.points(2) == 1);

  // Nobody answered the rest, so each goes straight to its summary.
  for (int question = 1; question < most_questions; ++question)
    assert(game.phase() == Phase::summary && game.question() == question && mark(game, 0, question) == Mark::nothing && game.next());
  assert(game.phase() == Phase::marked);

  // The points are kept, and the next spin is the next player's.
  assert(game.next() && game.phase() == Phase::spin && game.points(0) == 1 && game.spinner() == 1);
  assert(game.spin(0, 0) && game.round() == 2 && game.filled() == 0 && game.points(0) == 1);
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
  assert(game.stop() && !game.stop() && game.reader() == 1);

  // Tom is allowed. Thomas says it is the same name and owns up; nobody else may be made to.
  assert(!game.snap(0, true));  // Not before the table has decided.
  assert(game.verdict(true));
  assert(!game.snap(1, true) && !game.snap(4, true) && !game.snap(0, false));
  assert(game.snap(0, true) && !game.snap(0, true) && mark(game, 0) == Mark::same);
  // A slip of the thumb is taken back, and then made again.
  assert(game.snap(0, false) && mark(game, 0) == Mark::waiting && game.snap(0, true));
  assert(game.next() && mark(game, 1) == Mark::same);

  // Danny is allowed and nobody owns up. The first player has owned up already, and is not
  // asked to read.
  assert(game.reader() == 2 && game.verdict(true) && game.next());
  assert(mark(game, 2) == Mark::valid);

  // Dan is allowed too, and the table says it is the same name as Danny, who owns up late
  // and loses the point they had.
  assert(game.reader() == 3 && game.verdict(true));
  assert(game.snap(2, true) && mark(game, 2) == Mark::same);
  assert(game.next() && game.phase() == Phase::summary);
  assert(mark(game, 3) == Mark::same);

  assert(game.next());
  for (int player = 0; player < 4; ++player) assert(game.points(player) == 0);
}

void an_exact_match_is_caught() {
  Game game = writing(3);
  game.answer(0, 0, "New York"), game.answer(1, 0, "Nantes"), game.answer(2, 0, "new-york");
  game.stop();

  assert(game.reader() == 1 && game.verdict(true) && game.next() && mark(game, 1) == Mark::valid);

  // The third player reads, and the first keeps quiet. The knob knows.
  assert(game.reader() == 2 && game.verdict(true) && game.next());
  assert(mark(game, 2) == Mark::same && mark(game, 0) == Mark::caught);
  assert(game.phase() == Phase::summary && game.next());
  assert(game.points(0) == 0 && game.points(1) == 1 && game.points(2) == 0);
}

void an_answer_not_allowed_costs_nobody_else() {
  Game game = writing(2);
  game.answer(0, 0, "Xylophone"), game.answer(1, 0, "Xylophone");
  game.stop();

  // The first to read is refused. There is no owning up, and the other still reads theirs.
  assert(game.reader() == 1 && game.verdict(false) && mark(game, 1) == Mark::invalid);
  assert(game.phase() == Phase::reading && game.reader() == 0 && mark(game, 0) == Mark::waiting);
  assert(game.verdict(false) && game.phase() == Phase::summary && game.next());
  assert(game.points(0) == 0 && game.points(1) == 0);
}

void empty_boxes_are_not_read_and_the_first_reader_moves_round() {
  Game game = writing(3);
  game.answer(0, 0, "Ant"), game.answer(2, 0, "Asp");
  for (int player = 0; player < 3; ++player) game.answer(player, 1, std::string(1, static_cast<char>('B' + player)));
  game.stop();

  // The second player would read first, and has nothing.
  assert(mark(game, 1) == Mark::nothing && game.reader() == 2);
  game.verdict(true), game.next();
  assert(game.reader() == 0);
  game.verdict(true), game.next();
  assert(game.phase() == Phase::summary && game.next());

  // The next question starts one further round.
  assert(game.question() == 1 && game.reader() == 2);
}

void the_last_decision_can_be_taken_back() {
  Game game = writing(3);
  game.answer(0, 0, "Fig"), game.answer(1, 0, "Fig"), game.answer(2, 0, "Feta");
  game.stop();
  assert(!game.undo());  // Nothing decided yet.

  // Refused by a slip: taken back, and the same reader is decided again.
  assert(game.reader() == 1 && game.verdict(false) && game.reader() == 2);
  assert(game.undo() && !game.undo());
  assert(game.phase() == Phase::reading && game.reader() == 1 && mark(game, 1) == Mark::waiting);

  // Allowed, the other owner of a fig caught, and then all of that taken back as well.
  assert(game.verdict(true) && game.next());
  assert(mark(game, 1) == Mark::same && mark(game, 0) == Mark::caught && game.reader() == 2);
  assert(game.undo());
  assert(game.reader() == 1 && mark(game, 1) == Mark::waiting && mark(game, 0) == Mark::waiting);

  // Owning up is taken back with the decision it followed.
  assert(game.verdict(true) && game.snap(0, true) && game.undo());
  assert(mark(game, 0) == Mark::waiting && game.phase() == Phase::reading && !game.snap(0, false));

  // A question that has been passed is past.
  mark_the_rest(game);
  assert(!game.undo());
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

  // The first question is marked and passed, the second marked and still showing, and the
  // third only half decided.
  game.verdict(true), game.next(), game.verdict(true), game.next(), game.next();
  game.verdict(true), game.next(), game.verdict(true), game.next();
  assert(game.phase() == Phase::summary && game.question() == 1);

  Game sooner = game;
  assert(game.finish() && game.phase() == Phase::finished && game.points(0) == 2 && game.points(1) == 2);

  // Finished a tap later, with the third question's only answer read and not yet passed.
  assert(sooner.next() && sooner.question() == 2 && sooner.verdict(true));
  assert(sooner.finish() && sooner.points(0) == 2);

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

  // During the marking they have nothing to read, for this question or the rest.
  assert(game.join() == 3 && mark(game, 3) == Mark::nothing && mark(game, 3, 5) == Mark::nothing);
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
  a_letter_never_comes_twice();
  a_short_game_has_fewer_rounds_of_fewer_questions();
  an_answer_is_tidied_and_hinted_at();
  the_same_answer_scores_nobody();
  an_exact_match_is_caught();
  an_answer_not_allowed_costs_nobody_else();
  empty_boxes_are_not_read_and_the_first_reader_moves_round();
  the_last_decision_can_be_taken_back();
  a_side_scores_the_average_of_its_members();
  a_game_finished_part_way_keeps_what_was_marked();
  someone_may_sit_down_part_way();
}
