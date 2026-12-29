// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What a twist and a tap do to a few answers on the screen (answers.h). Prints nothing and
// exits 0 when it passes.
#include <cassert>
#include "answers.h"

using engine::Answers;
using engine::Wheel;
using Did = engine::Answers::Did;

namespace {

// Four answers as Trivia has them: rows of 38 pixels, the first with its middle at 164.
const Wheel where{164, 38, 264};
constexpr int a = 164, b = 202, c = 240, d = 278;

void a_tap_on_an_answer_gives_it_and_a_tap_on_none_gives_nothing() {
  Answers answers = Answers::of(4);
  assert(answers.tapped(where, 100, 0) == Did::nothing && answers.tapped(where, 300, 0) == Did::nothing && answers.given == -1);
  assert(answers.tapped(where, c, 0) == Did::gave && answers.given == 2);
}

void an_answer_may_be_changed_and_is_settled_a_while_after_the_last() {
  Answers answers = Answers::of(4);
  assert(answers.unsettled(0) == 0);
  assert(answers.tapped(where, b, 1000) == Did::gave && answers.unsettled(1000) == static_cast<int>(Answers::grace_ms) && answers.unsettled(1000 + Answers::grace_ms - 1) > 0);
  assert(answers.unsettled(1000 + Answers::grace_ms) == 0);
  // The same again is nothing, and doesn't start the wait again.
  assert(answers.tapped(where, b, 2000) == Did::nothing && answers.unsettled(1000 + Answers::grace_ms) == 0);
  // Another starts it again, by a tap or by a twist, which then moves the answer itself.
  assert(answers.tapped(where, d, 3000) == Did::gave && answers.given == 3 && answers.unsettled(1000 + Answers::grace_ms) > 0);
  assert(answers.turned(-1, 4000) == Did::gave && answers.given == 2 && answers.unsettled(4001) == static_cast<int>(Answers::grace_ms) - 1);
  assert(answers.turned(1, 4000) == Did::gave && answers.turned(1, 4000) == Did::nothing && answers.given == 3);
}

void twisted_to_the_highlighted_answer_is_given_by_a_tap_anywhere() {
  Answers answers = Answers::of(4);
  assert(answers.turned(-1, 0) == Did::nothing && !answers.twisted);  // Already at the first.
  assert(answers.turned(1, 0) == Did::moved && answers.at == 1 && answers.given == -1);
  // On another answer, or on none of them: the highlighted one all the same.
  Answers on_none = answers;
  assert(answers.tapped(where, d, 0) == Did::gave && answers.given == 1);
  assert(on_none.tapped(where, 40, 0) == Did::gave && on_none.given == 1);
  // And from then a tap is on the answer it lands on.
  assert(answers.tapped(where, d, 0) == Did::gave && answers.given == 3);
  (void)a;
}

}  // namespace

int main() {
  a_tap_on_an_answer_gives_it_and_a_tap_on_none_gives_nothing();
  an_answer_may_be_changed_and_is_settled_a_while_after_the_last();
  twisted_to_the_highlighted_answer_is_given_by_a_tap_anywhere();
}
