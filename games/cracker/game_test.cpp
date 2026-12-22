// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Christmas Cracker (game.h). Prints nothing and exits 0 when it passes. Run it
// with tools/test.
#undef NDEBUG
#include <cassert>
#include <cstdint>
#include "game.h"

using namespace cracker;

namespace {

// Numbers that are the same every run.
struct Dice {
  uint32_t state;
  uint32_t operator()() { return (state = state * 1664525 + 1013904223) >> 8; }
};

// Every kind but the joke, which is in every cracker.
constexpr int others = kinds - 1;

void every_kind_comes_evenly_and_never_twice_running() {
  for (uint32_t seed = 1; seed < 200; ++seed) {
    Game game;
    Dice dice{seed};
    int counts[kinds] = {};
    Kind last{};
    for (int pull = 0; pull < 10 * others; ++pull) {
      assert(game.pull([](Kind) { return true; }, dice));
      assert(game.out() != Kind::joke);
      assert(pull == 0 || game.kind != last);
      last = game.kind;
      ++counts[static_cast<int>(game.kind)];
      // Each has been out as often as any other whenever a bag is empty.
      if (game.bag.empty())
        for (int kind = 0; kind < kinds; ++kind) assert(counts[kind] == (kind == static_cast<int>(Kind::joke) ? 0 : counts[0]));
    }
    assert(game.pulled == 10 * others);
  }
}

void a_kind_the_pack_lacks_never_comes() {
  Game game;
  Dice dice{7};
  for (int pull = 0; pull < 30; ++pull) {
    assert(game.pull([](Kind kind) { return kind == Kind::vote || kind == Kind::fish; }, dice));
    assert(game.out() == Kind::vote || game.out() == Kind::fish);
  }

  // With one kind alone it comes every time, and with none there is nothing to pull.
  Game one, none;
  for (int pull = 0; pull < 3; ++pull) assert(one.pull([](Kind kind) { return kind == Kind::charade; }, dice) && one.out() == Kind::charade);
  assert(!none.pull([](Kind) { return false; }, dice) && none.pulled == 0 && !none.tap());

  // With jokes alone, a cracker is a joke and no more.
  Game jokes;
  for (int pull = 1; pull <= 3; ++pull) {
    assert(jokes.pull([](Kind kind) { return kind == Kind::joke; }, dice) && jokes.out() == Kind::joke && jokes.pulled == pull);
    assert(!jokes.tap() && jokes.revealed);
    assert(jokes.tap());
  }
}

// Something else and then a joke, each with its second half where it has one.
void a_tap_brings_out_the_second_half_then_the_joke_and_then_passes_the_knob_on() {
  Dice dice{3};
  bool seen[kinds] = {};
  Game game;
  for (int pull = 0; pull < 2 * others; ++pull) {
    assert(game.pull([](Kind) { return true; }, dice) && !game.revealed && !game.joking);
    seen[static_cast<int>(game.out())] = true;
    if (Game::halves(game.out())) assert(!game.tap() && game.revealed);
    assert(!game.tap() && game.out() == Kind::joke && !game.revealed);
    seen[static_cast<int>(game.out())] = true;
    assert(!game.tap() && game.revealed);
    assert(game.tap());
  }
  for (const bool kind : seen) assert(kind);

  // A pack with no jokes passes the knob on after the something else.
  Game plain;
  for (int pull = 0; pull < 3; ++pull) {
    assert(plain.pull([](Kind kind) { return kind == Kind::vote; }, dice));
    assert(plain.tap());
  }
  assert(Game::halves(Kind::trivia) && Game::halves(Kind::joke) && Game::halves(Kind::fish) && !Game::halves(Kind::charade) && !Game::halves(Kind::describe) &&
         !Game::halves(Kind::crown) && !Game::halves(Kind::vote));
}

}  // namespace

int main() {
  every_kind_comes_evenly_and_never_twice_running();
  a_kind_the_pack_lacks_never_comes();
  a_tap_brings_out_the_second_half_then_the_joke_and_then_passes_the_knob_on();
}
