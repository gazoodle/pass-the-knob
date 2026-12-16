// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the scores do (scores.h): a game's leaderboard, the evening's medals, what the phones
// are told and how both are drawn. Prints nothing and exits 0 when it passes. Run it with
// tools/test.
#undef NDEBUG
#include <cassert>
#include <memory>
#include "board.h"
#include "scores.h"

using namespace engine;

namespace {

void a_board_is_what_was_reported_best_first() {
  Scores scores;
  scores.score(0, "Rowan", 3);
  scores.score(Scores::knob, "Pip", 5);
  scores.score(Scores::spare, "Dobbin", 9);
  // Nothing is on the board until the game says its scores are reported.
  assert(scores.board().empty() && !scores.take_changed());
  scores.scored(false);
  assert(scores.take_changed() && !scores.take_changed() && !scores.final() && scores.evening().empty());
  assert(scores.board().size() == 3 && scores.board()[0].name == "Dobbin" && scores.board()[1].name == "Pip" && scores.board()[2].name == "Rowan");

  // The next report replaces the board, so an entrant who has gone is not left on it. Those
  // level stay in the order they were reported.
  scores.score(0, "Rowan", 7);
  scores.score(Scores::knob, "Pip", 7);
  scores.scored(false);
  assert(scores.board().size() == 2 && scores.board()[0].name == "Rowan" && scores.board()[1].points == 7);
  assert(scores.json() == R"({"board":[{"who":0,"name":"Rowan","points":7},{"who":-1,"name":"Pip","points":7}],"final":false,"evening":[]})");

  // A game may not make the knob keep a board of any length.
  for (size_t entrant = 0; entrant < Scores::most + 5; ++entrant) scores.score(Scores::spare, "Spare", 1);
  scores.scored(false);
  assert(scores.board().size() == Scores::most);
}

void a_finished_game_gives_the_evening_its_medals() {
  Scores scores;
  // A spare horse wins the race and no medal. Hazel has no points, and so no bronze.
  scores.score(Scores::spare, "Dobbin", 20);
  scores.score(0, "Rowan", 10);
  scores.score(Scores::knob, "Pip", 6);
  scores.score(1, "Hazel", 0);
  scores.scored(true);
  assert(scores.final() && scores.evening().size() == 2);
  assert(scores.evening()[0].name == "Rowan" && scores.evening()[0].gold == 1 && scores.evening()[1].name == "Pip" && scores.evening()[1].silver == 1);

  // Two level for first share the gold, and the next gets the bronze. The fourth gets nothing.
  // Whoever holds the knob has been named again since, and keeps their medals.
  scores.score(1, "Hazel", 8);
  scores.score(Scores::knob, "Pippa", 8);
  scores.score(0, "Rowan", 5);
  scores.score(2, "Ash", 4);
  scores.scored(true);
  const auto &evening = scores.evening();
  assert(evening.size() == 3);
  // Ranked by golds, then silvers, then bronzes: a gold and a silver, a gold and a bronze, a gold.
  assert(evening[0].name == "Pippa" && evening[0].gold == 1 && evening[0].silver == 1 && evening[0].bronze == 0);
  assert(evening[1].name == "Rowan" && evening[1].gold == 1 && evening[1].bronze == 1);
  assert(evening[2].name == "Hazel" && evening[2].gold == 1 && evening[2].silver == 0);
  assert(scores.json().find(R"("evening":[{"who":-1,"name":"Pippa","gold":1,"silver":1,"bronze":0},)") != std::string::npos);

  // The game's end takes its board and leaves the evening, which goes when the table empties.
  scores.take_changed();
  scores.forget_game();
  assert(scores.take_changed() && scores.board().empty() && !scores.final() && scores.evening().size() == 3);
  scores.forget_game();
  assert(!scores.take_changed());
  scores.forget_evening();
  assert(scores.take_changed() && scores.evening().empty());
  assert(scores.json() == R"({"board":[],"final":false,"evening":[]})");
}

void a_pair_is_one_place_and_a_medal_each() {
  Scores scores;
  scores.score_pair(0, "Rowan", 3, "Pip", 7);
  scores.score_pair(1, "Hazel", 2, "Ash", 5);
  scores.score_pair(4, "Kit", 5, "Wren", 2);
  scores.scored(true);
  assert(scores.board()[0].name == "Rowan & Pip" && scores.json().find(R"({"who":0,"also":3,"name":"Rowan & Pip","points":7})") != std::string::npos);

  // The second pair has the silver, though two people are above them.
  const auto &evening = scores.evening();
  assert(evening.size() == 6);
  assert(evening[0].name == "Rowan" && evening[0].gold == 1 && evening[1].name == "Pip" && evening[1].gold == 1);
  assert(evening[2].name == "Hazel" && evening[2].silver == 1 && evening[3].name == "Ash" && evening[3].silver == 1);
  assert(evening[4].name == "Kit" && evening[4].bronze == 1 && evening[5].who == 5 && evening[5].bronze == 1);
}

void the_leaderboards_fit_the_round_screen() {
  Scores scores;
  const std::string long_name = "Bartholomew Fotheringay-Phipps \xC3\xA9";  // 32 bytes, the longest the table takes.
  for (int seat = 0; seat < 12; ++seat) scores.score(seat, seat == 0 ? long_name : "Seat " + std::to_string(seat), 100000 - seat);
  scores.scored(true);
  for (int game = 0; game < 11; ++game) {
    for (int seat = 0; seat < 12; ++seat) scores.score(seat, seat == 0 ? long_name : "Seat " + std::to_string(seat), 100 - seat);
    scores.scored(true);
  }

  const auto frame = std::make_unique<Frame>();
  Canvas canvas(*frame);
  for (const bool evening : {false, true}) {
    canvas.fill(black);
    if (evening) leaderboard::draw_evening(canvas, scores, 20, 340, white);
    else leaderboard::draw_board(canvas, scores, 20, 340, white, leaderboard::gold);

    // Something was drawn, and nothing further from the middle than the glass goes.
    bool drawn = false;
    for (int y = 0; y < screen_size; ++y)
      for (int x = 0; x < screen_size; ++x) {
        const int dx = 2 * x - (screen_size - 1), dy = 2 * y - (screen_size - 1);
        const bool lit = (*frame)[y * screen_size + x] != black;
        drawn = drawn || lit;
        assert(!lit || dx * dx + dy * dy <= (screen_size - 4) * (screen_size - 4));
      }
    assert(drawn);
  }
  // A name is cut between characters, never inside one.
  const std::string cut = leaderboard::fitted(plain_font, "abc\xC3\xA9", Canvas::width(plain_font, "abc") + 1);
  assert(cut == "abc");
}

}  // namespace

int main() {
  a_board_is_what_was_reported_best_first();
  a_finished_game_gives_the_evening_its_medals();
  a_pair_is_one_place_and_a_medal_each();
  the_leaderboards_fit_the_round_screen();
}
