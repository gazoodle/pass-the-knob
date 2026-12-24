// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What counts as each gesture (gestures.h). Prints nothing and exits 0 when it passes.
#include <cassert>
#include <cmath>
#include "gestures.h"

using namespace engine;

namespace {

constexpr int far = Gestures::drag_distance, near = far - 1;
constexpr Point middle{180, 180};

bool is(const std::optional<Touch> &touch, Gesture gesture, Point down, Point up) {
  return touch && touch->gesture == gesture && touch->down.x == down.x && touch->down.y == down.y &&
         touch->up.x == up.x && touch->up.y == up.y;
}

// A finger goes down in the middle, moves by this much and comes straight up.
std::optional<Touch> flick(int dx, int dy) {
  Gestures gestures;
  gestures.down(middle, 0);
  gestures.moved({middle.x + dx, middle.y + dy});
  return gestures.up(100);
}

void a_tap_stays_put() {
  assert(is(flick(0, 0), Gesture::tap, middle, middle));
  // A finger that slid a little still tapped, where it went down.
  assert(is(flick(near, -near), Gesture::tap, middle, middle));
}

void a_swipe_goes_towards_an_edge() {
  // North is the top of the screen. Both places are kept.
  assert(is(flick(0, -far), Gesture::north, middle, {180, 180 - far}));
  assert(is(flick(far, 0), Gesture::east, middle, {180 + far, 180}));
  assert(is(flick(0, far), Gesture::south, middle, {180, 180 + far}));
  assert(is(flick(-far, 0), Gesture::west, middle, {180 - far, 180}));

  // A slanted drag goes to the edge it moved furthest towards.
  assert(flick(near, -100)->gesture == Gesture::north && flick(100, near)->gesture == Gesture::east);
  assert(flick(-99, 100)->gesture == Gesture::south && flick(-100, 99)->gesture == Gesture::west);

  // Where the finger ended decides, not where it wandered on the way.
  Gestures gestures;
  gestures.down(middle, 0);
  gestures.moved({300, 180});
  gestures.moved({180, 60});
  assert(is(gestures.up(200), Gesture::north, middle, {180, 60}));
}

void a_second_tap_makes_a_double() {
  Gestures gestures;
  const auto tap = [&](Point at, uint64_t now) {
    gestures.down(at, now);
    return gestures.up(now + 50);
  };

  // The first tap is told at once, and the second is the double.
  assert(is(tap(middle, 0), Gesture::tap, middle, middle));
  assert(is(tap({190, 170}, 50 + Gestures::double_tap_ms - 50), Gesture::double_tap, {190, 170}, {190, 170}));
  // A third starts again.
  assert(tap(middle, 400)->gesture == Gesture::tap);

  // Too late, or too far away, and it is two taps. The later one can still start a double.
  assert(tap(middle, 5000)->gesture == Gesture::tap);
  assert(tap(middle, 5000 + 50 + Gestures::double_tap_ms + 1)->gesture == Gesture::tap);
  assert(tap({180 + far, 180}, 5400)->gesture == Gesture::tap);
  assert(tap({180 + far, 180}, 5500)->gesture == Gesture::double_tap);

  // A swipe between two taps keeps them apart.
  assert(tap(middle, 9000)->gesture == Gesture::tap);
  gestures.down(middle, 9060);
  gestures.moved({180 + far, 180});
  assert(gestures.up(9100)->gesture == Gesture::east);
  assert(tap(middle, 9150)->gesture == Gesture::tap);
}

void a_still_finger_holds() {
  Gestures gestures;
  assert(gestures.hold_at() == Board::never);  // No finger, no hold.

  // The hold is told while the finger is down, once.
  gestures.down(middle, 1000);
  assert(gestures.hold_at() == 1000 + Gestures::hold_ms);
  assert(!gestures.held(1000 + Gestures::hold_ms - 1));
  gestures.moved({180 + near, 180});  // Sliding a little doesn't spoil it.
  assert(is(gestures.held(1000 + Gestures::hold_ms), Gesture::hold, middle, middle));

  // Still there, it has held long, which is told once too. That is how a game is stopped.
  assert(gestures.hold_at() == 1000 + Gestures::long_hold_ms && !gestures.held(1000 + Gestures::long_hold_ms - 1));
  assert(is(gestures.held(1000 + Gestures::long_hold_ms), Gesture::long_hold, middle, middle));
  assert(gestures.hold_at() == Board::never);

  // Letting go where it held is told as that, for a passed knob's taking, and is not a tap.
  assert(gestures.up(3000)->gesture == Gesture::released);
  assert(gestures.hold_at() == Board::never);

  // The tap before a hold doesn't make the next tap a double.
  gestures.down(middle, 3010);
  assert(gestures.up(3020)->gesture == Gesture::tap);
}

void a_hold_can_be_dragged() {
  Gestures gestures;
  gestures.down(middle, 0);
  assert(gestures.held(Gestures::hold_ms));
  gestures.moved({60, 300});
  assert(is(gestures.up(2000), Gesture::hold_drag, middle, {60, 300}));

  // Dragged away and brought back is not a drag.
  gestures.down(middle, 3000);
  assert(gestures.held(3000 + Gestures::hold_ms));
  gestures.moved({60, 300});
  gestures.moved({185, 175});
  assert(gestures.up(5000)->gesture == Gesture::released);
}

void a_drag_is_told_as_it_goes() {
  Gestures gestures;

  // Nothing while the finger might still be tapping.
  gestures.down(middle, 0);
  assert(!gestures.moved({180 + near, 180}));
  // Once it has wandered off, every movement, from where it went down to where it is, even
  // when it comes back near.
  assert(is(gestures.moved({180 + far, 180}), Gesture::moving, middle, {180 + far, 180}));
  assert(is(gestures.moved({300, 200}), Gesture::moving, middle, {300, 200}));
  assert(is(gestures.moved({181, 181}), Gesture::moving, middle, {181, 181}));
  // And the end of the touch is still told as before.
  gestures.moved({180, 300});
  assert(is(gestures.up(900), Gesture::south, middle, {180, 300}));

  // After a hold, every movement is told, however small, so a thing can follow the finger.
  gestures.down(middle, 2000);
  assert(gestures.held(2000 + Gestures::hold_ms));
  assert(is(gestures.moved({182, 181}), Gesture::moving, middle, {182, 181}));
  assert(is(gestures.moved({60, 300}), Gesture::moving, middle, {60, 300}));
  assert(is(gestures.up(4000), Gesture::hold_drag, middle, {60, 300}));

  // The next touch starts clean.
  gestures.down(middle, 5000);
  assert(!gestures.moved({181, 180}));
  assert(gestures.up(5050)->gesture == Gesture::tap);
}

void a_finger_that_moved_first_cannot_hold() {
  Gestures gestures;
  gestures.down(middle, 0);
  gestures.moved({180, 180 + far});
  assert(gestures.hold_at() == Board::never && !gestures.held(10000));

  // Even if it comes back. It is then a slow tap.
  gestures.moved(middle);
  assert(gestures.hold_at() == Board::never);
  assert(gestures.up(10000)->gesture == Gesture::tap);

  // And however long a swipe takes, it is a swipe.
  gestures.down(middle, 20000);
  gestures.moved({180, 180 + far});
  assert(gestures.up(30000)->gesture == Gesture::south);
}

void a_stray_up_is_nothing() {
  Gestures gestures;
  assert(!gestures.up(0));
}

}  // namespace

// A place on the glass this far from the middle and this many degrees round from three o'clock.
Point at(int out, float degrees) {
  const float turn = degrees / 57.29578f;
  return {static_cast<int>(std::lround(180 + out * std::cos(turn))), static_cast<int>(std::lround(180 + out * std::sin(turn)))};
}

void a_drag_round_the_edge_twists_the_knob() {
  Gestures gestures;
  gestures.rim(true);
  const int edge = 160, first = Gestures::rim_first, step = Gestures::rim_step;

  // Clockwise: nothing until it has gone far enough, then a detent, then one for each step.
  gestures.down(at(edge, 0), 0);
  assert(gestures.turned(at(edge, first - 3)) == 0);
  assert(!gestures.moved(at(edge, first - 3)));  // And it is not told as a drag while it may turn.
  const int began = first + 3;
  assert(gestures.turned(at(edge, began)) == 1);
  assert(gestures.turned(at(edge, began + step - 3)) == 0);
  assert(gestures.turned(at(edge, began + step * 3 + 3)) == 3);
  // And back the other way.
  assert(gestures.turned(at(edge, began + step - 3)) == -2);
  // Having turned, the finger is nothing else: no hold, and no swipe or tap as it lifts.
  assert(gestures.hold_at() == Board::never);
  assert(!gestures.moved(at(edge, 0)));
  assert(!gestures.up(100));

  gestures.down(at(edge, 170), 0);
  assert(gestures.turned(at(edge, -170)) == 0);  // Twenty degrees on, through the wrap.
  assert(gestures.turned(at(edge, -155)) == 1);
  gestures.up(100);
  gestures.down(at(edge, 0), 0);
  assert(gestures.turned(at(edge, -first - 1)) == -1);  // Anticlockwise.
  gestures.up(100);

  // A swipe that starts at the edge and comes inward is a swipe.
  gestures.down(at(170, 0), 1000);
  assert(gestures.turned(at(100, 0)) == 0);
  assert(gestures.moved(at(100, 0)));
  assert(gestures.turned(at(100, 90)) == 0);  // And it can't turn later by wandering round.
  assert(gestures.up(1100)->gesture == Gesture::west);

  // A tap at the edge is a tap, and a hold there is a hold that a drag doesn't turn.
  gestures.down(at(edge, 0), 2000);
  assert(gestures.up(2050)->gesture == Gesture::tap);
  gestures.down(at(edge, 0), 5000);
  assert(gestures.held(5000 + Gestures::hold_ms)->gesture == Gesture::hold);
  assert(gestures.turned(at(edge, 90)) == 0);
  assert(gestures.moved(at(edge, 90))->gesture == Gesture::moving);
  assert(gestures.up(6000)->gesture == Gesture::hold_drag);

  // A finger that starts inside the edge never turns it, and nor does any with the rim off.
  gestures.down(at(100, 0), 7000);
  assert(gestures.turned(at(160, 90)) == 0);
  gestures.up(7100);
  Gestures ringed;
  ringed.down(at(edge, 0), 0);
  assert(ringed.turned(at(edge, 90)) == 0);
  assert(ringed.moved(at(edge, 90)));
}

int main() {
  a_drag_round_the_edge_twists_the_knob();
  a_tap_stays_put();
  a_swipe_goes_towards_an_edge();
  a_second_tap_makes_a_double();
  a_still_finger_holds();
  a_hold_can_be_dragged();
  a_drag_is_told_as_it_goes();
  a_finger_that_moved_first_cannot_hold();
  a_stray_up_is_nothing();
}
