// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Heads, Bodies and Legs, with nothing of the knob in them, so they are tested
// on this computer (game_test.cpp). main.cpp is the game as the knob runs it, and
// DECISIONS.md says why it is as it is.
//
// It is the folded-paper game. Everyone starts a paper by drawing a head on their phone, and
// the papers move one place round after each part, so that a creature is by three people (or
// by two, taking turns, at a table of two). Whoever draws next is shown only the strip at the
// bottom of the part above. Then each creature is unrolled a part at a time, the table votes
// for the best, and whoever drew its head gets a point.
//
// A drawing is a sketch: text the page makes and reads (web/src/sketch.js). The rules only
// check that it is one and keep it. strokes() reads its lines, for the dial to draw.
#pragma once
#include <algorithm>
#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace bodies {

// The numbers to tune.
inline constexpr int parts = 3;                // A head, a body and legs.
inline constexpr int fewest = 2, most = 12;    // People who draw.
inline constexpr int seconds_a_part = 120;     // How long a part may take.
inline constexpr size_t longest_sketch = 4500; // In characters: 1,500 points of line.

inline constexpr const char *part_names[parts] = {"head", "body", "legs"};
inline constexpr const char *themes[] = {"monster", "animal", "person", "machine"};
inline constexpr int theme_count = sizeof themes / sizeof *themes;

// A sketch is items with a '.' between them, in the 64 characters below. A line is a colour,
// '0' to '7', and then its points, three characters each: 18 bits, of which the upper nine
// are how far across and the lower nine how far down, on a panel 512 by 384. An emoji is 'E'
// and five characters, which only the page reads.
inline constexpr int panel_width = 512, panel_height = 384;
inline constexpr std::string_view alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

// Whether this could be a sketch: short enough, and made of nothing else. What a phone sends
// goes into what every other phone is told, so nothing that isn't is ever kept.
inline bool drawable(std::string_view sketch) {
  return sketch.size() <= longest_sketch &&
         std::all_of(sketch.begin(), sketch.end(), [](char each) { return each == '.' || alphabet.find(each) != std::string_view::npos; });
}

struct Point {
  int x, y;
};
struct Stroke {
  int colour;
  std::vector<Point> points;
};

// A sketch's lines, in the order they were drawn, without its emoji.
inline std::vector<Stroke> strokes(std::string_view sketch) {
  std::vector<Stroke> all;
  for (size_t at = 0; at < sketch.size();) {
    const size_t end = std::min(sketch.find('.', at), sketch.size());
    const std::string_view item = sketch.substr(at, end - at);
    at = end + 1;
    if (item.empty() || item[0] < '0' || item[0] > '7') continue;
    Stroke stroke{item[0] - '0', {}};
    for (size_t point = 1; point + 3 <= item.size(); point += 3) {
      const size_t high = alphabet.find(item[point]), middle = alphabet.find(item[point + 1]), low = alphabet.find(item[point + 2]);
      if (high == std::string_view::npos || middle == std::string_view::npos || low == std::string_view::npos) break;
      const int both = static_cast<int>(high << 12 | middle << 6 | low);
      stroke.points.push_back({both >> 9, std::min(both & 511, panel_height - 1)});
    }
    if (!stroke.points.empty()) all.push_back(std::move(stroke));
  }
  return all;
}

enum class Phase {
  waiting,  // Before the first round.
  drawing,  // Everyone draws the part that is out.
  reveal,   // The creatures are unrolled, one at a time.
  voting,   // The table chooses the best.
  result,   // Whose it was, with the point.
  over,     // The final scores.
};

struct Game {
  Phase phase = Phase::waiting;
  std::vector<int> drawers;                              // The seats that draw this round, in order.
  std::vector<std::array<std::string, parts>> papers;    // A creature for each of them.
  std::vector<bool> drawn;                               // Which drawers have sent the part that is out.
  int part = 0;                                          // The part being drawn.
  int showing = 0, shown = 0;                            // The creature being unrolled, and how many of its parts are out.
  std::map<int, int> votes;                              // A seat's vote, as a paper.
  std::vector<int> winners;                              // The papers with the most votes.
  std::map<int, int> points;                             // By seat, over the rounds.
  int round = 0;
  int theme = 0;

  int count() const { return static_cast<int>(drawers.size()); }
  // Where a seat is among the drawers, or -1.
  int drawer(int seat) const {
    const auto found = std::find(drawers.begin(), drawers.end(), seat);
    return found == drawers.end() ? -1 : static_cast<int>(found - drawers.begin());
  }
  // The seat that draws, or drew, this part of this paper. The head's is whose creature it is.
  int artist(int paper, int of_part) const { return drawers[(paper + of_part) % count()]; }
  // The paper this drawer has for the part that is out.
  int paper_of(int index) const { return ((index - part) % count() + count()) % count(); }
  // Whether this seat still has the part that is out to draw.
  bool owes(int seat) const { return phase == Phase::drawing && drawer(seat) >= 0 && !drawn[drawer(seat)]; }
  int in() const { return static_cast<int>(std::count(drawn.begin(), drawn.end(), true)); }
  bool unrolled() const { return phase == Phase::reveal && shown == parts; }
  // Nobody votes for the creature they started, except at a table of two, where that would
  // leave each of them one creature to choose from.
  bool may_vote(int seat, int paper) const {
    return phase == Phase::voting && seat >= 0 && paper >= 0 && paper < count() && (count() == 2 || artist(paper, 0) != seat);
  }
  int votes_for(int paper) const {
    return static_cast<int>(std::count_if(votes.begin(), votes.end(), [&](const auto &vote) { return vote.second == paper; }));
  }

  // A round begins for these seats, the first twelve of them. False, and nothing begins, with
  // too few. The points are kept from round to round, until over().
  bool begin(const std::vector<int> &seats, int about) {
    if (static_cast<int>(seats.size()) < fewest || (phase != Phase::waiting && phase != Phase::result && phase != Phase::over)) return false;
    if (phase != Phase::result) points.clear(), round = 0;
    drawers.assign(seats.begin(), seats.begin() + std::min<size_t>(seats.size(), most));
    papers.assign(drawers.size(), {});
    drawn.assign(drawers.size(), false);
    for (const int seat : drawers) points.emplace(seat, 0);
    votes.clear(), winners.clear();
    part = showing = shown = 0;
    theme = about;
    ++round;
    phase = Phase::drawing;
    return true;
  }

  // A seat sends the part that is out, once. True if it was taken. The papers move on when
  // the last of them has.
  bool submit(int seat, std::string_view sketch) {
    if (!owes(seat) || !drawable(sketch)) return false;
    papers[paper_of(drawer(seat))][part] = sketch;
    drawn[drawer(seat)] = true;
    if (in() == count()) move_on();
    return true;
  }

  // Time is up: whoever hasn't sent the part has left it blank.
  bool close() {
    if (phase != Phase::drawing) return false;
    move_on();
    return true;
  }

  // The next part of the creature being shown comes out. False once it is all out.
  bool unroll() {
    if (phase != Phase::reveal || shown == parts) return false;
    ++shown;
    return true;
  }

  // On from a creature that is all out: to the next, or to the vote.
  bool next() {
    if (!unrolled()) return false;
    if (++showing < count()) shown = 1;
    else phase = Phase::voting;
    return true;
  }

  // A seat votes, or changes its vote. Anyone at the table may, whether or not they drew.
  bool vote(int seat, int paper) {
    if (!may_vote(seat, paper)) return false;
    votes[seat] = paper;
    return true;
  }

  // The votes are counted. Whoever drew the head of the creature with the most gets a point,
  // and each of them where creatures are level. With no votes, nobody does.
  bool tally() {
    if (phase != Phase::voting) return false;
    int best = 0;
    for (int paper = 0; paper < count(); ++paper) best = std::max(best, votes_for(paper));
    for (int paper = 0; paper < count() && best > 0; ++paper)
      if (votes_for(paper) == best) winners.push_back(paper), ++points[artist(paper, 0)];
    phase = Phase::result;
    return true;
  }

  // The table has had enough, after a round.
  bool finish() {
    if (phase != Phase::result) return false;
    phase = Phase::over;
    return true;
  }

 private:
  void move_on() {
    drawn.assign(drawers.size(), false);
    if (++part < parts) return;
    phase = Phase::reveal;
    showing = 0, shown = 1;
  }
};

}  // namespace bodies
