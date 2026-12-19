// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Starts With…'s dial: what main.cpp draws on the knob's screen. It is part of main.cpp,
// included at the end of its unnamed namespace, so that it sees the game as main.cpp keeps it.
#pragma once

// The letter the whirl shows at one of its steps: in no order, and never the same twice
// running. It was the letters in order, which the owner saw as A to Z (2026-12-16).
char whirled(int64_t step) {
  const auto at = [](int64_t of) {
    uint32_t mixed = static_cast<uint32_t>(of) * 2654435761u;
    mixed ^= mixed >> 15;
    return (mixed * 2246822519u >> 16) % letters.size();
  };
  const size_t here = at(step);
  return letters[here == at(step - 1) ? (here + 1) % letters.size() : here];
}

// The round's letter on an ivory tile, as in a word game, so that an "O" inside the ring of
// the time is not taken for a clock (owner, 2026-12-15). The whirl's letters are fainter.
// ponytail: the paint is flat black, because text is drawn in one colour. A sheen across it,
// as the pages have, needs the letter handed over as pixels.
void tile(char letter, bool settled) {
  constexpr int size = 124, left = middle - size / 2, top = 96, corner = 14;
  const auto rounded = [&](int down, Colour colour) {
    rect(left + corner, top + down, size - 2 * corner, size, colour);
    rect(left, top + down + corner, size, size - 2 * corner, colour);
    for (const int x : {left + corner, left + size - corner - 1})
      for (const int y : {top + down + corner, top + down + size - corner - 1}) disc(x, y, corner, colour);
  };
  rounded(5, ivory_edge);  // The tile's thickness, below it.
  rounded(0, ivory);
  // The letter is cut into the tile and painted: the cut's upper edge is in shadow and its
  // lower edge catches the light, with the paint between them (owner, 2026-12-16).
  const std::string cut(1, letter);
  constexpr int baseline = top + size / 2 + 34;
  text(Font::poster, cut, middle - 1, baseline - 2, ivory_edge);
  text(Font::poster, cut, middle + 1, baseline + 2, ivory_lit);
  text(Font::poster, cut, middle, baseline, settled ? ink : ink_faint);
}

// The names of those whose mark for the question being marked is this, as many as fit.
std::string named(Mark wanted, Font font, int room) {
  std::string names;
  for (int seat = 0; seat < game.count(); ++seat)
    if (mark(seat) == wanted) names += (names.empty() ? "" : ", ") + seat_name(seat);
  return fit(font, names, room);
}

void draw_menu() {
  const std::vector<Item> lines = items();
  int row = middle - static_cast<int>(lines.size() - 1) * 23 + 9;
  for (int line = 0; line < static_cast<int>(lines.size()); ++line, row += 46)
    text(line == menu ? Font::large : Font::plain, lines[line].first, middle, row, line == menu ? gold : faint);
  text(Font::fine, "Twist to choose, tap to do it", middle, 330, faint);
}

// The question being marked, and where the marking has got to.
void draw_question() {
  text(Font::fine, "Round " + std::to_string(game.round()) + ", question " + std::to_string(game.question() + 1) + " of " + std::to_string(game.length().questions), middle, 40, faint);
  const std::string words = ask(game.question()) + ": " + game.letter();
  const Font font = largest({Font::reading, Font::note, Font::small}, words, 250);
  text(font, fit(font, words, 250), middle, 72, faint);
}

// What the dial shows.
void paint() {
  fill(ground);
  if (menu >= 0) return draw_menu();

  switch (game.phase()) {
    case Phase::sides: {
      text(Font::heading, title, middle, 84, gold);
      if (asks.empty()) {
        text(Font::small, "This game's questions\nare missing from its pack", middle, 160, white);
        text(Font::plain, "Hold to leave", middle, 300, faint);
        break;
      }
      const Length &length = game.length();
      text(Font::body, std::to_string(game.count()) + " at the table", middle, 140, white);
      text(Font::note, std::string(length.rounds == long_game.rounds ? "A long game: " : "A short game: ") + std::to_string(length.rounds) + " rounds of " + std::to_string(length.questions), middle, 178, faint);
      text(Font::reading, "Sides and the length are\nchosen by the marshal", middle, 214, faint);
      if (game.can_start()) text(Font::body, go_words("Tap to start"), middle, 288, white);
      else text(Font::small, "It takes two to play", middle, 286, faint);
      text(Font::fine, "Hold to leave", middle, 322, faint);
      break;
    }

    case Phase::spin: {
      if (game.spoken()) {
        text(Font::body, "Take turns aloud", middle, 108, white);
        text(Font::small, "One minute", middle, 158, faint);
        text(Font::body, "Spin for a letter", middle, 226, gold);
        text(Font::reading, "Hold to leave", middle, 292, faint);
        break;
      }
      if (passing) break;  // The engine draws this one.
      const std::string spinner = seat_name(game.spinner());
      const Font font = largest({Font::reading, Font::note, Font::small, Font::body, Font::large, Font::title}, spinner, 290);
      text(Font::small, "Round " + std::to_string(game.round() + 1) + " of " + std::to_string(game.length().rounds), middle, 70, faint);
      text(font, fit(font, spinner, 290), middle, 150, gold);
      text(Font::heading, "Spin the knob", middle, 226, white);
      text(Font::fine, "Hold for the menu", middle, 322, faint);
      break;
    }

    case Phase::countdown: {
      // The letters whirl past, and then the round's own stands for the last three seconds.
      const bool still = settled();
      text(Font::small, "Starts with", middle, 74, faint);
      tile(still ? game.letter() : whirled(now() / whirl_ms), still);
      if (still) text(Font::heading, std::to_string((game.go_at() - now() + 999) / 1000), middle, 292, white);
      break;
    }

    case Phase::writing: {
      if (game.spoken()) {
        const int seconds = static_cast<int>((game.ends_at() - now() + 999) / 1000);
        ring(seconds, spoken_ms / 1000, seconds <= 10 ? urgent : gold, dim);
        text(Font::note, std::to_string(seconds) + "s    Score " + std::to_string(game.total()), middle, 56, faint);
        text(Font::giant, std::string(1, game.letter()), middle, 144, gold);
        text_centred(block({Font::reading, Font::note, Font::small, Font::body}, ask(game.question()), 270, 90), middle, 200, white);
        text(Font::small, skip ? "Tap to skip" : "Tap to score", middle, 278, skip ? urgent : good);
        text(Font::reading, skip ? "Twist right to undo" : "Twist left to skip", middle, 307, faint);
        break;
      }
      constexpr int dots = 60;
      const int left = static_cast<int>((game.ends_at() - now() + 999) / 1000);
      ring(static_cast<int>((game.ends_at() - now()) * dots / writing_ms), dots, left <= 10 ? urgent : gold, dim);
      text(Font::small, "Starts with", middle, 74, faint);
      tile(game.letter(), true);
      text(Font::body, std::to_string(left / 60) + ":" + (left % 60 < 10 ? "0" : "") + std::to_string(left % 60), middle, 268, left <= 10 ? urgent : white);
      if (game.all_done()) text(Font::note, "Everyone has finished", middle, 300, left % 2 ? good : white);
      else text(Font::note, std::to_string(game.filled()) + " of " + std::to_string(game.count() * game.length().questions) + " answered", middle, 300, faint);
      text(Font::fine, "Hold for the menu", middle, 326, faint);
      break;
    }

    case Phase::marking: {
      draw_question();
      // The time, of the vote or of the wait to read, round the edge.
      constexpr int dots = 60;
      const Dispute *asked = game.dispute();
      const int64_t ends = asked ? game.vote_ends() : game.review_ends(), whole = asked ? vote_ms : review_ms;
      if (ends > now()) ring(static_cast<int>((ends - now()) * dots / whole), dots, gold, dim);

      if (!asked) {
        // Nothing to decide: what the question is worth as it stands, and on to the next once
        // there has been time to read it.
        int points = 0;
        for (int seat = 0; seat < game.count(); ++seat) points += mark(seat) == Mark::valid;
        text(Font::giant, std::to_string(points), middle, 162, gold);
        text(Font::small, points == 1 ? "gets a point, as it stands" : "get a point, as it stands", middle, 194, faint);
        const std::string same = named(Mark::same, Font::reading, 320 - text_width(Font::reading, "The same: "));
        if (!same.empty()) text(Font::reading, "The same: " + same, middle, 228, urgent);
        if (ends > now()) text(Font::body, "Give them a moment", middle, 276, faint);
        else text(Font::body, game.question() + 1 < game.length().questions ? "Tap for the next" : "Tap to finish the round", middle, 276, white);
        text(Font::fine, "Challenge an answer on your phone", middle, 310, faint);
        break;
      }
      // One answer, and whether it will do; or two, and whether they are the same. The votes
      // are counted as they come.
      const auto line = [](int seat, int y) {
        const std::string words = seat_name(seat) + ": " + answer(seat);
        const Font font = largest({Font::reading, Font::note, Font::small, Font::body, Font::large}, words, 290);
        text(font, fit(font, words, 290), middle, y, white);
      };
      if (asked->same) {
        line(asked->by, 122);
        text(Font::fine, "the same as", middle, 150, faint);
        line(asked->about, 184);
      } else {
        line(asked->about, 150);
        text(Font::fine, "Challenged by " + fit(Font::fine, seat_name(asked->by), 180), middle, 190, faint);
      }
      const auto [yes, no] = game.tally();
      text(Font::body, (asked->same ? "Same " : "Allow ") + std::to_string(yes), middle - 72, 250, good);
      text(Font::body, (asked->same ? "Different " : "Disallow ") + std::to_string(no), middle + 72, 250, urgent);
      text(Font::note, "Vote on your phones", middle, 292, white);
      break;
    }

    case Phase::marked: {
      const bool last = game.round() == game.length().rounds;
      text(Font::small, "Round " + std::to_string(game.round()) + " of " + std::to_string(game.length().rounds), middle, 96, faint);
      text(Font::heading, "Marked", middle, 164, gold);
      text(Font::body, go_words(last ? "Tap for the scores" : "Tap for the next spin"), middle, 244, white);
      text(Font::fine, "Hold for the menu", middle, 322, faint);
      break;
    }

    // The final scores are the engine's leaderboard, as every game's are.
    case Phase::finished:
      if (game.spoken()) {
        text(Font::body, "Round over", middle, 92, white);
        text(Font::giant, std::to_string(game.total()), middle, 182, gold);
        text(Font::small, "Tap to play again", middle, 258, white);
        text(Font::reading, "Hold to leave", middle, 296, faint);
        break;
      }
      text(Font::plain, "Final scores", middle, 46, faint);
      leaderboard(66, 266, white, gold);
      text(Font::body, go_words("Tap to play again"), middle, 296, white);
      text(Font::plain, "Hold to leave", middle, 326, faint);
      break;
  }
}
