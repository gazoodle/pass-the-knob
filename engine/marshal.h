// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The screens the engine shows for the marshal (table.h), over whatever game is running. One
// asks whoever holds the knob to agree that someone is the marshal, because the role is given
// by the knob and not taken by being first. Another is the joining codes, which the marshal
// asks for when someone has to get back in part way through a game. The third is for a knob
// with no marshal, which gives a game's go-ahead itself: who is not ready, when it is tapped
// too soon. They are the engine's and not each game's, so every game has them.
#pragma once
#include <algorithm>
#include <string>
#include "board.h"
#include "canvas.h"
#include "font.h"
#include "scores.h"

namespace engine {

// What a phone's camera takes for an open Wi-Fi to join. These characters in a name need a
// backslash before them.
inline std::string wifi_code(const std::string &name) {
  std::string code = "WIFI:T:nopass;S:";
  for (const char character : name) {
    if (std::string_view(R"(\;,:")").find(character) != std::string_view::npos) code += '\\';
    code += character;
  }
  return code + ";;";
}

inline void draw_asking(Canvas &canvas, const std::string &name) {
  constexpr int middle = screen_size / 2, room = 310;
  canvas.fill(rgb(10, 22, 58));  // The navigator's blue and gold.
  canvas.text(body_font, "Make", middle, 92, white);

  // The name as large as it goes on one line, and cut short if it fits in none.
  const Font *font = &small_font;
  for (const Font *larger : {&body_font, &large_font, &title_font, &banner_font})
    if (Canvas::width(*larger, name) <= room) font = larger;
  canvas.text(*font, leaderboard::fitted(*font, name, room), middle, 168, leaderboard::gold);

  canvas.text(body_font, "the marshal?", middle, 222, white);
  canvas.text(small_font, "Tap to agree\nTwist to refuse", middle, 268, white);
}

// Who a go-ahead still waits for, as names with commas between, cut to three lines.
inline void draw_waiting(Canvas &canvas, const std::string &names) {
  constexpr int middle = screen_size / 2, room = 280;
  canvas.fill(rgb(10, 22, 58));
  canvas.text(body_font, "Not ready yet", middle, 84, white);

  std::string lines, line;
  int count = 1;
  for (size_t at = 0; at < names.size();) {
    const size_t end = std::min(names.find(", ", at), names.size());
    const std::string name = leaderboard::fitted(small_font, names.substr(at, end - at), room - 12);
    const std::string longer = line.empty() ? name : line + ", " + name;
    at = end + 2;
    if (Canvas::width(small_font, longer) <= room) {
      line = longer;
      continue;
    }
    if (++count > 3) {
      line += " and more";
      break;
    }
    lines += line + ",\n";
    line = name;
  }
  canvas.text(small_font, lines + line, middle, 132, leaderboard::gold);
  canvas.text(small_font, "Tap again to go anyway\nTwist to wait for them", middle, 262, white);
}

// The joining codes. On the knob's own Wi-Fi there are two, the Wi-Fi's and then the page's,
// and `second` says which is showing. A knob on a home network has only the page's.
inline void draw_codes(Canvas &canvas, const Network &network, bool second) {
  constexpr int middle = screen_size / 2;
  constexpr Colour accent = rgb(255, 196, 64);
  const bool wifi = network.own && !second;
  canvas.fill(rgb(10, 22, 58));
  canvas.text(small_font, wifi ? "1. Join the Wi-Fi" : network.own ? "2. Open the page" : "Open the page", middle, 56, white);
  if (!canvas.qr(wifi ? wifi_code(network.wifi_name) : network.address + "/", {middle, 176}, 196))
    canvas.text(body_font, "This code is too\nlong to show", middle, 170, accent);
  canvas.text(small_font, wifi ? "Twist for the next code" : "Tap when they are in", middle, 303, accent);
}

}  // namespace engine
