// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "knob.h"
#include <algorithm>
using namespace knob;

namespace {
Colour frame[360*360];
int at, target, cached = -1;
int64_t idle, due;
bool automatic;

void begin() {
  at = target = 0;
  automatic = false;
  due = now() + 700;
  wake_at(due);
  redraw();
}
}

KNOB_EXPORT(start) void start() { begin(); }
KNOB_EXPORT(seated) int seated(int) { return 1; }
KNOB_EXPORT(touched) void touched(int g,int,int,int,int) {
  if (left_on_hold(g)) return;
  if (at == 130 && is_tap(g)) begin();
}
KNOB_EXPORT(turned) void turned(int n) {
  if (at < 72 || at >= 90 || automatic || !n) return;
  target = std::min(90, target + std::min(18, std::abs(n)));
  idle = now();
  wake_at(idle+1);
}
KNOB_EXPORT(woke) void woke() {
  const auto t = now();
  if (at < 72) {
    ++at;
    if (at == 47 || at == 72) click(Click::tick);
    if (at == 72) {
      idle = t;
      target = at;
    }
  } else if (at < 90) {
    if (t-idle >= 12000) automatic = true;
    if (!automatic && at == target) {
      wake_at(t+400);
      return redraw();
    }
    ++at;
  } else if (at < 130) {
    ++at;
    if (at == 100 || at == 114) click(Click::tap);
  }
  if (at < 130) {
    due = std::max<int64_t>(t+1, due + (at < 72 ? 128 : 100));
    wake_at(due);
  }
  redraw();
}
KNOB_EXPORT(draw) void draw() {
  if (cached != at) {
    if (read("film", at * sizeof frame, frame, sizeof frame) != sizeof frame) {
      fill(black);
      text(Font::small,"Film unavailable",180,180,white);
      return;
    }
    cached = at;
  }
  pixels(0,0,360,360,frame);
  if (at >= 72 && at <= 99) {
    const bool clean = at >= 96;
    const bool lit = clean || ((now()-idle)/400)%2 == 0;
    disc(235,99,7,black);
    disc(235,99,5,clean ? rgb(26,255,70) : lit ? rgb(255,20,10) : rgb(96,8,5));
    if (lit) disc(234,98,2,white);
    if (at < 90 && !automatic && now()-idle >= 5000) {
      rect(94,239,172,34,black);
      text(Font::small,"Twist to wipe",180,264,white);
    }
  }
}
