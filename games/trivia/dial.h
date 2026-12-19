// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Trivia's dial: what main.cpp draws on the knob's screen. It is part of main.cpp,
// included at the end of its unnamed namespace, so that it sees the game as main.cpp keeps it.
#pragma once

// Where the game has got to and the question, at the top of the glass.
void draw_question() {
  line({Font::fine}, std::to_string(game.asked()) + " of " + std::to_string(game.length()) + " \xC2\xB7 " + categories[category].title, 200, 44, faint);
  std::string words = wrapped(Font::note, question, 250);
  const bool small = std::count(words.begin(), words.end(), '\n') > 2;
  if (small) words = wrapped(Font::reading, question, 250);
  text(small ? Font::reading : Font::note, words, middle, small ? 68 : 76, white);
}

// What the dial shows.
void paint() {
  fill(ground);
  const std::string of = " of " + std::to_string(game.length());

  switch (game.phase()) {
    case Phase::lobby: {
      text(Font::heading, title, middle, 84, gold);
      if (categories.empty()) {
        text(Font::small, "This game's questions\nare missing from its pack", middle, 160, white);
        text(Font::plain, "Hold to leave", middle, 300, faint);
        break;
      }
      text(Font::body, std::to_string(game.count()) + " at the table", middle, 140, white);
      text(Font::small, std::to_string(game.length()) + " questions", middle, 184, gold);
      text(Font::reading, marshalled() ? "The marshal chooses how many" : "Twist to change how many", middle, 212, faint);
      if (game.count() > 0) text(Font::body, go_words("Tap to start"), middle, 288, white);
      else text(Font::small, "Nobody is at the table", middle, 286, faint);
      text(Font::fine, "Hold to leave", middle, 322, faint);
      break;
    }

    case Phase::picking: {
      text(Font::fine, "Round " + std::to_string(game.asked() / round_size + 1) + " of " + std::to_string((game.length() + round_size - 1) / round_size), middle, 44, faint);
      if (game.picker() == on_knob) {
        text(Font::body, "Pick a category", middle, 112, gold);
      } else {
        line({Font::small, Font::body, Font::large}, seat_name(game.picker()), 260, 96, gold);
        text(Font::note, "picks a category", middle, 126, faint);
      }
      line({Font::small, Font::body, Font::large, Font::heading}, categories[offer[chosen]].title, 310, 200, white);
      dots(offer.size(), chosen, 232);
      text(Font::reading, "Twist to choose, tap to pick", middle, 282, faint);
      if (game.picker() != on_knob && seat_present(game.picker())) text(Font::fine, "or on their phone", middle, 306, faint);
      break;
    }

    case Phase::ready:  // The engine draws this one: its Get Ready.
      break;

    case Phase::asking: {
      const int left = static_cast<int>((game.ends_at() - now() + 999) / 1000), total = answer_ms / 1000;
      ring(left, total, left <= 5 ? urgent : gold, dim);
      draw_question();
      const bool locked = game.answered(on_knob);
      const int shown = locked ? game.answer(on_knob) : dial;
      disc(middle, 186, 17, colours[shown]);
      text(Font::small, std::string(1, names[shown]), middle, 193, black);
      line({Font::reading, Font::note, Font::small, Font::body}, answers[shown], 300, 236, white);
      dots(game.answers(), shown, 258);
      const bool hint = !browsed && (total - left) % 8 < 3 && left > 5;
      text(Font::small, locked ? "Answer locked in" : hint ? "Twist to browse" : "Tap to answer", middle, 292, locked ? good : gold);
      if (game.asked() < game.length())
        text(Font::fine, paused() ? "Break after this" : "Hold to pause or join", middle, 316, faint);
      break;
    }

    case Phase::reveal: {
      draw_question();
      int got = 0;
      for (int who = on_knob; who < game.count(); ++who) got += game.answer(who) == game.right();
      disc(middle, 186, 17, colours[game.right()]);
      text(Font::small, std::string(1, names[game.right()]), middle, 193, black);
      line({Font::reading, Font::note, Font::small, Font::body}, answers[game.right()], 300, 236, gold);
      if (game.picker() == on_knob)
        text(Font::note, std::to_string(game.points(on_knob)) + " out of " + std::to_string(game.asked()), middle, 270, faint);
      else text(Font::note, got == 0 ? "Nobody got it" : got == 1 ? "1 got it right" : std::to_string(got) + " got it right", middle, 270, faint);
      if (game.answered(on_knob)) {
        const bool right = game.answer(on_knob) == game.right();
        text(Font::small, right ? "You got it!" : "Not this time", middle, 304, right ? good : urgent);
      } else if (game.picker() == on_knob) {
        text(Font::small, "Time's up", middle, 304, urgent);
      } else if (paused()) {
        text(Font::reading, "A break comes next", middle, 302, faint);
      }
      break;
    }

    case Phase::resting:
      text(Font::small, "After question " + std::to_string(game.asked()) + of, middle, 100, faint);
      text(Font::heading, "A break", middle, 164, gold);
      text(Font::body, go_words("Tap to carry on"), middle, 232, white);
      text(Font::small, "Hold for joining codes", middle, 280, faint);
      break;

    // The final scores are the engine's leaderboard, as every game's are.
    case Phase::finished:
      if (game.picker() == on_knob && !active_table()) {
        text(Font::body, "Your score", middle, 104, white);
        text(Font::heading, std::to_string(game.points(on_knob)) + " / " + std::to_string(game.length()), middle, 192, gold);
      } else {
        text(Font::plain, "Final scores", middle, 46, faint);
        leaderboard(66, 266, white, gold);
      }
      text(Font::body, go_words("Tap to play again"), middle, 296, white);
      text(Font::plain, "Hold to leave", middle, 326, faint);
      break;
  }
}
