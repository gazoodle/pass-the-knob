// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The screens the engine shows for the marshal (table.h), over whatever game is running. One
// asks whoever holds the knob to agree that someone is the marshal, because the role is given
// by the knob and not taken by being first. Another is the joining codes, which the marshal
// asks for when someone has to get back in part way through a game, drawn as the navigator
// draws them. The third is for a knob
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
  canvas.text(body_font, "Make", middle, 78, white);

  // The name as large as it goes on one line, and cut short if it fits in none.
  const Font *font = &small_font;
  for (const Font *larger : {&body_font, &large_font, &title_font, &banner_font})
    if (Canvas::width(*larger, name) <= room) font = larger;
  canvas.text(*font, leaderboard::fitted(*font, name, room), middle, 146, leaderboard::gold);

  canvas.text(body_font, "the marshal?", middle, 194, white);
  // What a marshal is, because whoever holds the knob may never have heard the word: on
  // 2026-12-14 nobody in a playtest knew it, and a child tapped to agree all the same.
  canvas.text(note_font, "The marshal picks the game\nand says when to go on", middle, 226, rgb(205, 210, 228));
  canvas.text(small_font, "Tap to agree\nTwist to refuse", middle, 284, white);
}

// Who a go-ahead still waits for, as names with commas between, cut to three lines. The knob
// gave it too soon and may give it again, or the marshal did, and the knob only says who.
inline void draw_waiting(Canvas &canvas, const std::string &names, bool by_knob) {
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
  canvas.text(small_font, by_knob ? "Tap again to go anyway\nTwist to wait for them" : "They say so on their phones,\nat the top of the page", middle, 262, white);
}

// A page that is a code to scan: a heading and a line under it, the code, and two lines below,
// the second for what to do if the code is no use. False if the code is too long to show.
inline bool draw_code(Canvas &canvas, const std::string &code, const std::string &heading, const std::string &under, const std::string &below, const std::string &hint) {
  constexpr int middle = screen_size / 2;
  constexpr Colour accent = rgb(255, 196, 64), soft = rgb(205, 210, 228);
  canvas.fill(rgb(10, 22, 58));
  canvas.text(small_font, heading, middle, 42, white);
  canvas.text(reading_font, leaderboard::fitted(reading_font, under, 216), middle, 62, soft);
  const bool fits = canvas.qr(code, {middle, 166}, 180);
  if (!fits) canvas.text(body_font, "This code is too\nlong to show", middle, 160, accent);
  canvas.text(small_font, below, middle, 281, accent);
  canvas.text(note_font, hint, middle, 304, white);
  return fits;
}

// One of the joining codes. On the knob's own Wi-Fi there are two, the Wi-Fi's and then the
// page's, and `second` says which. A knob on a home network has only the page's. The knob's
// own Wi-Fi is named in words under both, because people scanned the page's code first, and
// asked each other what the network was called (the playtests of 2026-12-14). A home network
// is never named (navigator.h). on_the_wifi() is where a code's page is, in words.
inline std::string on_the_wifi(const Network &network) {
  return network.own ? "on the Wi-Fi \"" + network.wifi_name + "\"" : "On your home Wi-Fi";
}

inline bool draw_joining(Canvas &canvas, const Network &network, bool second, const std::string &hint) {
  const bool wifi = network.own && !second;
  return draw_code(canvas, wifi ? wifi_code(network.wifi_name) : network.address + "/",
                   wifi ? "1. Join the Wi-Fi" : network.own ? "2. Open the page" : "Open the page",
                   wifi ? "\"" + network.wifi_name + "\"" : on_the_wifi(network), "Scan with your camera", hint);
}

}  // namespace engine
