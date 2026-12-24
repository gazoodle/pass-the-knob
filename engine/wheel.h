// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A chip, and a list to choose from drawn as a wheel of chips (docs/style/knob.md,
// "Choices"). This is the one place either is drawn. The menu a hold opens uses it
// (stopping.h), and a game reaches the same code through `chip`, `wheel` and `wheel_at`
// (wasm_game.cpp, games/sdk/choice.h).
//
// Why one place (owner, 2026-12-24): the wheel was first written once here for the menu and
// once more in the SDK for a game's lists, and each change to it was then made twice. What
// the wheel is still to become, a cylinder that rolls, is to be done here and nowhere else.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

#include "canvas.h"
#include "font.h"
#include "scores.h"

namespace engine {

// The colour of an instruction and of whatever isn't highlighted.
constexpr Colour quiet = rgb(150, 150, 162);

// One colour part of the way to another, for something that fades into what is behind it.
constexpr Colour faded(Colour from, Colour to, int percent) {
  const int red = ((from >> 11) * (100 - percent) + (to >> 11) * percent) / 100, green = (((from >> 5) & 63) * (100 - percent) + ((to >> 5) & 63) * percent) / 100,
            blue = ((from & 31) * (100 - percent) + (to & 31) * percent) / 100;
  return static_cast<Colour>(red << 11 | green << 5 | blue);
}

// A chip, which is what can be tapped: `row` is its middle, `half` is half its height and
// `room` the widest it may be. It is filled with `colour`, or in outline, where `colour` is
// its edge and `ground` what lies behind it. `wide` of nothing makes it as wide as its words.
struct Chip {
  int centre = screen_size / 2, row = 0, half = 20, room = 284, wide = 0;
  Colour colour = white, ink = black;
  bool outline = false;
  Colour ground = rgb(10, 22, 58);

  // The largest font the words fit in. A chip in outline is never as large as a filled one,
  // so the highlighted option is the one that stands out.
  const Font &font(const std::string &said) const {
    for (const Font *each : {&body_font, &small_font})
      if ((!outline || each != &body_font) && Canvas::width(*each, said) <= room - 2 * half) return *each;
    return note_font;
  }
  std::string words(const std::string &said) const { return leaderboard::fitted(font(said), said, room - 2 * half); }
  int width(const std::string &said) const { return wide ? wide : std::max(Canvas::width(font(said), words(said)) + 2 * half + 4, 6 * half); }

  void draw(Canvas &canvas, const std::string &said) const {
    const int across = width(said), left = centre - across / 2;
    for (const int in : {0, 2}) {
      if (in && !outline) break;
      const Colour paint = in ? ground : colour;
      canvas.rect(left + half, row - half + in, across - 2 * half, 2 * (half - in) + 1, paint);
      canvas.disc({left + half, row}, half - in, paint);
      canvas.disc({left + across - half - 1, row}, half - in, paint);
    }
    canvas.text(font(said), words(said), centre, row + font(said).ascent * 3 / 8, ink);
  }
};

// A list to choose from, as a wheel seen from the front: the highlighted option is a filled
// chip in the middle, the ones next to it are chips in outline, and of the ones beyond those
// only the near edge shows, cut off, as the rim of a wheel shows what is coming round. So an
// edge always means there is more. Dots down the right-hand edge of the screen say how many
// options there are and which is highlighted.
struct Wheel {
  int row = 190;       // The middle of the highlighted option, down the screen.
  int pitch = 52;      // From one option's middle to the next.
  int room = 284;      // The widest a chip is.
  bool round = false;  // The last is followed by the first. A list that isn't stops at its ends.
  Colour ground = rgb(10, 22, 58);

  // Which option is `offset` places from the highlighted one, or -1 where there is none.
  int beside(int count, int chosen, int offset) const {
    int at = chosen + offset;
    if (round && count > 2) at = (at % count + count) % count;
    // Round a short list, the one beyond a neighbour is the other neighbour or the
    // highlighted one again, and nothing is shown twice.
    if (round && std::abs(offset) > 1 && count < 5) return -1;
    return at >= 0 && at < count ? at : -1;
  }
  // Which option a touch at this height is on, or -1 for a touch on none of them. An option
  // has the whole of its row, with no gap between rows.
  int at(int y, int count, int chosen) const {
    const int from = y - row, far = std::abs(from);
    const int offset = far <= pitch / 2 ? 0 : far <= pitch * 3 / 2 ? 1 : far <= 2 * pitch ? 2 : 3;
    return offset == 3 || chosen < 0 || chosen >= count ? -1 : beside(count, chosen, from < 0 ? -offset : offset);
  }

  Chip highlighted(Colour colour, Colour ink) const { return {screen_size / 2, row, std::min(22, pitch / 2 - 2), room, 0, colour, ink, false, ground}; }
  Chip other(int offset) const { return {screen_size / 2, row + offset * pitch, std::min(17, pitch / 2 - 3), room, 0, quiet, white, true, ground}; }

  // The near edge of the chip that comes next round the wheel, and no more of it: its border,
  // the start of the curve at each end and the near part of its words, fading as they go.
  // `way` is 1 for the option below, whose top edge shows and curves down, and -1 for the one
  // above. Why the words: an edge alone says there is more, and not what (owner, 2026-12-24).
  void edge(Canvas &canvas, const std::string &said, int way) const {
    constexpr int shown = 22, fading = 4;
    const Chip chip = other(2 * way);
    const int half = chip.half, wide = chip.width(said), left = screen_size / 2 - wide / 2, from = chip.row - way * half;
    const auto inset = [half](int depth) { return half - static_cast<int>(std::lround(std::sqrt(static_cast<double>(half * half - (half - depth) * (half - depth))))); };

    // The words whole, and then the ground over what of them is not shown. A canvas can't
    // fade what is drawn, so the last lines that show are every other one.
    canvas.text(chip.font(said), chip.words(said), screen_size / 2, chip.row + chip.font(said).ascent * 3 / 8, faded(quiet, ground, 15));
    for (int depth = shown - fading; depth <= 2 * half; ++depth)
      if (depth >= shown || depth % 2) canvas.rect(left, from + way * depth, wide, 1, ground);

    for (int depth = 0; depth < shown; ++depth) {
      const Colour colour = faded(quiet, ground, depth * 100 / shown);
      const int in = inset(depth), y = from + way * depth, run = std::abs(inset(depth - 1) - in) + 2;
      // Two lines of border along the edge, and then only the curve at each end.
      if (depth < 2) canvas.rect(left + in, y, wide - 2 * in, 1, colour);
      else canvas.rect(left + in, y, run, 1, colour), canvas.rect(left + wide - std::max(inset(depth - 1), in) - 2, y, run, 1, colour);
    }
  }

  // A dot for each option down the right-hand edge of the screen, the highlighted one larger
  // and in the highlight's colour.
  void marks(Canvas &canvas, int count, int chosen, Colour colour) const {
    // A long list's dots are closer, so that they stay on the right-hand side.
    const double step = std::min(0.15, 2.0 / std::max(count - 1, 1)), reach = screen_size / 2 - 14;
    for (int each = 0; each < count; ++each) {
      const double angle = (each - (count - 1) / 2.0) * step;
      const Point where{screen_size / 2 + static_cast<int>(std::lround(reach * std::cos(angle))), screen_size / 2 + static_cast<int>(std::lround(reach * std::sin(angle)))};
      canvas.disc(where, each == chosen ? 5 : 3, each == chosen ? colour : faded(quiet, ground, 40));
    }
  }

  // A few options all on the screen, where they fit: the first on the row and the rest
  // below it, with none highlighted where `chosen` is -1. `full` makes every chip as wide
  // as the room there is, as answers under a question are.
  void all(Canvas &canvas, const std::vector<std::string> &options, int chosen, Colour colour, Colour ink = black, bool full = false) const {
    for (int each = 0; each < static_cast<int>(options.size()); ++each) {
      Chip chip = each == chosen ? highlighted(colour, ink) : other(0);
      chip.row = row + each * pitch;
      chip.wide = !full ? 0 : each == chosen ? room : room - 8;
      chip.draw(canvas, options[each]);
    }
  }
  // Which of them a touch at this height is on, or -1 for a touch on none.
  int all_at(int y, int count) const {
    const int from = y - (row - pitch / 2);
    return from < 0 || from >= count * pitch ? -1 : from / pitch;
  }

  // The whole wheel, with `colour` for the highlighted option and `ink` for its words.
  void draw(Canvas &canvas, const std::vector<std::string> &options, int chosen, Colour colour, Colour ink = black) const {
    const int count = static_cast<int>(options.size());
    if (chosen < 0 || chosen >= count) return;

    for (const int way : {-1, 1})
      if (const int at = beside(count, chosen, 2 * way); at >= 0) edge(canvas, options[at], way);
    for (const int offset : {-1, 1})
      if (const int at = beside(count, chosen, offset); at >= 0) other(offset).draw(canvas, options[at]);
    highlighted(colour, ink).draw(canvas, options[chosen]);
    marks(canvas, count, chosen, colour);
  }
};

}  // namespace engine
