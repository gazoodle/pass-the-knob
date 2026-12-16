// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The horse race's rules (game.h). Prints nothing and exits 0 when it passes.
#undef NDEBUG
#include <cassert>
#include "game.h"

using namespace horserace;

namespace {

// A game with two phones' horses beside the knob's, and the first race under way at 3000 ms.
Game racing() {
  Game game;
  assert(game.join("Rowan") == 1 && game.join("Hazel") == 2);
  assert(game.next(0, 0) && game.phase() == Phase::countdown);
  game.tick(countdown_ms, 0);
  assert(game.phase() == Phase::racing && game.race() == 1);
  return game;
}

// Rides a horse to the finish, a stride every 100 ms from `now`, jumping each hurdle. When it
// got there.
int64_t ride(Game &game, int rider, int64_t now) {
  for (Side side = Side::left; game.riders()[rider].distance < track; side = side == Side::left ? Side::right : Side::left) {
    now += 100;
    if (game.waiting(rider)) assert(game.jump(rider));
    assert(game.stride(rider, side, now));
  }
  return now;
}

void a_stride_counts_only_on_the_other_side() {
  Game game = racing();
  assert(game.stride(1, Side::left, 4000));
  assert(!game.stride(1, Side::left, 5000));
  assert(game.stride(1, Side::right, 5000));
  assert(game.riders()[1].distance > phone_stride);  // Two strides, and nobody ahead.

  // Nothing counts before the off, or for a horse that isn't there.
  Game waiting;
  waiting.next(0, 0);
  assert(!waiting.stride(0, Side::left, 100) && !game.stride(7, Side::left, 6000) && !game.stride(1, Side::none, 6000));
}

void the_knob_is_rocked_not_spun() {
  Game game = racing();
  assert(!game.twist(1, 4000));  // One click is not a swing.
  assert(game.twist(1, 4100));
  // Spinning on the same way is nothing more.
  for (int click = 0; click < 20; ++click) assert(!game.twist(1, 5000 + click * 100));
  assert(game.riders()[knob_rider].distance == knob_stride);

  // One click back is not a swing either, and going on again doesn't make it one.
  assert(!game.twist(-1, 8000) && !game.twist(1, 8100) && !game.twist(1, 8200));
  assert(game.twist(-2, 9000));
  assert(game.twist(5, 9500));
  assert(game.riders()[knob_rider].distance == 3 * knob_stride);
}

void strides_come_no_faster_than_fingers() {
  Game game = racing();
  int counted = 0;
  for (int stride = 0; stride < 40; ++stride) counted += game.stride(1, stride % 2 ? Side::right : Side::left, 10000);
  assert(counted == burst_ms / stride_ms + 1);

  // A second later a second's worth and no more has been earned.
  for (int stride = 0; stride < 40; ++stride) game.stride(1, stride % 2 ? Side::right : Side::left, 11000);
  assert(game.riders()[1].distance < (counted * 2 + 1) * phone_stride);
}

void a_horse_behind_strides_further() {
  Game game = racing();
  int64_t now = 4000;
  for (int stride = 0; stride < 50; ++stride) assert(game.stride(1, stride % 2 ? Side::right : Side::left, now += 100));
  assert(game.riders()[1].distance == 50 * phone_stride);  // The leader gets no help.

  assert(game.stride(2, Side::left, now));
  assert(game.riders()[2].distance > phone_stride && game.riders()[2].distance < phone_stride * 3 / 2);
  assert(game.position(1) == 1 && game.position(2) == 2 && game.position(knob_rider) == 3);
}

void a_cup_is_three_races_with_points_for_places() {
  Game game = racing();
  const int64_t won = ride(game, 2, 4000);
  assert(game.riders()[2].place == 1 && game.phase() == Phase::racing);
  assert(game.twist(2, won));  // The knob has left the start. Rowan never does.

  // The rest have a little longer, and are then placed where they stand.
  game.tick(won + stragglers_ms - 1, 0);
  assert(game.phase() == Phase::racing);
  game.tick(won + stragglers_ms, 0);
  assert(game.phase() == Phase::result && game.winner() == 2);
  assert(game.riders()[knob_rider].place == 2 && game.riders()[1].place == 3);
  assert(game.riders()[2].points == 10 && game.riders()[knob_rider].points == 6 && game.riders()[1].points == 0);

  // When every horse finishes the race ends at once. A race nobody finishes ends too.
  int64_t now = won + stragglers_ms;
  assert(game.next(now, 0) && !game.next(now, 0));
  game.tick(now += countdown_ms, 0);
  now = ride(game, 1, now);
  now = ride(game, 2, now);
  now = ride(game, knob_rider, now);
  assert(game.phase() == Phase::result && game.race() == 2 && game.riders()[1].points == 10 && game.riders()[2].points == 16);

  assert(game.next(now, 0));
  game.tick(now + countdown_ms + longest_ms, 0);
  assert(game.phase() == Phase::finished && game.leader() == 2);
  // Rowan and the knob have ten points each, and share second place.
  assert(game.standing(2) == 1 && game.standing(1) == 2 && game.standing(knob_rider) == 2);

  // A tap then is a new cup, with the same riders and no points.
  assert(game.next(now, 0) && game.phase() == Phase::lineup && game.race() == 0 && game.count() == 3);
  assert(game.riders()[2].points == 0 && game.riders()[2].distance == 0 && game.position(2) == 1);
}

void a_horse_stops_at_a_hurdle_until_it_jumps() {
  Game game = racing();
  assert(game.hurdles_now() == 0);  // None in the first race.
  int64_t now = ride(game, 1, 4000);
  now = ride(game, 2, now);
  now = ride(game, knob_rider, now);
  assert(game.next(now, 0));
  game.tick(now += countdown_ms, 0);
  assert(game.race() == 2 && game.hurdles_now() == hurdles);

  // Rowan rides up to the first hurdle and stops there, however hard they ride.
  Side side = Side::left;
  while (!game.waiting(1)) assert(game.stride(1, side, now += 100)), side = side == Side::left ? Side::right : Side::left;
  assert(game.riders()[1].distance == hurdle(0) && !game.jump(2));
  assert(!game.stride(1, side, now += 100) && game.riders()[1].distance == hurdle(0));
  // The stride taken where it stood still counts for which side comes next.
  assert(!game.stride(1, side, now += 100));
  assert(game.jump(1) && !game.jump(1) && !game.waiting(1));
  side = side == Side::left ? Side::right : Side::left;
  assert(game.stride(1, side, now += 100) && game.riders()[1].distance > hurdle(0));

  // The knob's spare horse jumps by itself, a little after it gets there.
  Game alone;
  alone.next(0, 0);
  for (now = countdown_ms; alone.phase() != Phase::result; now += 100) alone.tick(now, 0), ride(alone, knob_rider, now);
  alone.next(now, 0);
  alone.tick(now += countdown_ms, 0);
  const int spare = 1;
  while (!alone.waiting(spare)) alone.tick(now += 100, 0);
  const int64_t stopped = now;
  while (alone.waiting(spare)) alone.tick(now += 100, 0);
  assert(now - stopped >= spare_jump_ms && now - stopped < spare_jump_ms + 200);
}

void the_knobs_rider_is_named_at_the_line_up() {
  Game game;
  assert(game.riders()[knob_rider].name == "The Knob");
  assert(game.name_knob("  Pip ") && game.riders()[knob_rider].name == "Pip");
  // Sixteen bytes at the most, cut between characters: the seventeenth byte is inside the é.
  assert(game.name_knob("Bartholomew the\xC3\xA9") && game.riders()[knob_rider].name == "Bartholomew the");
  assert(game.name_knob("   ") && game.riders()[knob_rider].name == "The Knob");

  game.name_knob("Pip");
  game.next(0, 0);
  assert(!game.name_knob("Too late") && game.riders()[knob_rider].name == "Pip");
}

void the_knob_makes_the_field_up_to_three() {
  Game game;
  assert(game.count() == 3 && game.riders()[1].name == "Dobbin" && game.riders()[2].name == "Biscuit");

  // The spare horses run by themselves, and are home in about 20 to 30 seconds. The knob's
  // own horse is never ridden here, so it is last and gets nothing.
  uint32_t chance = 12345;
  const auto roll = [&] { return chance = chance * 1103515245 + 12345; };
  assert(game.next(0, roll()));
  int64_t now = 0, first = 0;
  while (game.phase() != Phase::result) {
    game.tick(now += 200, roll() >> 8);
    if (first == 0 && (game.riders()[1].place == 1 || game.riders()[2].place == 1)) first = now;
    assert(now < countdown_ms + 60000);
  }
  assert(first > countdown_ms + 17000 && first < countdown_ms + 33000);
  assert(now == first + stragglers_ms && game.riders()[knob_rider].place == 3 && game.riders()[knob_rider].points == 0);
  assert(game.riders()[1].points + game.riders()[2].points == 16);

  // Someone who sits down between races takes a spare horse's place, and the horse of seat n
  // is still rider n + 1.
  assert(game.join("Rowan") == 1 && game.count() == 3);
  assert(game.riders()[1].name == "Rowan" && game.riders()[2].name == "Dobbin");

  // Someone who sits down in a race runs in it beside the spare horse, which goes at the next.
  assert(game.next(now, roll()));
  game.tick(now += countdown_ms, roll());
  assert(game.join("Hazel") == 2 && game.count() == 4 && game.riders()[3].name == "Dobbin");
  assert(game.stride(2, Side::left, now));
  game.tick(now += longest_ms, roll());
  assert(game.phase() == Phase::result && game.next(now, roll()) && game.count() == 3 && game.riders()[2].name == "Hazel");
}

}  // namespace

int main() {
  a_stride_counts_only_on_the_other_side();
  the_knob_is_rocked_not_spun();
  strides_come_no_faster_than_fingers();
  a_horse_behind_strides_further();
  a_cup_is_three_races_with_points_for_places();
  a_horse_stops_at_a_hurdle_until_it_jumps();
  the_knobs_rider_is_named_at_the_line_up();
  the_knob_makes_the_field_up_to_three();
}
