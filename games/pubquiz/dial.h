// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Pub Quiz's dial: what main.cpp draws on the knob's screen. It is part of main.cpp,
// included at the end of its unnamed namespace, so that it sees the game as main.cpp keeps it.
#pragma once

// Where the round has got to, at the top of the glass, in `room`.
void draw_place(int room) {
  line({Font::fine}, std::to_string(game.number()) + " of " + std::to_string(game.shared() ? shared_size : round_size) + " \xC2\xB7 " + categories[category].title, room, 44, faint);
}

// The question, in the middle of the rows from `top` down for `height`, no wider than `room`,
// in the largest of these fonts that it fits them in.
void draw_question(std::initializer_list<Font> fonts, int top, int height, int room) {
  Font font = *fonts.begin();
  int tall = 0;
  for (const Font each : fonts) {
    const std::string words = wrapped(each, question, room);
    const int lines = static_cast<int>(std::count(words.begin(), words.end(), '\n')) + 1;
    if (each == *fonts.begin() || lines * font_line(each) <= height) font = each, tall = lines * font_line(each);
  }
  text(font, wrapped(font, question, room), middle, top + std::max(height - tall, 0) / 2 + font_ascent(font), white);
}

// How many teams the time that is running still waits for, in words.
std::string waited_for() {
  int waited = 0;
  for (int seat = 0; seat < game.count(); ++seat) waited += game.awaited(seat);
  return waited == 0 ? "Every answer is in" : waited == 1 ? "Waiting for 1 team" : "Waiting for " + std::to_string(waited) + " teams";
}

// What the dial shows.
void paint() {
  fill(ground);

  switch (game.phase()) {
    case Phase::lobby: {
      text(Font::heading, title, middle, 84, gold);
      if (categories.empty()) {
        text(Font::small, "This game's questions\nare missing from its pack", middle, 160, white);
        break;
      }
      const int teams = game.teams();
      text(Font::body, teams == 1 ? "1 team" : std::to_string(teams) + " teams", middle, 140, white);
      text(Font::small, std::to_string(std::max(teams, fewest) * game.length() * round_size) + " questions", middle, 184, gold);
      text(Font::reading, marshalled() ? "The marshal chooses how many" : "Twist to change how many", middle, 212, faint);
      if (teams >= fewest) go_on("Start", 288);
      else text(Font::small, "It takes two teams", middle, 286, faint);
      break;
    }

    case Phase::passing:  // The engine draws this one: the knob on its way.
      break;

    case Phase::picking: {
      // The wheel first, because it paints its ground over where the edge of the option beyond
      // fades out, and the heading is on that (owner, 2026-12-27).
      std::vector<std::string> titles;
      for (const int each : offer) titles.push_back(categories[each].title);
      if (may_end()) titles.push_back("End the quiz here");
      const bool ending = chosen >= static_cast<int>(offer.size());
      picking.draw(titles, chosen, ending ? urgent : gold);
      if (game.shared()) {
        text(Font::body, "Choose a category", middle, 90, gold);
        text(Font::note, "Six questions", middle, 114, faint);
      } else {
        text(Font::fine, "Round " + std::to_string(game.round() + 1) + " of " + std::to_string(game.rounds()), middle, 44, faint);
        line({Font::small, Font::body, Font::large}, seat_name(game.quizmaster()), 260, 88, gold);
        text(Font::note, "chooses a category", middle, 114, faint);
      }
      break;
    }

    case Phase::reading:
      draw_place(200);
      draw_question({Font::reading, Font::note, Font::small, Font::body}, 60, 210, 270);
      way_on(game.shared() ? "The answer" : "Start the clock", 306);
      break;

    case Phase::huddle: {
      const int left = static_cast<int>((game.ends_at() - now() + 999) / 1000), total = huddle_ms / 1000;
      ring(left, total, left <= 5 ? urgent : gold, dim);
      draw_place(180);
      draw_question({Font::reading, Font::note}, 58, 140, 236);
      text(Font::small, "The teams are conferring", middle, 232, gold);
      text(Font::note, waited_for(), middle, 262, white);
      text(Font::reading, "The answer comes next,\nfor you alone", middle, 292, faint);
      break;
    }

    case Phase::clue: {
      const int left = static_cast<int>((game.ends_at() - now() + 999) / 1000), total = clue_ms / 1000;
      ring(left, total, left <= 5 ? urgent : gold, dim);
      text(Font::fine, "For your eyes only", middle, 44, faint);
      text(Font::note, "The answer", middle, 96, faint);
      line({Font::note, Font::small, Font::body, Font::large, Font::heading}, game.right(), 300, 148, gold);
      text(Font::small, "Give a clue", middle, 204, white);
      text(Font::reading, game.answers(game.quizmaster()) ? "Describe it without saying it.\nYour own team can't answer again." : "Describe it without saying it.", middle, 232, faint);
      text(Font::note, waited_for(), middle, 296, white);
      break;
    }

    case Phase::marking: {
      const Game::Ruling ruling = game.pending();
      if (ruling.seat == nobody) break;
      line({Font::reading, Font::note}, "The answer: " + game.right(), 230, 50, gold);
      line({Font::note, Font::small}, seat_name(ruling.seat), 250, 98, faint);
      text(Font::reading, ruling.second ? "said, after the clue" : "said", middle, 120, faint);
      line({Font::note, Font::small, Font::body, Font::large}, ruling.second ? game.second(ruling.seat) : game.first(ruling.seat), 320, 178, white);
      marking.pair("Wrong", "Right", selected ? allowed : -1, urgent, good);
      text(Font::reading, "Is that right?", middle, 296, gold);
      break;
    }

    case Phase::reveal: {
      draw_place(200);
      text(Font::note, "The answer", middle, 96, faint);
      line({Font::note, Font::small, Font::body, Font::large, Font::heading}, game.right(), 300, 148, gold);
      if (game.shared()) {
        marking.pair("Wrong", "Right", selected ? allowed : -1, urgent, good);
        text(Font::small, "Did you get it?", middle, 296, gold);
        break;
      }
      int got = 0;
      for (int seat = 0; seat < game.count(); ++seat) got += game.gained(seat) > 0;
      text(Font::small, got == 0 ? "Nobody got it" : got == 1 ? "1 team got it" : std::to_string(got) + " teams got it", middle, 210, white);
      const bool last = game.number() >= round_size;
      go_on(!last ? "Next question" : game.round() + 1 >= game.rounds() ? "The final scores" : "Pass the knob on", 284);
      break;
    }

    // The final scores are the engine's leaderboard, as every game's are.
    case Phase::finished:
      if (game.shared()) {
        text(Font::body, "You got", middle, 102, faint);
        text(Font::large, std::to_string(game.total()) + " out of " + std::to_string(shared_size), middle, 180, gold);
        way_on("Play again", 262);
        break;
      }
      text(Font::plain, "Final scores", middle, 46, faint);
      leaderboard(66, 266, white, gold);
      if (game.teams() >= fewest) go_on("A rematch", 296);
      else text(Font::small, "It takes two teams", middle, 294, faint);
      break;
  }
}
