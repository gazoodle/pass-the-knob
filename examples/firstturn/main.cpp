// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "knob.h"
#include "rules.h"

using namespace knob;

static int value, target;
static bool checking;

KNOB_EXPORT(start) void start() {
    value = 0;
    target = 6;
    checking = false;
    redraw();
}

KNOB_EXPORT(turned) void turned(int detents) {
    if (checking) return;
    value = turn(value, detents);
    redraw();
}

KNOB_EXPORT(touched) void touched(int gesture, int, int, int, int) {
    if (left_on_hold(gesture) || checking || !is_tap(gesture)) return;
    checking = true;
    click(Click::tap);
    wake_at(now() + 850);
    redraw();
}

KNOB_EXPORT(woke) void woke() {
    if (value == target) target = turn(value, 1 + knob::random() % 9);
    checking = false;
    redraw();
}

KNOB_EXPORT(draw) void draw() {
    const auto mint = rgb(53, 219, 213);
    fill(rgb(5, 20, 47));
    text(Font::body, "Match " + std::to_string(target), 180, 94, white);
    text(Font::poster, std::to_string(value), 180, 210, mint);
    const char *result = value == target ? "Got it!" : "Try again";
    text(Font::small, checking ? result : "Twist, then tap", 180, 273, white);
}
