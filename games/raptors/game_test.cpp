// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Ravenous Raptors (game.h). Prints nothing and exits 0 when it passes.
#undef NDEBUG
#include <cassert>
#include "game.h"

using namespace raptors;

int main() {
  // In a pen with no bots, nothing can take the highlighted piece before the tap.
  Game pen;
  pen.join("A");
  pen.join("B");
  assert(pen.next(0, 42));
  bool ate = false, missed = false;
  for (int64_t time = countdown_ms; time < countdown_ms + round_ms && !(ate && missed); time += munch_ms) {
    pen.tick(time);
    const int target = pen.target();
    if (target < 0) {
      assert(pen.munch(0, time) == 0);
      missed = true;
    } else {
      const int id = pen.food()[target].id;
      assert(pen.munch(0, time) == 1);
      for (const Food &piece : pen.food()) assert(piece.id != id);
      ate = true;
    }
  }
  assert(ate && missed);

  // One person alone has the knob's raptor and two of the knob's own for company.
  Game game;
  assert(game.count() == fewest && game.players() == 1);
  game.join("Rowan");
  game.join("Hazel");
  game.join("Ash");
  assert(game.count() == 4 && game.players() == 4 && game.raptors()[1].name == "Rowan");

  // Nothing can be eaten before the off.
  assert(game.next(0, 12345) && game.phase() == Phase::countdown && !game.next(0, 1));
  assert(static_cast<int>(game.food().size()) == food_each * 4);
  assert(game.munch(0, 100) == 0 && !game.turn(0, 1, 100));
  game.tick(countdown_ms);
  assert(game.phase() == Phase::playing);

  // The knob's raptor munches until it has eaten: with a head that never turns, food comes by.
  int64_t now = countdown_ms;
  while (game.raptors()[0].stash == 0 && now < countdown_ms + 30000) game.munch(0, now += munch_ms);
  assert(game.raptors()[0].stash == 1 && static_cast<int>(game.food().size()) == food_each * 4 - 1);

  // The head goes left, ahead and right, and one step more is a lean, which ends by itself.
  assert(game.turn(1, 1, now) && game.raptors()[1].aim == 1);
  assert(game.turn(1, 1, now) && game.raptors()[1].aim == 2 && !game.turn(1, 1, now));
  game.tick(now + lean_ms);
  assert(game.raptors()[1].aim == 1);

  // Rowan's right is the knob's raptor. A munch from a lean breaks its fence, the piece goes
  // back into the middle, and the fence can't be broken again at once.
  now += lean_ms;
  const int stash = game.raptors()[0].stash, middle = static_cast<int>(game.food().size());
  assert(stash >= 1);
  assert(game.turn(1, 1, now) && game.munch(1, now) == 2);
  const int lost = std::min(spill, stash);
  assert(game.raptors()[0].stash == stash - lost && static_cast<int>(game.food().size()) == middle + lost);
  assert(game.raptors()[1].aim == 1 && game.raptors()[0].broken_until > now);
  now += munch_ms;
  assert(game.turn(1, 1, now) && game.munch(1, now) == 0);

  // The clock ends the round, and then nothing more is eaten.
  game.tick(countdown_ms + round_ms);
  assert(game.phase() == Phase::result && game.munch(0, countdown_ms + round_ms + 1000) == 0);
  assert(game.best() >= 0 && game.next(countdown_ms + round_ms, 7) && game.raptors()[0].stash == 0);
}
