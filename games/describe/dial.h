// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Round the Houses's dial: what main.cpp draws on the knob's screen. It is part of main.cpp,
// included at the end of its unnamed namespace, so that it sees the game as main.cpp keeps it.
#pragma once

// The word, as large as it goes in three lines or fewer, about the middle of the glass and
// clear of what is above and below it.
void draw_word() {
  constexpr int room = 268, most_lines = 3, tallest = 144;
  for (const Font font : {Font::banner, Font::title, Font::heading, Font::large, Font::body}) {
    std::string lines, line;
    int count = 1;
    bool fits = true;
    for (size_t at = 0; at < word.size();) {
      const size_t end = std::min(word.find(' ', at), word.size());
      const std::string next = word.substr(at, end - at), longer = line.empty() ? next : line + " " + next;
      if (text_width(font, longer) <= room) {
        line = longer;
      } else {
        fits = fits && !line.empty() && text_width(font, next) <= room;
        lines += line + "\n";
        line = next;
        ++count;
      }
      at = end + 1;
    }
    lines += line;
    const int height = count * font_line(font);
    if ((!fits || count > most_lines || height > tallest) && font != Font::body) continue;

    text(font, lines, middle, 176 - height / 2 + font_ascent(font), white);
    return;
  }
}

// The turn's time as a ring of dots round the edge, which go out one by one from the top.
void draw_ring(int left) {
  constexpr int dots = 60;
  ring(left * dots / static_cast<int>(turn_ms / 1000), dots, left <= 10 ? urgent : gold, dim);
}

// What the dial shows.
void paint() {
  fill(ground);

  switch (game.phase()) {
    case Phase::pairing: {
      const Font title = largest({Font::large, Font::heading, Font::title}, "Round the Houses", 290);
      text(title, "Round the Houses", middle, 74, gold);
      if (no_words()) {
        text(Font::small, "This game's words\nare missing from its pack", middle, 160, white);
        text(Font::plain, "Hold to leave", middle, 300, faint);
        break;
      }
      // A row for each pair, and one for those with no partner yet.
      int row = 112;
      for (const Pair &pair : game.pairs()) text(Font::plain, names(Font::plain, pair, 290), middle, row, white), row += 26;
      // Who has no partner, by name if the names fit and by number if they don't.
      std::string alone;
      int lone = 0;
      for (int seat = 0; seat < seats(); ++seat)
        if (game.partner(seat) == nobody && !game.out(seat)) alone += (lone++ ? ", " : "") + seat_name(seat);
      alone = "No partner: " + alone;
      if (text_width(Font::note, alone) > 270) alone = std::to_string(lone) + (lone == 1 ? " has no partner" : " have no partner");
      const bool can_start = game.can_start(seats()), in_pairs = game.in_pairs(seats());
      if (game.pairs().empty()) text(Font::body, can_start ? "Choose partners on your\nphones, or play each\nfor themselves" : "Choose your partners\non your phones", middle, can_start ? 150 : 160, white);
      else if (lone) text(Font::note, alone, middle, row, faint);

      // What a tap would start, which depends on whether everyone has a partner.
      if (can_start && !game.pairs().empty()) text(Font::note, in_pairs ? "In pairs" : "Each for themselves", middle, 266, gold);
      if (can_start) text(Font::body, go_words("Tap to start"), middle, 294, white);
      else text(Font::small, "It takes two to play", middle, 290, faint);
      text(Font::fine, "Hold to leave", middle, 326, faint);
      break;
    }

    case Phase::passing:  // The engine draws this one.
      break;

    case Phase::ready: {
      if (game.shared()) {
        text(Font::small, "60 seconds", middle, 65, faint);
        text(Font::large, game.turn() ? "Swap roles" : "Describe the word", middle, 118, gold);
        text(Font::small, "Keep the screen hidden.\nGive clues without\nsaying the word.", middle, 161, white);
        text(Font::body, "Tap to start", middle, 269, gold);
        text(Font::note, "Hold to leave", middle, 306, faint);
        break;
      }
      const std::string describer = seat_name(game.describer()), guesser = seat_name(game.guesser());
      const Font font = largest({Font::small, Font::body, Font::large, Font::title}, describer, 290);
      const Font second = largest({Font::small, Font::body}, guesser, 300);
      text(Font::small, "Round " + std::to_string(game.round()), middle, 56, faint);
      text(font, fit(font, describer, 290), middle, 122, gold);
      text(Font::small, "describes to", middle, 156, faint);
      text(second, fit(second, guesser, 300), middle, 196, white);
      text(Font::note, "Tap for each one they get", middle, 232, white);
      text(Font::note, "Swipe to skip one, for no points", middle, 254, white);
      text(Font::body, "Tap to start", middle, 296, gold);
      text(Font::fine, std::to_string(turn_ms / 1000) + " seconds" + (easier() ? ", easier words" : ""), middle, 324, faint);
      break;
    }

    case Phase::playing: {
      const int left = game.left(now());
      draw_ring(left);
      text(Font::small, std::string(kinds[word_kind]) + " · " + std::to_string(game.right()) + " right", middle, 62, faint);
      draw_word();
      // The two things to do. A word that has shown a while has the skip pointed out, larger
      // and changing colour each second (owner, 2026-12-16).
      const bool stuck = now() - dealt_at >= stuck_ms;
      text(Font::note, "✔ Tap: got it", middle, 262, white);
      text(stuck ? Font::body : Font::note, "❌ Swipe: skip", middle, stuck ? 292 : 286, !stuck ? white : left % 2 ? gold : urgent);
      text(Font::body, std::to_string(left), middle, 328, left <= 10 ? urgent : gold);
      break;
    }

    case Phase::over: {
      if (game.shared()) {
        text(Font::small, "Time's up", middle, 59, faint);
        text(Font::giant, std::to_string(game.right()), middle, 140, gold);
        text(Font::small, "right this turn", middle, 171, white);
        text(Font::body, "Team total: " + std::to_string(game.points()), middle, 218, white);
        text(Font::body, "Tap to swap roles", middle, 271, gold);
        text(Font::note, "Hold to leave", middle, 308, faint);
        break;
      }
      const std::string side = game.solo() ? fit(Font::plain, seat_name(game.guesser()), 250) : names(Font::plain, game.playing(), 250);
      text(Font::small, "Time's up", middle, 52, faint);
      text(Font::giant, std::to_string(game.right()), middle, 126, gold);
      text(Font::small, "right this turn", middle, 156, faint);
      text(Font::plain, side + "  " + std::to_string(game.points()), middle, 204, white);
      text(Font::body, finishing ? "Tap to finish" : next_describer() != game.describer() ? "Tap to pass it on" : "Tap to go on", middle, 282, white);
      if (!marshalled()) text(Font::fine, finishing ? "Twist back to go on" : "Twist to finish the game", middle, 314, faint);
      break;
    }

    // The final scores are the engine's leaderboard, as every game's are.
    case Phase::finished:
      text(Font::plain, "Final scores", middle, 46, faint);
      leaderboard(66, 266, white, gold);
      text(Font::body, go_words("Tap to play again"), middle, 296, white);
      text(Font::plain, "Hold to leave", middle, 326, faint);
      break;
  }
}
