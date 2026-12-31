// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Heads, Bodies and Legs (game.h). Prints nothing and exits 0 when it passes.
#include "game.h"

#undef NDEBUG
#include <cassert>

using namespace bodies;

namespace {

// Everyone draws the part that is out, each saying who they are and which part.
void draw_part(Game &game) {
  const int part = game.part;
  for (const int seat : std::vector<int>(game.drawers)) assert(game.submit(seat, std::string(1, static_cast<char>('0' + part)) + "AA" + std::string(1, static_cast<char>('A' + seat))));
}

void the_papers_go_round() {
  Game game;
  assert(!game.begin({4}, 0));
  assert(game.begin({4, 7, 9}, 1));
  assert(game.phase == Phase::drawing && game.round == 1 && game.owes(7) && !game.owes(5));
  assert(game.submit(7, "0AAA"));
  assert(!game.submit(7, "0AAA") && !game.owes(7) && game.in() == 1);
  assert(!game.submit(5, "0AAA"));
  assert(!game.submit(4, "0AA!") && !game.submit(4, std::string(longest_sketch + 1, 'A')));
  assert(game.submit(4, "") && game.submit(9, "0AAA"));
  assert(game.part == 1 && game.in() == 0);
  draw_part(game), draw_part(game);
  assert(game.phase == Phase::reveal);
  // Each paper has a part from each of the three, and its head is its own drawer's.
  for (int paper = 0; paper < 3; ++paper) {
    assert(game.artist(paper, 0) == game.drawers[paper]);
    for (int part = 1; part < parts; ++part) {
      assert(game.artist(paper, part) != game.artist(paper, 0));
      assert(game.papers[paper][part] == std::string(1, static_cast<char>('0' + part)) + "AA" + std::string(1, static_cast<char>('A' + game.artist(paper, part))));
    }
  }
}

void time_runs_out_on_a_part() {
  Game game;
  game.begin({0, 1}, 0);
  game.submit(0, "0AAA");
  assert(game.close() && game.part == 1 && game.papers[1][0].empty());
  assert(game.close() && game.close() && game.phase == Phase::reveal && !game.close());
}

void they_are_unrolled_and_voted_on() {
  Game game;
  game.begin({0, 1, 2, 3}, 0);
  draw_part(game), draw_part(game), draw_part(game);
  assert(game.showing == 0 && game.shown == 1 && !game.next());
  assert(game.unroll() && game.unroll() && !game.unroll() && game.unrolled());
  for (int paper = 1; paper < 4; ++paper) {
    assert(game.next() && game.showing == paper && game.shown == 1);
    game.unroll(), game.unroll();
  }
  assert(game.next() && game.phase == Phase::voting);

  // Nobody votes for the one they started, and a vote can be changed.
  assert(!game.vote(2, 2) && !game.vote(2, 4) && !game.vote(-1, 0));
  assert(game.vote(0, 1) && game.vote(1, 2) && game.vote(2, 1) && game.vote(3, 0) && game.vote(3, 2));
  assert(game.vote(8, 1));  // Someone who sat down too late to draw.
  assert(game.tally() && game.phase == Phase::result);
  assert(game.winners == std::vector<int>{1} && game.points[1] == 1 && game.points[2] == 0);

  // The points are kept into the next round, and not into the next game.
  assert(game.begin({0, 1, 2, 3, 8}, 2) && game.round == 2 && game.points[1] == 1 && game.count() == 5);
  for (int each = 0; each < parts; ++each) game.close();
  while (game.phase == Phase::reveal) game.unroll() || game.next();
  assert(game.tally() && game.winners.empty());
  assert(game.finish() && game.phase == Phase::over && game.points[1] == 1);
  assert(game.begin({0, 1}, 0) && game.round == 1 && game.points[1] == 0);
}

void level_creatures_each_score_and_two_may_vote_for_their_own() {
  Game game;
  game.begin({5, 6}, 0);
  for (int each = 0; each < parts; ++each) game.close();
  while (game.phase == Phase::reveal) game.unroll() || game.next();
  assert(game.vote(5, 0) && game.vote(6, 1) && game.tally());
  assert(game.winners.size() == 2 && game.points[5] == 1 && game.points[6] == 1);
}

void a_sketch_is_read() {
  assert(drawable("") && drawable("0AAA.EAAAAA.7__-") && !drawable("0AA A") && !drawable("\"") && !drawable("\\"));
  // (3, 5) is 3 * 512 + 5, and (511, 383) the far corner.
  const auto lines = strokes("2AYFAYF.EAAAAA..9AAA.7_9_");
  assert(lines.size() == 2 && lines[0].colour == 2 && lines[0].points.size() == 2);
  assert(lines[0].points[0].x == 3 && lines[0].points[0].y == 5);
  assert(lines[1].colour == 7 && lines[1].points[0].x == 511 && lines[1].points[0].y == 383);
  assert(strokes("0A").empty());
}

}  // namespace

int main() {
  the_papers_go_round();
  time_runs_out_on_a_part();
  they_are_unrolled_and_voted_on();
  level_creatures_each_score_and_two_may_vote_for_their_own();
  a_sketch_is_read();
}
