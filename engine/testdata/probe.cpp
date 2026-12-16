// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A game for the engine's tests (wasm_game_test.cpp). It does something that can be seen for
// every call a game can make and every call it can be given.
#include <cstdio>
#include "knob.h"

using namespace knob;

namespace {
int drawn = 0;
}

KNOB_EXPORT(start) void start() {
  log("probe started with " + std::to_string(seats()) + " seated, first " + seat_name(0));
  // The fonts added after the first five, by the numbers a module names them with.
  std::string lines = "font lines";
  for (const Font font : {Font::fine, Font::reading, Font::note, Font::banner, Font::giant, Font::poster, Font::heading}) lines += " " + std::to_string(font_line(font));
  log(lines);
  tell(-1, Json().open('{').key("probe").value("watching").close('}').text);
  redraw();
}

KNOB_EXPORT(turned) void turned(int detents) {
  if (detents == 9) return quit();
  if (detents == 7) __builtin_trap();
  if (detents == 5) return wake_at(now() + 100);
  if (detents == 4) return wake_at(-1);
  click(detents > 0 ? Click::tick : Click::tap);
  log("turned " + std::to_string(detents) + " at " + std::to_string(static_cast<int>(now())) + " random " + std::to_string(random()));
  redraw();
}

KNOB_EXPORT(touched) void touched(int gesture, int down_x, int down_y, int up_x, int up_y) {
  log("touched " + std::to_string(gesture) + " " + std::to_string(down_x) + "," + std::to_string(down_y) + " " +
      std::to_string(up_x) + "," + std::to_string(up_y));
}

KNOB_EXPORT(seated) int seated(int seat) {
  const std::string name = seat_name(seat);
  if (name == "Nope") return 0;
  tell(seat, Json().open('{').key("welcome").value(name).key("seat").value(seat).key("first").value(seat == 0).close('}').text);
  return 1;
}

KNOB_EXPORT(said) void said(int seat, int size) {
  const std::string_view words = message(size);
  if (words == "nudge") return nudge(seat);
  if (words == "print") return void(std::printf("seat %d printed\n", seat));
  // Scores: this seat, whoever holds the knob, an entrant of the game's own, and one whose
  // name is not text. "score" leaves the game going, and "finish" ends it.
  if (words == "score" || words == "finish") {
    score(seat, 3);
    score(holder, 5);
    score("Dobbin", 9);
    score("Bad\xff", 1);
    if (words == "finish") finished(); else scored();
    tell(seat, Json().open('{').key("holder").value(holder_name()).close('}').text);
    return redraw();
  }
  // Keeping: "keep <name> <words>" saves the words under the name, and "kept <name>" reads
  // them back from their second letter on.
  if (words.substr(0, 5) == "keep " || words.substr(0, 5) == "kept ") {
    const auto name = words.substr(5, words.find(' ', 5) - 5);
    Json answer;
    answer.open('{');
    if (words[3] == 'p') {
      answer.key("saved").value(save(name, words.substr(std::min(words.size(), 6 + name.size()))));
    } else {
      char back[64];
      const int got = load(name, 1, back, sizeof back);
      answer.key("got").value(got).key("back").value(std::string_view(back, got < 0 ? 0 : got));
    }
    return tell(seat, answer.close('}').text);
  }
  if (words == "read") {
    char notes[64];
    const int got = read("notes.txt", 2, notes, sizeof notes);
    return tell(seat, Json().open('{').key("got").value(got).key("notes").value(std::string_view(notes, got < 0 ? 0 : got)).close('}').text);
  }
  tell(seat, Json().open('{').key("echo").value(words).key("list").open('[').value(1).value("two\n\"").close(']').close('}').text);
}

KNOB_EXPORT(woke) void woke() { log("woke at " + std::to_string(static_cast<int>(now()))); }

KNOB_EXPORT(draw) void draw() {
  ++drawn;
  fill(rgb(0, 0, 255));
  rect(10, 20, 30, 40, rgb(255, 0, 0));
  disc(180, 180, 5, white);
  text(Font::large, "Hi", 180, 100, white);
  static const uint16_t block[4] = {0x1234, 0x5678, 0x9abc, 0xdef0};
  pixels(300, 300, 2, 2, block);
  leaderboard(200, 290, white, rgb(255, 0, 0));
  log("drawn " + std::to_string(drawn) + " width " + std::to_string(text_width(Font::large, "Hi")) + " ascent " +
      std::to_string(font_ascent(Font::large)) + " line " + std::to_string(font_line(Font::large)));
}
