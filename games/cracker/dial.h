// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Christmas Cracker's dial: what main.cpp draws on the knob's screen. It is part of main.cpp,
// included at the end of its unnamed namespace, so that it sees the game as main.cpp keeps it.
#pragma once

// What is out, and under it in fainter words how to tell the room.
void heading(std::string_view words, std::string_view how = "") {
  text(Font::small, words, middle, 58, gold);
  if (!how.empty()) text(Font::note, how, middle, 84, faint);
}
// What to do next, in gold at the foot, as every game has it.
void hint(std::string_view words) { text(Font::small, words, middle, 316, gold); }
// What the tap that finishes the something else does.
std::string_view onward() { return game.joking || !game.jokes ? "Tap to pass it on" : "Tap for your joke"; }

// A paper crown: a band, five points cut out of the paper above it, and a fold down each.
void crown(int top) {
  constexpr int points = 5, wide = 28, tall = 30, left = middle - points * wide / 2;
  for (int point = 0; point < points; ++point)
    for (int row = 0; row < tall; ++row) {
      const int half = (row + 1) * wide / (2 * tall);
      rect(left + point * wide + wide / 2 - half, top + row, 2 * half, 1, gold);
      if (!row) disc(left + point * wide + wide / 2, top, 4, gold);
    }
  rect(left, top + tall, points * wide, 14, gold);
  rect(left, top + tall + 9, points * wide, 2, rgb(200, 150, 40));
}

// What the dial shows.
void paint() {
  fill(ground);
  if (playing.began >= 0 && now() < playing.ends && film(playing.film, now() - playing.began)) return;

  if (asking) {
    heading("Christmas Cracker");
    text(Font::large, "Play charades too?", middle, 126, white);
    text(Font::note, "You get up and act out\na film, a book or a song", middle, 158, faint);
    yes_or_no.pair("Yes", "No", charades_in ? 0 : 1, gold, gold);
    text(Font::note, "Hold to leave", middle, 338, faint);
    return hint("Twist to choose, then tap");
  }

  switch (game.out()) {
    case Kind::trivia: {
      heading("A quiz question", "Read it out with the answers");
      text_centred(block({Font::note, Font::small}, first, 264, 72), middle, 134, white);
      if (game.revealed) {
        answered.shown(second);
        return hint(onward());
      }
      int row = 196 + 14 * (4 - static_cast<int>(answers.size()));
      for (const std::string &answer : answers) {
        text(Font::small, answer, middle, row, white);
        row += 28;
      }
      return hint(game.revealed ? onward() : "Tap for the answer");
    }

    case Kind::charade:
    case Kind::describe:
      if (game.out() == Kind::charade) heading("A charade", label);
      else heading("Describe it", "without saying any of the words");
      text_centred(block({Font::small, Font::body, Font::large, Font::heading}, first, 290, 150), middle, 186, white);
      secret.draw(104, 168, blind, gold, faint);
      return hint(secret.hidden() ? "Tap when it's guessed" : "Swipe any way to skip");

    case Kind::joke:
      if (!game.revealed) {
        heading("Your joke", "Read it out and let them guess");
        text_centred(block({Font::small, Font::body, Font::large}, quip, 290, 160), middle, 188, white);
        return hint("Tap for the punchline");
      }
      heading("Your joke");
      text_centred(block({Font::note, Font::small}, quip, 270, 70), middle, 112, faint);
      text_centred(block({Font::small, Font::body, Font::large}, punchline, 300, 120), middle, 220, gold);
      return hint("Tap to pass it on");

    case Kind::crown:
      crown(22);
      text(Font::note, "Read your rule out to the table", middle, 96, faint);
      text(Font::small, "By royal decree…", middle, 124, gold);
      text_centred(block({Font::small, Font::body, Font::large}, first, 296, 110), middle, 196, white);
      text(Font::small, "Until the next crown", middle, 284, faint);
      return hint(onward());

    case Kind::vote:
      heading("Would you rather…?", "Read both out, then count to three");
    {
      // Both are written as large as the longer of them can be, so neither looks the favourite.
      const bool longer = text_width(Font::small, first) >= text_width(Font::small, second);
      const Font font = block({Font::small, Font::body, Font::large}, longer ? first : second, 290, 56).font;
      text(Font::small, "Put one hand up for", middle, 122, gold);
      text_centred(block({font}, first, 290, 52), middle, 152, white);
      text(Font::small, "and two hands for", middle, 204, gold);
      text_centred(block({font}, second, 290, 52), middle, 234, white);
      text(Font::small, "1 … 2 … 3 …", middle, 284, gold);
      return hint(onward());
    }

    case Kind::fish:
      if (!game.revealed) {
        heading("The fortune fish");
        text(Font::large, "Rest the knob on\nyour open palm", middle, 164, white);
        return text(Font::small, "then give it a spin", middle, 250, faint);
      }
      heading("The fortune fish", "Tell the table your fortune");
      text(Font::body, fortunes[fortune].move, middle, 134, faint);
      text(Font::small, "means you are", middle, 166, faint);
      text_centred(block({Font::body, Font::heading, Font::banner}, fortunes[fortune].says, 290, 80), middle, 220, gold);
      return hint(onward());
  }
}
