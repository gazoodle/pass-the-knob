// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The rules of Shove Off (owner, 2026-12-29: DECISIONS.md). A square board of cells holds
// pieces, each a rectangle of whole cells. A piece slides a cell at a time, left, right, up
// or down, into cells that are free. Some pieces are coloured, and a coloured piece leaves
// the board through a gate of its colour in the board's edge, when it is pushed out through
// one that is at least as wide as the piece is. A crate slides and never leaves. A rock
// never moves. A level is done when no coloured piece is left.
//
// Nothing here knows the knob: main.cpp is the dial, make-levels.cpp makes the levels with
// these same rules, and game_test.cpp tests them.
#pragma once
#include <algorithm>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace shoveoff {

inline constexpr int colours = 4;  // How many colours a piece and a gate may be.
inline constexpr int crate = colours, rock = colours + 1;

// The way a piece is pushed, and the side of the board a gate is in.
enum class Way { up, right, down, left };
inline constexpr int across[] = {0, 1, 0, -1}, down[] = {-1, 0, 1, 0};
inline constexpr Way back(Way way) { return static_cast<Way>((static_cast<int>(way) + 2) % 4); }
inline constexpr bool level(Way way) { return way == Way::left || way == Way::right; }

struct Piece {
  int kind = 0;  // A colour from 0, or crate, or rock.
  int x = 0, y = 0, wide = 1, high = 1;
  bool gone = false;  // It has left through its gate.

  bool leaves() const { return kind < colours; }
  bool covers(int column, int row) const { return !gone && column >= x && column < x + wide && row >= y && row < y + high; }
  bool operator==(const Piece &other) const {
    return kind == other.kind && x == other.x && y == other.y && wide == other.wide && high == other.high && gone == other.gone;
  }
};

// A gate: `length` cells of one side of the board, from the cell `from` along it.
struct Gate {
  Way side = Way::up;
  int from = 0, length = 1, colour = 0;
};

enum class Moved { no, slid, left };

struct Board {
  int size = 0;
  std::vector<Piece> pieces;
  std::vector<Gate> gates;
  int par = 0;  // The fewest moves it can be done in, as make-levels found, or 0.

  // A board from its line in levels.h: its size, then a word for each piece and each gate,
  // and "=<par>". A piece is its kind (a to d for a colour, o for a crate, x for a rock),
  // then its column, row, width and height. A gate is its side (N, E, S or W), then where it
  // starts along that side, its length and its colour. An empty board if the line is wrong.
  static Board of(std::string_view line) {
    Board board;
    size_t at = 0;
    const auto digit = [&](size_t where) { return where < line.size() && line[where] >= '0' && line[where] <= '9' ? line[where] - '0' : -1; };

    while (at < line.size()) {
      const size_t end = std::min(line.find(' ', at), line.size());
      const char first = line[at];
      const size_t sides = std::string_view("NESW").find(first);

      if (first == '=') {
        board.par = std::atoi(std::string(line.substr(at + 1, end - at - 1)).c_str());
      } else if (digit(at) >= 0 && end == at + 1) {
        board.size = digit(at);
      } else if (sides != std::string_view::npos && end == at + 4) {
        board.gates.push_back({static_cast<Way>(sides), digit(at + 1), digit(at + 2), line[at + 3] - 'a'});
      } else if (end == at + 5) {
        const int kind = first == 'o' ? crate : first == 'x' ? rock : first - 'a';
        board.pieces.push_back({kind, digit(at + 1), digit(at + 2), digit(at + 3), digit(at + 4)});
      } else {
        return {};
      }
      at = end + 1;
    }
    return board.sound() ? board : Board{};
  }

  // Whether everything is on the board, nothing lies on anything else, and every colour
  // that must leave has a gate.
  bool sound() const {
    if (size < 2 || size > 9) return false;
    for (size_t one = 0; one < pieces.size(); ++one) {
      const Piece &piece = pieces[one];
      if (piece.kind < 0 || piece.kind > rock || piece.wide < 1 || piece.high < 1) return false;
      if (piece.x < 0 || piece.y < 0 || piece.x + piece.wide > size || piece.y + piece.high > size) return false;
      if (!is_free(piece.x, piece.y, piece.wide, piece.high, static_cast<int>(one))) return false;
      if (piece.leaves() && !gated(piece.kind)) return false;
    }
    for (const Gate &gate : gates)
      if (gate.colour < 0 || gate.colour >= colours || gate.from < 0 || gate.length < 1 || gate.from + gate.length > size) return false;
    return true;
  }

  // The piece on a cell, or -1.
  int at(int column, int row) const {
    for (size_t which = 0; which < pieces.size(); ++which)
      if (pieces[which].covers(column, row)) return static_cast<int>(which);
    return -1;
  }

  // Pushes a piece one cell. A coloured piece at the edge, pushed out through a gate of its
  // colour that it fits, leaves.
  Moved push(int which, Way way) {
    if (which < 0 || which >= static_cast<int>(pieces.size())) return Moved::no;
    Piece &piece = pieces[which];
    if (piece.gone || piece.kind == rock) return Moved::no;

    const int x = piece.x + across[static_cast<int>(way)], y = piece.y + down[static_cast<int>(way)];
    if (x < 0 || y < 0 || x + piece.wide > size || y + piece.high > size) {
      if (!fits_gate(piece, way)) return Moved::no;
      piece.gone = true;
      return Moved::left;
    }
    if (!is_free(x, y, piece.wide, piece.high, which)) return Moved::no;
    piece.x = x, piece.y = y;
    return Moved::slid;
  }

  // Whether a piece could be pushed that way now.
  bool can(int which, Way way) const { return Board(*this).push(which, way) != Moved::no; }

  int left() const {
    int count = 0;
    for (const Piece &piece : pieces) count += piece.leaves() && !piece.gone;
    return count;
  }
  bool done() const { return left() == 0; }

 private:
  bool gated(int colour) const {
    for (const Gate &gate : gates)
      if (gate.colour == colour) return true;
    return false;
  }

  // Whether these cells are free of every piece but `but`.
  bool is_free(int x, int y, int wide, int high, int but) const {
    for (size_t which = 0; which < pieces.size(); ++which) {
      const Piece &other = pieces[which];
      if (static_cast<int>(which) == but || other.gone) continue;
      if (x < other.x + other.wide && other.x < x + wide && y < other.y + other.high && other.y < y + high) return false;
    }
    return true;
  }

  // Whether a piece at that edge has a gate of its colour there that all of it goes through.
  bool fits_gate(const Piece &piece, Way way) const {
    if (!piece.leaves()) return false;
    const int from = level(way) ? piece.y : piece.x, length = level(way) ? piece.high : piece.wide;
    for (const Gate &gate : gates)
      if (gate.side == way && gate.colour == piece.kind && from >= gate.from && from + length <= gate.from + gate.length) return true;
    return false;
  }
};

// A level as it is played: the board, how many moves it has taken, and every board it has
// been, for taking a move back. A move is one piece pushed one way, however far.
struct Game {
  Board board;
  int moves = 0;

  explicit Game(Board from = {}) : board(std::move(from)) {}

  Moved push(int which, Way way) {
    const Board before = board;
    const Moved moved = board.push(which, way);
    if (moved == Moved::no) return moved;

    // More of the last move, or the first cell of a new one. Going back the way it came is
    // a new move too, so that a move taken back is always a whole one.
    if (which != last_ || way != way_ || was_.empty()) {
      was_.push_back(before);
      ++moves;
    }
    last_ = which, way_ = way;
    return moved;
  }

  bool can_undo() const { return !was_.empty(); }
  // Takes the last move back, all of it.
  bool undo() {
    if (was_.empty()) return false;
    board = std::move(was_.back());
    was_.pop_back();
    --moves;
    last_ = -1;
    return true;
  }

 private:
  std::vector<Board> was_;
  int last_ = -1;
  Way way_ = Way::up;
};

}  // namespace shoveoff
