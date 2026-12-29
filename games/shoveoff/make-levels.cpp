// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Makes Shove Off's levels and prints them as levels.h. The first few are written by hand,
// to teach one thing each. The rest are boards made at random, a tier at a time, each tier
// with more on the board than the last. Every board is solved (solve.h), one that can't be
// done is thrown away, and of each tier's boards some that take the tier's number of moves
// are kept, easiest first. The same seed gives the same levels.
//
//   clang++ -std=c++17 -O2 games/shoveoff/make-levels.cpp -o /tmp/make-levels
//   /tmp/make-levels > games/shoveoff/levels.h
#include <algorithm>
#include <cstdio>
#include <random>
#include <set>
#include "solve.h"

using namespace shoveoff;

namespace {

// What teaches the game: push one out, turn a corner, two colours, something in the way.
const char *const taught[] = {
    "5 a1211 E21a",
    "5 a1311 N31a",
    "5 a0121 b3312 E11a S31b",
    "5 a0211 o2211 E21a",
    "5 a0012 b3321 x0311 x2311 S11a W21b",
    "5 a1122 o3112 b0411 E12a N21b",
};

// A tier: how many of each thing a board has (few crates, because each one that slides
// multiplies the boards to be looked at, and a rock doesn't), the fewest and the most moves a board of it
// may take, and how many are kept. The moves are what makes it a level for a child of seven
// to begin on (owner, 2026-12-29): the hardest boards of a tier are far harder than these.
struct Tier {
  int coloured, crates, rocks, colours, fewest, most, keep;
};
const Tier tiers[] = {
    {2, 1, 1, 2, 3, 5, 6}, {3, 1, 1, 3, 5, 7, 7}, {3, 2, 2, 3, 6, 9, 7}, {4, 1, 3, 4, 8, 11, 7}, {5, 1, 3, 4, 9, 14, 7},
};
constexpr int tries = 300;        // Boards dealt for a tier.
constexpr size_t search = 200000;  // Boards looked at to solve one. One that needs more is thrown away.

constexpr int size = 5;
// The shapes a piece may be, the small ones oftener.
constexpr int shapes[][2] = {{1, 1}, {1, 1}, {2, 1}, {1, 2}, {2, 1}, {1, 2}, {3, 1}, {1, 3}, {2, 2}};

std::mt19937 dice(20261229);
int any(int below) { return static_cast<int>(dice() % below); }

std::string line(const Board &board, int par) {
  std::string out = std::to_string(board.size);
  for (const Piece &piece : board.pieces) {
    out += ' ';
    out += piece.kind == crate ? 'o' : piece.kind == rock ? 'x' : static_cast<char>('a' + piece.kind);
    out += std::to_string(piece.x) + std::to_string(piece.y) + std::to_string(piece.wide) + std::to_string(piece.high);
  }
  for (const Gate &gate : board.gates) {
    out += ' ';
    out += "NESW"[static_cast<int>(gate.side)];
    out += std::to_string(gate.from) + std::to_string(gate.length);
    out += static_cast<char>('a' + gate.colour);
  }
  return out + " =" + std::to_string(par);
}

// A board at random, or an empty one if its pieces couldn't be placed.
Board dealt(const Tier &tier) {
  Board board;
  board.size = size;

  // A gate for each colour, no two on the same cells of a side.
  for (int colour = 0; colour < tier.colours; ++colour) {
    for (int attempt = 0; attempt < 20; ++attempt) {
      Gate gate{static_cast<Way>(any(4)), 0, 1 + any(2), colour};
      gate.from = any(size - gate.length + 1);
      bool clear = true;
      for (const Gate &other : board.gates) clear = clear && (other.side != gate.side || gate.from + gate.length <= other.from || other.from + other.length <= gate.from);
      if (!clear) continue;
      board.gates.push_back(gate);
      break;
    }
  }
  if (static_cast<int>(board.gates.size()) != tier.colours) return {};

  const auto place = [&](int kind, int wide, int high) {
    for (int attempt = 0; attempt < 40; ++attempt) {
      board.pieces.push_back({kind, any(size - wide + 1), any(size - high + 1), wide, high});
      if (board.sound()) return true;
      board.pieces.pop_back();
    }
    return false;
  };
  for (int rocks = 0; rocks < tier.rocks; ++rocks)
    if (!place(rock, 1, 1)) return {};
  for (int coloured = 0; coloured < tier.coloured; ++coloured) {
    // A shape its gate is wide enough for: a piece never turns, so any other could never leave.
    const Gate &gate = board.gates[coloured % tier.colours];
    const int *shape = shapes[any(std::size(shapes))];
    while (shape[level(gate.side) ? 1 : 0] > gate.length) shape = shapes[any(std::size(shapes))];
    if (!place(gate.colour, shape[0], shape[1])) return {};
  }
  for (int crates = 0; crates < tier.crates; ++crates) {
    const int *shape = shapes[any(std::size(shapes))];
    if (!place(crate, shape[0], shape[1])) return {};
  }
  return board;
}

}  // namespace

int main() {
  std::vector<std::string> levels;
  for (const char *const hand : taught) {
    const Board board = Board::of(hand);
    const int par = fewest(board);
    if (par < 0) return std::fprintf(stderr, "make-levels: a taught level can't be done: %s\n", hand), 1;
    levels.push_back(line(board, par));
  }

  for (const Tier &tier : tiers) {
    // The boards of this tier by how many moves they take, each kept once.
    std::set<std::pair<int, std::string>> found;
    int dealt_boards = 0, solved = 0, hardest = 0;
    for (int attempt = 0; attempt < tries; ++attempt) {
      const Board board = dealt(tier);
      const int par = board.size ? fewest(board, search) : -1;
      dealt_boards += board.size > 0, solved += par > 0, hardest = std::max(hardest, par);
      if (par >= tier.fewest && par <= tier.most) found.insert({par, line(board, par)});
    }
    std::fprintf(stderr, "make-levels: %d dealt, %d solved, the hardest in %d moves\n", dealt_boards, solved, hardest);
    if (static_cast<int>(found.size()) < tier.keep) return std::fprintf(stderr, "make-levels: a tier made too few boards\n"), 1;

    // Some from all along them, easiest first.
    const std::vector<std::pair<int, std::string>> all(found.begin(), found.end());
    for (int kept = 0; kept < tier.keep; ++kept) levels.push_back(all[kept * (all.size() - 1) / (tier.keep - 1)].second);
    std::fprintf(stderr, "make-levels: %d coloured, %d crates, %d rocks: %zu boards of %d to %d moves\n", tier.coloured, tier.crates, tier.rocks, all.size(), tier.fewest, tier.most);
  }

  std::printf("// Copyright (c) 2026 Gazoodle\n// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0\n//\n");
  std::printf("// Shove Off's levels, easiest first, as Board::of() in game.h reads them. make-levels.cpp\n// wrote this: change that and run it again, and never this.\n#pragma once\n\n");
  std::printf("namespace shoveoff {\n\ninline constexpr const char *levels[] = {\n");
  for (const std::string &level : levels) std::printf("    \"%s\",\n", level.c_str());
  std::printf("};\n\n}  // namespace shoveoff\n");
}
