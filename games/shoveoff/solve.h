// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The fewest moves a board of Shove Off can be done in, found by trying every move from
// every board it can become, nearest first. It is for this computer: make-levels.cpp grades
// its boards with it, and game_test.cpp checks the levels that ship. The knob never runs it.
#pragma once
#include <cstdint>
#include <unordered_set>
#include "game.h"

namespace shoveoff {

// The fewest moves, or -1 if it can't be done, or can't be settled within `most` boards.
// A board has at most ten pieces that move, so that where they all are fits in one number.
inline int fewest(const Board &start, size_t most = 400000) {
  std::vector<int> movers;
  for (size_t which = 0; which < start.pieces.size(); ++which)
    if (start.pieces[which].kind != rock) movers.push_back(static_cast<int>(which));
  if (movers.size() > 10) return -1;

  // Six bits a piece: its cell, or 63 when it has gone. One board is set to each in turn,
  // because a copy of a board for every one of them took a minute a tier.
  Board board = start;
  const auto key = [&] {
    uint64_t packed = 0;
    for (const int which : movers) {
      const Piece &piece = board.pieces[which];
      packed = packed << 6 | (piece.gone ? 63 : static_cast<uint64_t>(piece.y * board.size + piece.x));
    }
    return packed;
  };
  const auto set = [&](uint64_t packed) {
    for (size_t mover = movers.size(); mover-- > 0; packed >>= 6) {
      Piece &piece = board.pieces[movers[mover]];
      const int cell = static_cast<int>(packed & 63);
      piece.gone = cell == 63;
      if (!piece.gone) piece.x = cell % board.size, piece.y = cell / board.size;
    }
  };

  std::unordered_set<uint64_t> seen{key()};
  std::vector<uint64_t> edge{key()}, next;
  for (int moves = 0; !edge.empty(); ++moves) {
    for (const uint64_t from : edge) {
      set(from);
      if (board.done()) return moves;

      // A move is one piece pushed one way, as far as whoever plays likes.
      for (const int which : movers) {
        const Piece was = board.pieces[which];
        for (int way = 0; way < 4; ++way) {
          while (board.push(which, static_cast<Way>(way)) != Moved::no) {
            const uint64_t reached = key();
            if (seen.insert(reached).second) next.push_back(reached);
            if (seen.size() > most) return -1;
            if (board.pieces[which].gone) break;
          }
          board.pieces[which] = was;
        }
      }
    }
    edge.swap(next);
    next.clear();
  }
  return -1;
}

}  // namespace shoveoff
