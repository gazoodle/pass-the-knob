// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// How the navigator's pages look, and what their codes and words say. navigator.cpp says which
// page is showing.
#include "../navigator.h"

#include <algorithm>
#include <cmath>
#include "../picture.h"

namespace engine {
namespace {

constexpr Colour background = rgb(10, 22, 58), accent = rgb(255, 196, 64), faint = rgb(90, 104, 150);
constexpr Colour warning = rgb(255, 120, 100), button = rgb(192, 57, 43), soft = rgb(205, 210, 228);
constexpr int middle = screen_size / 2;

// What a phone's camera takes for an open Wi-Fi to join. These characters in a name need a
// backslash before them.
std::string wifi_code(const std::string &name) {
  std::string code = "WIFI:T:nopass;S:";
  for (const char character : name) {
    if (std::string_view(R"(\;,:")").find(character) != std::string_view::npos) code += '\\';
    code += character;
  }
  return code + ";;";
}

// Breaks text into lines of at most `width` characters, at spaces, for the round screen.
std::string wrapped(std::string text, size_t width) {
  std::string lines;
  while (!text.empty()) {
    size_t cut = text.size();
    if (cut > width) {
      cut = text.rfind(' ', width);
      if (cut == std::string::npos) cut = width;
    }
    lines += (lines.empty() ? "" : "\n") + text.substr(0, cut);
    text.erase(0, text.find_first_not_of(' ', cut));
  }
  return lines;
}

// Marks where a twist leads: which of `count` pages this is. A dot for each while they fit in
// a row. From eight, a ring round the edge of the glass with a solid part for this page, which
// starts at the top for the first and goes round clockwise.
void marker(Canvas &canvas, int count, int at) {
  if (count < 8) {
    for (int dot = 0; dot < count; ++dot) canvas.disc({middle + (2 * dot - (count - 1)) * 8, 332}, dot == at ? 5 : 3, dot == at ? white : faint);
    return;
  }
  constexpr double degree = 3.14159265358979 / 180;
  const auto on_ring = [](double angle) { return Point{middle + static_cast<int>(std::lround(170 * std::sin(angle))), middle - static_cast<int>(std::lround(170 * std::cos(angle)))}; };
  for (int angle = 0; angle < 360; angle += 2) canvas.disc(on_ring(angle * degree), 1, faint);
  const double part = 360.0 / count;
  for (double angle = at * part; angle <= (at + 1) * part; angle += 0.5) canvas.disc(on_ring(angle * degree), 4, white);
}

}  // namespace

// Who a game says it is for, as the objection puts it.
std::string Navigator::made_for(const Choice &game) {
  const auto players = [](int count) { return std::to_string(count) + (count == 1 ? " player" : " players"); };
  if (game.most == 0) return "Played on the knob alone";
  if (game.most < 0) return "For " + std::to_string(game.fewest) + " or more players";
  if (game.fewest == 0) return "For up to " + players(game.most);
  if (game.fewest == game.most) return "For " + players(game.most);
  return "For " + std::to_string(game.fewest) + " to " + players(game.most);
}

std::string Navigator::at_the_table(int seats, const char *nobody) {
  return seats == 0 ? nobody : std::to_string(seats) + (seats == 1 ? " is at the table" : " are at the table");
}

// Draws the picture behind a game's page, or behind the games' page for the name "". It is
// read and made ready once, and kept while the page is the one showing.
void Navigator::backdrop(Canvas &canvas, const std::string &game) {
  if (pictured_ != game) {
    if (!console_->picture(game, picture_)) placeholder(game.empty() ? "the games" : game, picture_);
    behind_words(picture_, background);
    pictured_ = game;
  }
  canvas.pixels(0, 0, screen_size, screen_size, picture_.data());
}

std::string Navigator::code() const {
  switch (page()) {
    case Page::wifi: return wifi_code(network_.wifi_name);
    case Page::page: return network_.address + "/";
    case Page::settings: return settings_link_;
    default: return "";
  }
}

void Navigator::draw(Canvas &canvas) {
  canvas.fill(background);

  // A page with a code has a line above it and a line below.
  const auto coded = [&](const std::string &above, const std::string &below) {
    canvas.text(small_font, above, middle, 56, white);
    if (!canvas.qr(code(), {middle, 176}, 196)) {
      canvas.text(body_font, "This code is too\nlong to show", middle, 170, accent);
      console_->log("The code is too long to show: " + code());
    }
    canvas.text(small_font, below, middle, 303, accent);
  };
  // On the knob's own Wi-Fi the two codes are numbered, as steps.
  const std::string step = network_.own ? "2. " : "";
  // A home network is not named, and no code joins a phone to it: whoever is in the room can
  // see the screen, and joining the home network is not the knob's to offer.
  const char *where = network_.own ? "Scan with your camera" : "On your home Wi-Fi";

  switch (page()) {
    case Page::welcome:
      canvas.text(title_font, "Pass\nthe Knob", middle, 138, white);
      canvas.text(body_font, "Twist the knob\nto begin", middle, 238, accent);
      break;
    case Page::wifi:
      coded("1. Join the Wi-Fi", "Scan with your camera");
      break;
    case Page::joined:
      if (network_.joined == 0) {
        canvas.text(title_font, "Nobody yet", middle, 128, white);
        canvas.text(body_font, "Twist back and scan\nthe Wi-Fi code first", middle, 190, accent);
      } else {
        canvas.text(title_font, "On the Wi-Fi", middle, 118, white);
        canvas.text(body_font, std::to_string(network_.joined) + (network_.joined == 1 ? " phone has joined" : " phones have joined"),
                    middle, 166, white);
        canvas.text(body_font, "Twist the knob\nfor the next code", middle, 218, accent);
      }
      break;
    case Page::page:
      coded(step + "Open the page", where);
      break;
    case Page::passed:
      // The Yule prototype's page, line for line and place for place. Its places are the tops
      // of its lines, and a font here is placed by its baseline.
      canvas.text(large_font, wrapped(newcomer_ + " is in!", 18), middle, 50 + large_font.ascent, white);
      canvas.text(plain_font, "Pass me to the next player", middle, 140 + plain_font.ascent, white);
      canvas.rect(60, 190, 240, 90, button);
      canvas.text(plain_font, "Passed to me,", middle, 208 + plain_font.ascent, white);
      canvas.text(plain_font, "let me in!", middle, 236 + plain_font.ascent, white);
      return;  // It is not one of the round, so it has no dots.
    case Page::directory: {
      const int games = static_cast<int>(console_->games().size());
      backdrop(canvas, "");
      canvas.text(title_font, "Games", middle, 196, white);
      canvas.text(body_font, games == 0 ? "None on the card yet" : games == 1 ? "1 game to play" : std::to_string(games) + " games to play", middle, 240, white);
      canvas.text(small_font, games == 0 ? "Fetch one in the settings" : "Tap to open", middle, 303, accent);
      break;
    }
    case Page::game: {
      backdrop(canvas, chosen().name);
      canvas.text(plain_font, "Hold to go back", middle, 44, soft);
      canvas.text(small_font, at_the_table(console_->seats(), "Nobody at the table yet"), middle, 70, white);

      // The name's last line sits just below the middle, so the picture shows above it.
      const std::string title = wrapped(chosen().title, 12);
      const int lines = 1 + static_cast<int>(std::count(title.begin(), title.end(), '\n'));
      canvas.text(title_font, title, middle, 190 - (lines - 1) * title_font.line(), white);

      // Up to three lines under it: why it stopped, if it did, and otherwise what it is.
      const bool stopped = chosen().name == played_ && !console_->fault().empty();
      std::string about = wrapped(stopped ? "It stopped: " + console_->fault() : chosen().description, 26);
      size_t third = 0;
      for (int line = 0; line < 3 && third != std::string::npos; ++line) third = about.find('\n', third + (line > 0));
      if (third != std::string::npos) about.resize(third);
      canvas.text(small_font, about, middle, 224, stopped ? warning : soft);
      canvas.text(small_font, "Tap to play", middle, 303, accent);
      return marker(canvas, static_cast<int>(console_->games().size()), game_);
    }
    case Page::objection:
      canvas.text(body_font, wrapped(chosen().title, 18), middle, 88, accent);
      canvas.text(body_font, made_for(chosen()) + "\n" + at_the_table(console_->seats(), "Nobody is at the table"), middle, 168, white);
      canvas.text(body_font, "Tap to play anyway", middle, 262, accent);
      canvas.text(small_font, "Twist to go back", middle, 298, faint);
      return;  // It is not one of the games' pages, so it has no marker.
    case Page::settings:
      coded("Settings", where);
      break;
    case Page::reset: {
      static constexpr const char *next[] = {"Tap twice to begin", "Tap once more", "Now twist left", "Now twist right", "Restarting"};
      const bool begun = reset_ != Reset::idle;
      canvas.text(title_font, reset_ == Reset::done ? "Forgetting" : "Factory reset", middle, 118, begun ? accent : white);
      canvas.text(body_font, cancelled_ ? "Cancelled" : "Forgets everything\nthe knob has saved", middle, cancelled_ ? 182 : 166, white);
      canvas.text(body_font, next[static_cast<int>(reset_)], middle, 250, accent);
      break;
    }
  }

  marker(canvas, static_cast<int>(pages_.size()), at_);
}

}  // namespace engine
