// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What counts as a detent, and which switch counts the ring (ring.h). Prints nothing and
// exits 0 when it passes.
#include <cassert>
#include "ring.h"

using engine::Contact;
using engine::Ring;

namespace {

// A contact closed at one time and opened at another, in microseconds. True if it was a detent.
bool pulse(Contact &contact, int64_t from, int64_t to) {
  assert(!contact.edge(from, true));
  return contact.edge(to, false);
}

void a_slow_click_is_one_detent_as_the_contact_lets_go() {
  Contact contact;
  assert(pulse(contact, 1000000, 1027000));
  assert(pulse(contact, 2000000, 2030000));
  assert(contact.seen().counted == 2);
}

void a_hard_spin_counts_every_detent_but_its_second() {
  // As measured: pulses of 1.3 ms, 5 ms apart. The second is taken for a slow click's rebound.
  Contact contact;
  int counted = 0;
  for (int detent = 0; detent < 60; detent++) counted += pulse(contact, 1000000 + detent * 5000, 1000000 + detent * 5000 + 1300);
  assert(counted == 59);
  assert(contact.seen().rebounded == 1);
}

void the_levers_chatter_is_not_a_detent() {
  // The other way's contact after each detent: closures of tens of microseconds, in a burst.
  Contact contact;
  for (int64_t at = 1000000; at < 1000113; at += 12) assert(!pulse(contact, at, at + 6));
  // And a longer burst than any seen, which is still no single closure of any length.
  for (int64_t at = 2000000; at < 2003000; at += 100) assert(!pulse(contact, at, at + 54));
  assert(contact.seen().counted == 0);
}

void a_pulse_that_bounces_is_still_one_detent() {
  Contact contact;
  // It bounces as it closes, then holds, then bounces as it opens.
  assert(!pulse(contact, 1000000, 1000020));
  assert(!pulse(contact, 1000050, 1000070));
  assert(pulse(contact, 1000100, 1002000));
  assert(!pulse(contact, 1002030, 1002060));
  // A long pulse that lets go for a moment in the middle.
  assert(pulse(contact, 2000000, 2010000));
  assert(!pulse(contact, 2010005, 2027000));
  assert(contact.seen().counted == 2);
}

void a_slow_clicks_second_pulse_is_ignored() {
  Contact contact;
  assert(pulse(contact, 1000000, 1027000));
  assert(!pulse(contact, 1150000, 1160000));  // 123 ms after the first let go.
  assert(pulse(contact, 2000000, 2027000));
  assert(contact.seen().rebounded == 1);
}

void a_ring_whose_switches_both_work_counts_each_click_once() {
  Ring ring;
  // The two arrive together, or the second chip's a moment later.
  assert(ring.turned(1, 1, 0) == 1);
  assert(ring.turned(-1, 0, 500) == -1);
  assert(ring.turned(0, -1, 520) == 0);
  // A long, quick spin whose news from the second chip comes in a lump afterwards.
  assert(ring.turned(12, 0, 1000) == 12);
  assert(ring.turned(0, 12, 1100) == 0);
  assert(ring.turned(1, 0, 5000) == 1);
  assert(ring.used() == Ring::Switch::own);
}

void a_broken_switch_gives_way_to_the_other() {
  Ring ring;
  assert(ring.turned(0, 1, 0) == 0);
  assert(ring.turned(0, 1, 400) == 0);
  assert(ring.turned(0, 1, 800) == 0);
  assert(ring.used() == Ring::Switch::own);
  // The fourth click, more than a second after the first, is acted on.
  assert(ring.turned(0, 1, 1200) == 1);
  assert(ring.used() == Ring::Switch::other);
  // From then on its own switch is the spare, and what it says is not counted twice.
  assert(ring.turned(0, -2, 1500) == -2);
  assert(ring.turned(1, 1, 1600) == 1);
}

void a_quick_spin_alone_is_not_enough() {
  Ring ring;
  assert(ring.turned(0, 6, 0) == 0);
  assert(ring.used() == Ring::Switch::own);
  // But the next click is, with still nothing from its own.
  assert(ring.turned(0, -1, 3000) == -1);
  assert(ring.used() == Ring::Switch::other);
}

void a_switch_dead_one_way_gives_way_too() {
  Ring ring;
  assert(ring.turned(3, 3, 0) == 3);  // Clockwise works.
  for (int click = 0; click < 3; click++) assert(ring.turned(0, -1, 1000 + click * 400) == 0);
  assert(ring.turned(0, -1, 2200) == -1);
  assert(ring.used() == Ring::Switch::other);
}

void a_mended_switch_is_gone_back_to_when_the_other_fails() {
  Ring ring(Ring::Switch::other);  // As it was kept.
  assert(ring.turned(1, 0, 0) == 0);
  assert(ring.turned(3, 0, 2000) == 3);
  assert(ring.used() == Ring::Switch::own);
}

}  // namespace

int main() {
  a_slow_click_is_one_detent_as_the_contact_lets_go();
  a_hard_spin_counts_every_detent_but_its_second();
  the_levers_chatter_is_not_a_detent();
  a_pulse_that_bounces_is_still_one_detent();
  a_slow_clicks_second_pulse_is_ignored();
  a_ring_whose_switches_both_work_counts_each_click_once();
  a_broken_switch_gives_way_to_the_other();
  a_quick_spin_alone_is_not_enough();
  a_switch_dead_one_way_gives_way_too();
  a_mended_switch_is_gone_back_to_when_the_other_fails();
}
