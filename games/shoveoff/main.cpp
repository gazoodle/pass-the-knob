// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Shove Off as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the rules in
// game.h and the levels in levels.h. There is one board, on the dial, on every phone and on
// the big screen, and the knob or any phone at the table may move it.
//
// On the dial a twist walks from piece to piece, and a tap on a piece takes hold of it. A
// twist then slides it, left and right at first if it can go that way, and a tap on it again
// turns that to up and down. A tap anywhere else does the next of those in turn (take hold,
// turn, let go), so that the game can be played with no aim at all, and with a controller.
// A finger put on a piece and dragged slides it too, a cell at a time as the finger goes
// (owner, 2026-12-29, for the child it was made for, who tried that first), and a finger
// held on a piece takes hold of it.
// A swipe to the right that doesn't start on a piece takes a move back, which is the
// engine's (engine/back.h). When a
// level is done a twist chooses the next from those reached, and a tap plays it. It starts
// on the table's go-ahead, as every game does, which is also what puts a page's briefing away.
//
// The pieces and the gates are pictures from the pack (make-art, art-brief.md), read as a
// level begins. A pack with none, or a board that isn't 5 by 5, is drawn as plain blocks
// with a mark for each colour.
//
// A phone says "push <piece> <way>" for one cell, "undo", and "play <level>" when a level is
// done. How far the levels have been got through is kept on the card.
#include <charconv>
#include <iterator>
#include "game.h"
#include "knob.h"
#include "levels.h"

using namespace knob;
using namespace shoveoff;

namespace {

constexpr Colour ground = rgb(10, 22, 58), floor_colour = rgb(18, 32, 78), cell_colour = rgb(26, 44, 100);
constexpr Colour ink = rgb(14, 16, 28), quiet = rgb(150, 164, 204);
constexpr Colour paints[] = {rgb(232, 72, 72), rgb(72, 144, 255), rgb(60, 190, 110), rgb(184, 112, 232)};
constexpr Colour crate_colour = rgb(150, 106, 60), plank = rgb(184, 138, 84), rock_colour = rgb(96, 104, 124), rock_light = rgb(132, 140, 160);
constexpr int middle = screen_size / 2;
// The board is a square in the middle of the glass, with room round it for the gates, the
// level above and the moves below. Its corners are 163 pixels from the middle.
constexpr int side = 230, origin = middle - side / 2;
constexpr int level_count = static_cast<int>(std::size(levels));

enum class Phase { ready, playing, done };

Phase phase = Phase::ready;
Game game;
int level_at = 0;  // The level being played, from 0.
int reached = 0;   // The furthest level that may be played.
int chosen = 0;    // The level a tap will play next, while one is done.
int picked = -1;   // The piece a twist has walked to, or that is held.
bool held = false;
Way sliding = Way::right;  // Which way a held piece slides for a clockwise twist: right or down.
bool turned_once = false;  // A tap has turned the held piece's way since it was taken hold of.
int dragged = -1;          // The piece under a finger that is being dragged, or -1.
int drag_x = 0, drag_y = 0;  // The cell that piece was in when the finger went down.

// A picture from the pack, as knob::pixels() takes one. Empty if the pack hasn't it.
struct Picture {
  std::vector<uint16_t> pixels;
  int wide = 0, high = 0;
};
std::vector<Picture> piece_art, gate_art;  // One for each of the level's pieces and gates.
constexpr const char *names[] = {"red", "blue", "green", "purple", "crate", "rock"};
constexpr int gate_thick = 12, gate_off = 4;  // A gate is a bar this thick, this far outside the board's edge.

int cell() { return side / std::max(game.board.size, 1); }

Picture picture(const std::string &name, int wide, int high) {
  Picture found{std::vector<uint16_t>(static_cast<size_t>(wide) * high), wide, high};
  const int bytes = wide * high * 2;
  if (read(name, 0, found.pixels.data(), bytes) != bytes) found.pixels.clear();
  return found;
}

// Reads the level's pictures, here and not in draw(), which must not wait on the card.
void fetch_art() {
  piece_art.clear(), gate_art.clear();
  if (cell() != 46) return;  // What make-art draws them for.
  for (const Piece &piece : game.board.pieces)
    piece_art.push_back(picture(std::string(names[piece.kind]) + "-" + std::to_string(piece.wide) + "x" + std::to_string(piece.high) + ".565", piece.wide * cell(), piece.high * cell()));
  for (const Gate &gate : game.board.gates) {
    const bool flat = !level(gate.side);
    gate_art.push_back(picture(std::string("gate-") + names[gate.colour] + "-" + "nesw"[static_cast<int>(gate.side)] + ".565", flat ? cell() : gate_thick, flat ? gate_thick : cell()));
  }
}
bool moves(int which) { return which >= 0 && which < static_cast<int>(game.board.pieces.size()) && !game.board.pieces[which].gone && game.board.pieces[which].kind != rock; }

// The next piece that can be moved, going that way through them from `from`, or -1.
int next_piece(int from, int step) {
  const int count = static_cast<int>(game.board.pieces.size());
  for (int tried = 1; tried <= count; ++tried) {
    const int which = ((from + step * tried) % count + count) % count;
    if (moves(which)) return which;
  }
  return -1;
}

// What every phone and big screen is told: the board as it stands, and what the dial has
// hold of. A piece is [kind, column, row, width, height], with a kind of -1 once it has
// left, and a gate is [side, from, length, colour], the side clockwise from the top.
void update() {
  Json root;
  root.open('{').key("phase").value(phase == Phase::ready ? "ready" : phase == Phase::done ? "done" : "playing");
  root.key("level").value(level_at + 1).key("levels").value(level_count).key("reached").value(reached + 1);
  root.key("size").value(game.board.size).key("moves").value(game.moves).key("par").value(game.board.par);
  root.key("undo").value(phase == Phase::playing && game.can_undo()).key("picked").value(phase == Phase::playing ? picked : -1).key("held").value(held);

  root.key("pieces").open('[');
  for (const Piece &piece : game.board.pieces) root.open('[').value(piece.gone ? -1 : piece.kind).value(piece.x).value(piece.y).value(piece.wide).value(piece.high).close(']');
  root.close(']').key("gates").open('[');
  for (const Gate &gate : game.board.gates) root.open('[').value(static_cast<int>(gate.side)).value(gate.from).value(gate.length).value(gate.colour).close(']');
  root.close(']').close('}');

  tell_everyone(root.text);
  redraw();
}

void begin(int which) {
  level_at = std::clamp(which, 0, level_count - 1);
  game = Game(Board::of(levels[level_at]));
  fetch_art();
  phase = Phase::playing;
  held = false;
  picked = next_piece(-1, 1);
  log("Level " + std::to_string(level_at + 1) + " begins");
  update();
}

// The level is done: the next one may now be played, which is kept on the card.
void finish() {
  phase = Phase::done;
  held = false;
  if (level_at + 1 > reached && level_at + 1 < level_count) {
    reached = level_at + 1;
    if (!save("reached", std::to_string(reached))) log("How far the levels have been got through could not be kept");
  }
  chosen = std::min(level_at + 1, level_count - 1);
  click(Click::buzz);
  log("Level " + std::to_string(level_at + 1) + " was done in " + std::to_string(game.moves) + " moves");
}

// Pushes a piece one cell, for the dial or a phone. False if it couldn't go.
bool shove(int which, Way way) {
  if (phase != Phase::playing || !moves(which)) return false;
  const Moved moved = game.push(which, way);
  if (moved == Moved::no) return false;

  click(moved == Moved::left ? Click::tap : Click::tick);
  if (moved == Moved::left) {
    held = false;
    picked = next_piece(which, 1);
    if (game.board.done()) finish();
  }
  return true;
}

void take_hold(int which) {
  picked = which;
  held = true;
  turned_once = false;
  // The way it can go, so that the first twist does something where either could.
  const bool across = game.board.can(which, Way::left) || game.board.can(which, Way::right);
  const bool upright = game.board.can(which, Way::up) || game.board.can(which, Way::down);
  sliding = across || !upright ? Way::right : Way::down;
  click(Click::tap);
}

void turn_way() {
  sliding = sliding == Way::right ? Way::down : Way::right;
  turned_once = true;
  click(Click::tick);
}

bool take_back() {
  if (phase != Phase::playing || !game.undo()) return false;
  held = false;
  if (!moves(picked)) picked = next_piece(-1, 1);
  click(Click::tick);
  return true;
}

// A finger is being dragged, from where it went down to where it is now. The piece it went
// down on goes after it a cell at a time, along the way it is further off first, and the
// other way if that one is blocked. True if the piece moved.
bool drag(int down_x, int down_y, int x, int y) {
  if (dragged < 0) {
    const bool on_board = down_x >= origin && down_y >= origin && down_x < origin + side && down_y < origin + side;
    const int under = on_board ? game.board.at((down_x - origin) / cell(), (down_y - origin) / cell()) : -1;
    if (!moves(under)) return false;
    dragged = under, drag_x = game.board.pieces[under].x, drag_y = game.board.pieces[under].y;
  }
  // A cell past the edge is what pushes a piece out through its gate.
  const auto over = [](int began, int moved) { return std::clamp(began + (moved + (moved < 0 ? -cell() / 2 : cell() / 2)) / cell(), -1, game.board.size); };
  const int column = over(drag_x, x - down_x), row = over(drag_y, y - down_y);

  bool moved = false;
  while (moves(dragged)) {
    const Piece &piece = game.board.pieces[dragged];
    const int along = column - piece.x, upright = row - piece.y;
    const Way level_way = along > 0 ? Way::right : Way::left, upright_way = upright > 0 ? Way::down : Way::up;
    const bool level_first = std::abs(along) >= std::abs(upright);
    const bool went = (level_first && along && shove(dragged, level_way)) || (upright && shove(dragged, upright_way)) || (!level_first && along && shove(dragged, level_way));
    if (!went) break;
    moved = true;
  }
  if (moved) held = false, picked = moves(dragged) ? dragged : picked;
  return moved;
}

bool play(int which) {
  if (phase != Phase::done || which < 0 || which > reached) return false;
  begin(which);
  return true;
}

// A triangle that points a way, its tip `size` pixels from (x, y).
void arrow(int x, int y, Way way, int size, Colour colour) {
  for (int along = 0; along <= size; ++along) {
    const int half = size - along, out = along * (way == Way::right || way == Way::down ? 1 : -1);
    if (level(way)) rect(x + out, y - half, 1, 2 * half + 1, colour);
    else rect(x - half, y + out, 2 * half + 1, 1, colour);
  }
}

// A colour's mark, so that it is told from the others without its colour: a spot, a square,
// a ring and a pair of spots.
void mark(int colour, int x, int y, int size, Colour on) {
  if (colour == 0) disc(x, y, size, ink);
  if (colour == 1) rect(x - size, y - size, 2 * size, 2 * size, ink);
  if (colour == 2) disc(x, y, size, ink), disc(x, y, size / 2, on);
  if (colour == 3) disc(x - size, y, size * 2 / 3, ink), disc(x + size, y, size * 2 / 3, ink);
}

void draw_piece(int which) {
  const Piece &piece = game.board.pieces[which];
  if (piece.gone) return;
  const int left = origin + piece.x * cell(), top = origin + piece.y * cell(), wide = piece.wide * cell(), high = piece.high * cell();
  const int x = left + wide / 2, y = top + high / 2;

  // Gold round the piece that is held, and white round the one a twist has walked to.
  const Colour round = held ? acting : white;
  const bool drawn = which < static_cast<int>(piece_art.size()) && !piece_art[which].pixels.empty();
  const Colour paint = piece.kind == crate ? crate_colour : piece.kind == rock ? rock_colour : paints[piece.kind];
  if (drawn) {
    pixels(left, top, wide, high, piece_art[which].pixels.data());
    if (which == picked) rect(left, top, wide, 3, round), rect(left, top + high - 3, wide, 3, round), rect(left, top, 3, high, round), rect(left + wide - 3, top, 3, high, round);
  } else {
    if (which == picked) rect(left, top, wide, high, round);
    rect(left + 3, top + 3, wide - 6, high - 6, paint);
  }

  if (drawn) {
    // The picture says what it is.
  } else if (piece.kind == rock) {
    disc(x, y, cell() / 4, rock_light);
  } else if (piece.kind == crate) {
    rect(left + 8, top + 8, wide - 16, 3, plank);
    rect(left + 8, top + high - 11, wide - 16, 3, plank);
  } else {
    mark(piece.kind, x, y, 6, paint);
  }

  // The ways a twist can take the held piece now, just beyond its ends, where it is free to
  // go. Inside it they covered a small piece's face.
  if (which != picked || !held) return;
  for (const Way way : {sliding, back(sliding)}) {
    if (!game.board.can(which, way)) continue;
    const int reach = (level(way) ? wide : high) / 2 + 8;
    // Dark under white, so that it shows on any picture.
    arrow(x + across[static_cast<int>(way)] * (reach - 2), y + down[static_cast<int>(way)] * (reach - 2), way, 9, ink);
    arrow(x + across[static_cast<int>(way)] * reach, y + down[static_cast<int>(way)] * reach, way, 6, white);
  }
}

void draw_gate(int which) {
  const Gate &gate = game.board.gates[which];
  const bool flat = !level(gate.side);
  const int thick = gate_thick, off = gate_off;
  const int out = gate.side == Way::up || gate.side == Way::left ? origin - off - thick : origin + side + off;

  // Its picture, once for each cell of its length.
  if (which < static_cast<int>(gate_art.size()) && !gate_art[which].pixels.empty()) {
    const Picture &art = gate_art[which];
    for (int along = 0; along < gate.length; ++along) {
      const int at = origin + (gate.from + along) * cell();
      pixels(flat ? at : out, flat ? out : at, art.wide, art.high, art.pixels.data());
    }
    return;
  }
  // Or a bar just outside the board's edge, as long as the gate.
  const int from = origin + gate.from * cell() + 3, length = gate.length * cell() - 6;
  const int left = flat ? from : out, top = flat ? out : from, wide = flat ? length : thick, high = flat ? thick : length;
  rect(left, top, wide, high, paints[gate.colour]);
  mark(gate.colour, left + wide / 2, top + high / 2, 3, paints[gate.colour]);
}

}  // namespace

KNOB_EXPORT(start) void start() {
  char kept[8] = {};
  const int size = load("reached", 0, kept, sizeof kept - 1);
  if (size > 0) std::from_chars(kept, kept + size, reached);
  reached = std::clamp(reached, 0, level_count - 1);

  // The level that is next is there to be seen while the start is waited for.
  level_at = reached;
  game = Game(Board::of(levels[level_at]));
  go_ahead("Start");
  update();
}

KNOB_EXPORT(go) void go() {
  if (phase != Phase::ready) return;
  go_ahead("");
  begin(reached);
}

KNOB_EXPORT(turned) void turned(int detents) {
  const int step = detents > 0 ? 1 : -1;
  if (phase == Phase::done) {
    const int next = std::clamp(chosen + step, 0, reached);
    if (next != chosen) chosen = next, click(Click::tick), redraw();
    return;
  }
  if (phase != Phase::playing) return;

  if (!held) {
    const int next = next_piece(picked, step);
    if (next >= 0 && next != picked) picked = next, click(Click::faint);
    return update();
  }
  // A cell for each detent, until something is in the way, which is felt once.
  const Way way = step > 0 ? sliding : back(sliding);
  for (int cells = std::abs(detents); cells > 0; --cells) {
    if (shove(picked, way)) continue;
    click(Click::firm);
    break;
  }
  update();
}

KNOB_EXPORT(touched) void touched(int gesture, int x, int y, int up_x, int up_y) {
  if (gesture == static_cast<int>(Gesture::moving)) {
    if (phase == Phase::playing && drag(x, y, up_x, up_y)) update();
    return;
  }
  dragged = -1;  // Whatever else a finger does, its drag is over.

  // A finger held on a piece takes hold of it, so resting one there doesn't open the menu.
  if (gesture == static_cast<int>(Gesture::hold) && phase == Phase::playing && x >= origin && y >= origin && x < origin + side && y < origin + side) {
    const int under = game.board.at((x - origin) / cell(), (y - origin) / cell());
    if (moves(under)) take_hold(under), update();
    return;
  }
  if (!is_tap(gesture)) return;
  if (phase == Phase::done) {
    click(Click::tap);
    return begin(chosen);
  }
  if (phase != Phase::playing) return;

  const bool on_board = x >= origin && y >= origin && x < origin + side && y < origin + side;
  const int under = on_board ? game.board.at((x - origin) / cell(), (y - origin) / cell()) : -1;
  if (moves(under)) {
    // The held piece turns its way, and any other is taken hold of.
    if (held && under == picked) turn_way();
    else take_hold(under);
  } else if (!held) {
    if (moves(picked)) take_hold(picked);
  } else if (!turned_once) {
    turn_way();
  } else {
    held = false;
    click(Click::faint);
  }
  update();
}

KNOB_EXPORT(said) void said(int, int size) {
  const std::string_view words = message(size);
  const size_t space = std::min(words.find(' '), words.size());
  int numbers[2] = {-1, -1};
  const char *at = words.data() + std::min(space + 1, words.size()), *const end = words.data() + words.size();
  for (int &number : numbers) {
    const auto [after, error] = std::from_chars(at, end, number);
    if (error != std::errc()) break;
    at = std::min(after + 1, end);
  }

  struct Act {
    std::string_view name;
    bool (*does)(int, int);
  };
  static constexpr Act acts[] = {
      // What a phone pushes is what the dial then shows as walked to, and nothing is held.
      {"push", [](int which, int way) { return way >= 0 && way < 4 && shove(which, static_cast<Way>(way)) && (held = false, picked = moves(which) ? which : picked, true); }},
      {"undo", [](int, int) { return take_back(); }},
      {"play", [](int which, int) { return play(which - 1); }},
  };
  for (const Act &act : acts)
    if (act.name == words.substr(0, space) && act.does(numbers[0], numbers[1])) update();
}

// A swipe to the right takes the last move back (engine/back.h), but not the swipe that ends
// a piece's drag to the right, which would put it straight back.
KNOB_EXPORT(undoable) int undoable() { return phase == Phase::playing && game.can_undo() && dragged < 0; }
KNOB_EXPORT(undo) void undo() {
  if (take_back()) update();
}

// People may sit down while it is played, and then move the board from their phones.
KNOB_EXPORT(seated) int seated(int) {
  update();
  return 1;
}

KNOB_EXPORT(draw) void draw() {
  fill(ground);

  if (phase == Phase::ready) {
    text(Font::title, "Shove Off", middle, 132, white);
    text(Font::body, "Level " + std::to_string(level_at + 1) + " of " + std::to_string(level_count), middle, 178, quiet);
    return go_on("Start", 262);
  }
  if (phase == Phase::done) {
    const bool last = level_at == level_count - 1;
    text(Font::title, last ? "All done!" : "Shoved off!", middle, 112, acting);
    text(Font::body, "Level " + std::to_string(level_at + 1) + " in " + std::to_string(game.moves) + (game.moves == 1 ? " move" : " moves"), middle, 158, white);
    text(Font::small, game.moves <= game.board.par ? "That is the fewest there is" : "It can be done in " + std::to_string(game.board.par), middle, 192, quiet);
    way_on("Play level " + std::to_string(chosen + 1), 262);
    if (reached > 0) text(Font::reading, "Twist for another level", middle, 306, quiet);
    return;
  }

  text(Font::reading, "Level " + std::to_string(level_at + 1), middle, 36, quiet);
  rect(origin, origin, side, side, floor_colour);
  for (int row = 0; row < game.board.size; ++row)
    for (int column = 0; column < game.board.size; ++column) rect(origin + column * cell() + 2, origin + row * cell() + 2, cell() - 4, cell() - 4, cell_colour);
  for (int which = 0; which < static_cast<int>(game.board.gates.size()); ++which) draw_gate(which);
  for (int which = 0; which < static_cast<int>(game.board.pieces.size()); ++which) draw_piece(which);
  text(Font::reading, std::to_string(game.moves) + (game.moves == 1 ? " move" : " moves"), middle, 338, quiet);
}
