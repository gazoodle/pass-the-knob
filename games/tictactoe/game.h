// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of tic-tac-toe, and how the knob plays it. Portable C++ with nothing of the knob in
// it, so game_test.cpp tests it on a computer. main.cpp is the module that puts it on the dial.
#pragma once
#include <array>
#include <cstdint>

namespace tictactoe {

enum class Mark : uint8_t { none, you, knob };

// The cells are numbered 0 to 8, row by row from the top left. These are the eight lines.
inline constexpr int lines[8][3] = {{0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {0, 3, 6}, {1, 4, 7}, {2, 5, 8}, {0, 4, 8}, {2, 4, 6}};

struct Game {
  std::array<Mark, 9> cells{};

  // Which of the lines has been made, or -1.
  int won() const {
    for (int line = 0; line < 8; ++line) {
      const Mark first = cells[lines[line][0]];
      if (first != Mark::none && first == cells[lines[line][1]] && first == cells[lines[line][2]]) return line;
    }
    return -1;
  }
  int taken() const {
    int count = 0;
    for (const Mark mark : cells) count += mark != Mark::none;
    return count;
  }
  bool over() const { return won() >= 0 || taken() == 9; }

  // Puts a mark in a cell. False, with nothing changed, if the game is over or the cell is taken.
  bool take(int cell, Mark mark) {
    if (over() || cell < 0 || cell > 8 || cells[cell] != Mark::none) return false;
    cells[cell] = mark;
    return true;
  }

  // Where the knob goes next: the cell that wins if there is one, then the cell that stops you
  // winning, then the centre, and otherwise whichever free cell `chance` picks. It never looks
  // further ahead than that, so it can be beaten by making two lines at once. -1 if none is free.
  int reply(uint32_t chance) const {
    for (const Mark mark : {Mark::knob, Mark::you})
      for (const auto &line : lines) {
        int held = 0, free = -1;
        for (const int cell : line) {
          if (cells[cell] == mark) ++held;
          else if (cells[cell] == Mark::none) free = cell;
        }
        if (held == 2 && free >= 0) return free;
      }
    if (cells[4] == Mark::none) return 4;

    const int left = 9 - taken();
    if (left == 0) return -1;
    int pick = static_cast<int>(chance % static_cast<uint32_t>(left));
    for (int cell = 0; cell < 9; ++cell)
      if (cells[cell] == Mark::none && pick-- == 0) return cell;
    return -1;
  }
};

}  // namespace tictactoe
