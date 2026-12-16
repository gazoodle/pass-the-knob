// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Scores, which the engine keeps for every game: the leaderboard of the game being played,
// and the evening's, across games. They are here and not in each game because three games
// each kept their own, and only the engine can keep an evening's.
//
// A game reports everyone's points and then says they are reported (Console::score() and
// scored()), which makes them its board, best first. Each is a seat, whoever holds the knob,
// who has a place though they have no phone, or an entrant the game made up, such as one of
// the horse race's spare horses. Two seats may be reported as a pair, which is one row on the
// board and one place, with a medal for each of them. When the game says the scores are final,
// the first three places get a gold, a silver and a bronze for the evening. The evening is ranked by medals
// because one game's points don't compare with another's. A made-up entrant is on the game's
// board and gets no medal. The evening is forgotten when the table empties.
//
// The phones are told both, as JSON (web/table.js hands it to the page as `leaderboard`):
//   {"board": [{"who": 0, "name": "...", "points": 3}, ...], "final": false,
//    "evening": [{"who": 0, "name": "...", "gold": 1, "silver": 0, "bronze": 0}, ...]}
// where `who` is a seat, -1 for whoever holds the knob or -2 for a made-up entrant. A pair's
// row has `also` after `who`, the other seat, and both names as its name.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>
#include "canvas.h"
#include "font.h"
#include "quoted.h"

namespace engine {

class Scores {
 public:
  static constexpr int knob = -1, spare = -2;  // Who an entry is, where it is not a seat.
  static constexpr int alone = -3;             // Who else it is, where it is not a pair.
  static constexpr int left = -4;              // Who has medals, where their seat was taken away.
  // The most entries a game's board takes: the table, the knob and a field of spares. A game
  // arrives over the air, so what it may make the knob keep has a limit.
  static constexpr size_t most = 32;

  struct Entry {
    int who;
    std::string name;
    int points;
    int also;                   // The other of a pair, or `alone`.
    std::string own, partner;   // And each one's own name, for their medals.
  };
  struct Medals {
    int who;
    std::string name;
    int gold = 0, silver = 0, bronze = 0;
  };

  // Console::score() and scored().
  void score(int who, std::string_view name, int points) {
    if (reported_.size() < most) reported_.push_back({who, std::string(name), points, alone, "", ""});
  }
  void score_pair(int one, std::string_view one_name, int other, std::string_view other_name, int points) {
    if (reported_.size() >= most) return;
    reported_.push_back({one, std::string(one_name) + " & " + std::string(other_name), points, other, std::string(one_name), std::string(other_name)});
  }
  void scored(bool final) {
    // Those level stay in the order the game gave them.
    std::stable_sort(reported_.begin(), reported_.end(), [](const Entry &one, const Entry &other) { return one.points > other.points; });
    board_ = std::exchange(reported_, {});
    final_ = final;
    changed_ = true;
    if (final) award();
  }

  // The game has ended, and its board with it. The evening stays.
  void forget_game() {
    reported_.clear();
    if (board_.empty() && !final_) return;
    board_.clear();
    final_ = false;
    changed_ = true;
  }
  // The marshal put a name right (table.h): the evening's medals follow it.
  void renamed(int seat, std::string_view name) {
    for (Medals &medals : evening_)
      if (medals.who == seat) medals.name = name, changed_ = true;
  }
  // The marshal took a seat away, and the seats after it moved down by one. Whoever was in it
  // keeps their medals, as someone who has left.
  void unseated(int seat) {
    for (Medals &medals : evening_)
      if (medals.who >= seat) medals.who = medals.who == seat ? left : medals.who - 1, changed_ = true;
  }
  // The table has emptied.
  void forget_evening() {
    forget_game();
    if (evening_.empty()) return;
    evening_.clear();
    changed_ = true;
  }

  const std::vector<Entry> &board() const { return board_; }      // Best first.
  bool final() const { return final_; }
  const std::vector<Medals> &evening() const { return evening_; }  // Best first.

  // Whether anything has changed since this was last asked, so the phones are told once.
  bool take_changed() { return std::exchange(changed_, false); }

  std::string json() const {
    std::string json = "{\"board\":[";
    for (const Entry &entry : board_)
      json += (json.back() == '[' ? "{\"who\":" : ",{\"who\":") + std::to_string(entry.who) +
              (entry.also == alone ? "" : ",\"also\":" + std::to_string(entry.also)) + ",\"name\":" + quoted(entry.name) +
              ",\"points\":" + std::to_string(entry.points) + "}";
    json += std::string("],\"final\":") + (final_ ? "true" : "false") + ",\"evening\":[";
    for (const Medals &medals : evening_)
      json += (json.back() == '[' ? "{\"who\":" : ",{\"who\":") + std::to_string(medals.who) + ",\"name\":" + quoted(medals.name) +
              ",\"gold\":" + std::to_string(medals.gold) + ",\"silver\":" + std::to_string(medals.silver) +
              ",\"bronze\":" + std::to_string(medals.bronze) + "}";
    return json + "]}";
  }

 private:
  // Medals for the first three places on the board. Those level share a medal, and the next
  // takes the place they would have had: two golds are followed by a bronze. A pair is one
  // place, and each of the two has its medal. Nothing is won with no points.
  void award() {
    int place = 0, people = 0, last = 0;
    for (const Entry &entry : board_) {
      if (entry.who == spare || entry.points <= 0) continue;
      ++people;
      if (entry.points != last) place = people;
      last = entry.points;
      if (place > 3) break;

      const std::pair<int, const std::string &> winners[] = {{entry.who, entry.also == alone ? entry.name : entry.own}, {entry.also, entry.partner}};
      for (const auto &[who, name] : winners) {
        if (who == alone) continue;
        auto found = std::find_if(evening_.begin(), evening_.end(), [who = who](const Medals &medals) { return medals.who == who; });
        if (found == evening_.end()) found = evening_.insert(evening_.end(), Medals{who, name});
        found->name = name;  // Whoever holds the knob may have been named since.
        ++(place == 1 ? found->gold : place == 2 ? found->silver : found->bronze);
      }
    }
    std::stable_sort(evening_.begin(), evening_.end(), [](const Medals &one, const Medals &other) {
      return std::tie(one.gold, one.silver, one.bronze) > std::tie(other.gold, other.silver, other.bronze);
    });
  }

  std::vector<Entry> reported_;  // What the game has reported since it last said scored().
  std::vector<Entry> board_;
  bool final_ = false;
  std::vector<Medals> evening_;
  bool changed_ = false;
};

// The leaderboards as the dial shows them: rows between `top` and `bottom`, each centred, as
// many as fit. The game or the page draws its own title and hint around them.
// ponytail: the rows that don't fit are left off. Every phone's page shows them all.
namespace leaderboard {

inline constexpr int pitch = 30;
inline constexpr Colour gold = rgb(255, 196, 64), silver = rgb(200, 206, 216), bronze = rgb(205, 127, 50);

// How wide the round glass is for a row of text whose top is at `top`, less a margin. The
// glass is narrowest at whichever edge of the row is further from the middle.
inline int room(int top) {
  const double half = screen_size / 2.0, off = std::max(std::abs(top - half), std::abs(top + pitch - half));
  return off >= half ? 0 : static_cast<int>(2 * std::sqrt(half * half - off * off)) - 28;
}

// The start of the text that fits in `width`, cut between characters and never inside one.
inline std::string fitted(const Font &font, std::string text, int width) {
  while (!text.empty() && Canvas::width(font, text) > width) {
    while (!text.empty() && (static_cast<unsigned char>(text.back()) & 0xC0) == 0x80) text.pop_back();
    if (!text.empty()) text.pop_back();
    while (!text.empty() && text.back() == ' ') text.pop_back();
  }
  return text;
}

// A pair's two names in `width`: whole if they fit, and otherwise the longer cut, or both, so
// that neither is lost.
inline std::string fitted_pair(const Font &font, const std::string &one, const std::string &other, int width) {
  const int names = width - Canvas::width(font, " & "), half = names / 2;
  const int first = std::max(half, names - Canvas::width(font, other)), second = std::max(half, names - Canvas::width(font, one));
  return fitted(font, one, first) + " & " + fitted(font, other, second);
}

// A game's board: each name and its points. Whoever is first, and anyone level with them, is
// in the `leader` colour.
inline void draw_board(Canvas &canvas, const Scores &scores, int top, int bottom, Colour colour, Colour leader) {
  const std::vector<Scores::Entry> &board = scores.board();
  for (size_t row = 0; row < board.size() && top + static_cast<int>(row + 1) * pitch <= bottom; ++row) {
    const int baseline = top + static_cast<int>(row) * pitch + plain_font.ascent;
    const std::string points = "  " + std::to_string(board[row].points);
    const int width = room(top + static_cast<int>(row) * pitch) - Canvas::width(plain_font, points);
    const std::string name = board[row].also == Scores::alone ? fitted(plain_font, board[row].name, width) : fitted_pair(plain_font, board[row].own, board[row].partner, width);
    canvas.text(plain_font, name + points, screen_size / 2, baseline, board[row].points == board[0].points ? leader : colour);
  }
}

// The evening: each name, then a disc for each kind of medal they have with how many on it.
inline void draw_evening(Canvas &canvas, const Scores &scores, int top, int bottom, Colour colour) {
  constexpr int radius = 11, gap = 6, step = 2 * radius + gap;
  const std::vector<Scores::Medals> &evening = scores.evening();
  for (size_t row = 0; row < evening.size() && top + static_cast<int>(row + 1) * pitch <= bottom; ++row) {
    const Scores::Medals &medals = evening[row];
    const int baseline = top + static_cast<int>(row) * pitch + plain_font.ascent;
    const std::pair<int, Colour> kinds[] = {{medals.gold, gold}, {medals.silver, silver}, {medals.bronze, bronze}};
    const int discs = static_cast<int>(std::count_if(std::begin(kinds), std::end(kinds), [](const auto &kind) { return kind.first > 0; }));

    const std::string name = fitted(plain_font, medals.name, room(top + static_cast<int>(row) * pitch) - discs * step);
    const int named = Canvas::width(plain_font, name);
    int x = screen_size / 2 - (named + discs * step) / 2;
    canvas.text(plain_font, name, x + named / 2, baseline, colour);
    x += named + gap + radius;
    for (const auto &[count, metal] : kinds) {
      if (count == 0) continue;
      canvas.disc({x, baseline - 7}, radius, metal);
      canvas.text(fine_font, std::to_string(count), x, baseline - 3, black);
      x += step;
    }
  }
}

}  // namespace leaderboard

}  // namespace engine
