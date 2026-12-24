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
        break;
      }
      text(Font::body, std::to_string(game.count()) + " at the table", middle, 140, white);
      text(Font::small, std::to_string(game.length()) + " questions", middle, 184, gold);
      text(Font::reading, marshalled() ? "The marshal chooses how many" : "Twist to change how many", middle, 212, faint);
      if (game.count() > 0) go_on("Start", 288);
      else text(Font::small, "Nobody is at the table", middle, 286, faint);
      break;
    }

    case Phase::picking: {
      text(Font::fine, "Round " + std::to_string(game.asked() / round_size + 1) + " of " + std::to_string((game.length() + round_size - 1) / round_size), middle, 44, faint);
      if (game.picker() == on_knob) {
        text(Font::body, "Pick a category", middle, 104, gold);
      } else {
        line({Font::small, Font::body, Font::large}, seat_name(game.picker()), 260, 88, gold);
        text(Font::note, "picks a category", middle, 114, faint);
      }
      std::vector<std::string> titles;
      for (const int each : offer) titles.push_back(categories[each].title);
      picking.draw(titles, chosen, gold);
      if (game.picker() != on_knob && seat_present(game.picker())) text(Font::reading, "or on their phone", middle, 308, faint);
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
      std::vector<std::string> lettered;
      for (int which = 0; which < game.answers(); ++which) lettered.push_back(std::string(1, names[which]) + "  " + answers[which]);
      // Once it is given it can't be changed, so it is words and no longer a chip.
      if (locked) {
        line({Font::note, Font::small, Font::body, Font::large}, lettered[shown], 280, 216, white);
        text(Font::small, "Answer locked in", middle, 262, good);
      } else answering.all(lettered, shown, gold);
      if (game.asked() < game.length())
        text(Font::fine, paused() ? "Break after this" : "Press and hold for the menu", middle, 316, faint);
      break;
    }

    case Phase::reveal: {
      draw_question();
      int got = 0;
      for (int who = on_knob; who < game.count(); ++who) got += game.answer(who) == game.right();
      // The whole rim says how it went for whoever answered on the knob, and the right
      // answer is on a green band with a tick, over theirs in red if it was another.
      const bool answered = game.answered(on_knob), right = answered && game.answer(on_knob) == game.right();
      if (answered || game.picker() == on_knob) ring(60, 60, right ? good : urgent, dim);
      revealing.shown(answers[game.right()], answered && !right ? "You said " + answers[game.answer(on_knob)] : std::string());
      text(Font::small, right ? "You got it!" : answered ? "Not this time" : game.picker() == on_knob ? "Time's up" : got == 0 ? "Nobody got it" : got == 1 ? "1 got it right" : std::to_string(got) + " got it right",
           middle, 262, right ? good : answered || game.picker() == on_knob ? urgent : white);
      if (!active_table()) revealing.chip(game.asked() < game.length() ? "Next question" : "The scores", 300, gold);
      else if (paused()) text(Font::reading, "A break comes next", middle, 300, faint);
      break;
    }

    case Phase::resting:
      text(Font::small, "After question " + std::to_string(game.asked()) + of, middle, 100, faint);
      text(Font::heading, "A break", middle, 164, gold);
      go_on("Carry on", 232);
      text(Font::small, "Press and hold for the menu", middle, 280, faint);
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
      go_on("Play again", 296);
      break;
  }
}
