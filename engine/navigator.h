// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The navigator: the game the knob runs when no other is running. It is compiled into the
// firmware, so a knob with a blank card still shows its welcome. It gets a phone to the knob's
// pages, and starts a game from the card.
//
// The pages, one twist apart, in order:
//   On the knob's own Wi-Fi: the welcome, the code that joins a phone to the Wi-Fi, an
//   instruction to twist on, and the code for the knob's page. The screen moves to the
//   instruction by itself the moment a phone joins the Wi-Fi, because on 2026-12-11 people
//   scanned the first code and then didn't look for the second.
//   That is all a knob needs to play: it never has to be given a home network.
//   On a home network: the code for the knob's page. The home network is never named or given
//   as a code. The Wi-Fi code is only ever for the knob's own.
//   Then, either way, the games: one page with a picture, which a tap opens (below).
//   Then the code for the knob's settings. Its link is asked for once, on reaching the page,
//   because asking ends the last.
//   Last is the factory reset. It takes two taps, a twist left and a twist right,
//   in that order, and the page says which comes next. Anything else on the way cancels it,
//   so it can't be done by a knob knocked about in a bag. Until the first tap a twist moves
//   between the pages as it does everywhere else.
//
// The games are a level of their own, so the round above stays short however many there are.
// Each game on the card has a page there, with its picture, its name and what it is, and how
// many are at the table. A twist moves between them, and a hold goes back up to the round. A
// tap starts the game. If the table is not the size the game says it is for, the knob objects
// first, and a second tap plays all the same: it is for the table to decide, not the knob. If
// the game stopped by itself, its page says why. A page that has no picture in its pack is
// given one the engine paints (picture.h).
//
// Where a twist leads is marked on every page: a dot for each page while there are fewer than
// eight, and a ring round the edge with a solid part for this page when there are more.
//
// The moment someone takes a seat while one of the joining pages is showing, the screen says
// they are in and asks for the knob to be passed on, as the Yule prototype did. A tap or a
// twist there shows the first joining page to the next player.
#pragma once
#include <optional>
#include <string>
#include <vector>
#include "game.h"

namespace engine {

class Navigator : public Game {
 public:
  enum class Page { welcome, wifi, joined, page, directory, game, objection, settings, reset, passed };

  void start(Console &console) override;
  void turned(int detents) override;
  void touched(const Touch &touch) override;
  bool seated(int seat) override;
  void said(int, std::string_view) override {}
  void woke() override {}
  void network_changed() override;
  void games_changed() override;
  void draw(Canvas &canvas) override;

  Page page() const { return passed_ ? Page::passed : objecting_ ? Page::objection : browsing_ ? Page::game : pages_[at_]; }
  // What the code on this page says to a phone, or nothing if the page has no code.
  std::string code() const;

 private:
  bool arrange();
  int first(Page page) const;
  void show(int at, const std::string &why);
  void browse(int game, const std::string &why);
  void play();
  void reset_step(bool right, const char *done);
  const Choice &chosen() const { return console_->games()[game_]; }
  void backdrop(Canvas &canvas, const std::string &game);
  // Words that both the log and the pages use.
  static std::string made_for(const Choice &game);
  static std::string at_the_table(int seats, const char *nobody);

  Console *console_ = nullptr;
  Network network_{};
  std::vector<Page> pages_;  // The pages of the round there are now, in order.
  int at_ = 0;               // Which of them is showing, or was when the games were opened.
  bool passed_ = false;      // The pass-on page is showing. It is not one of the round.
  bool browsing_ = false;    // The games are open, and one's page is showing.
  int game_ = 0;             // Which game's, and the one the games open at next time.
  std::string browsed_;      // Its name, to find it again when the games on the card change.
  bool objecting_ = false;   // That game was tapped, and the table is the wrong size for it.
  std::vector<uint8_t> picture_;         // The picture behind the page, ready for words.
  std::optional<std::string> pictured_;  // Whose it is: a game's name, or "" for the games' page.
  std::string newcomer_;     // Whose name is on it.
  std::string played_;       // The game last started here, whose page shows why it stopped.
  std::string settings_link_;  // Asked for on reaching the settings page: asking ends the last.

  // How far the factory reset has got: nothing yet, one tap, two taps, the twist left, and done.
  enum class Reset { idle, tapped, armed, left, done };
  Reset reset_ = Reset::idle;
  bool cancelled_ = false;  // The last try was cancelled, which the page says until it is left.
};

}  // namespace engine
