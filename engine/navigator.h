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
//   Then, either way, a page for each game on the card. A tap starts the game, and the page
//   says how many are at the table. If the game stopped by itself, its page says why.
//   Then the code for the knob's settings. Its link is asked for once, on reaching the page,
//   because asking ends the last.
//   Last is the factory reset. It takes two taps, a twist left and a twist right,
//   in that order, and the page says which comes next. Anything else on the way cancels it,
//   so it can't be done by a knob knocked about in a bag. Until the first tap a twist moves
//   between the pages as it does everywhere else.
//
// The moment someone takes a seat while one of the joining pages is showing, the screen says
// they are in and asks for the knob to be passed on, as the Yule prototype did. A tap or a
// twist there shows the first joining page to the next player.
#pragma once
#include <string>
#include <vector>
#include "game.h"

namespace engine {

class Navigator : public Game {
 public:
  enum class Page { welcome, wifi, joined, page, game, settings, reset, passed };

  void start(Console &console) override;
  void turned(int detents) override;
  void touched(const Touch &touch) override;
  bool seated(int seat) override;
  void said(int, std::string_view) override {}
  void woke() override {}
  void network_changed() override;
  void games_changed() override;
  void draw(Canvas &canvas) override;

  Page page() const { return passed_ ? Page::passed : pages_[at_]; }
  // What the code on this page says to a phone, or nothing if the page has no code.
  std::string code() const;

 private:
  bool arrange();
  int first(Page page) const;
  void show(int at, const std::string &why);
  void reset_step(bool right, const char *done);
  const Choice &chosen() const;

  Console *console_ = nullptr;
  Network network_{};
  std::vector<Page> pages_;  // The pages there are now, in order, with one `game` for each game.
  int at_ = 0;               // Which of them is showing, unless the pass-on page is.
  bool passed_ = false;      // The pass-on page is showing. It is not one of the round.
  std::string newcomer_;     // Whose name is on it.
  std::string played_;       // The game last started here, whose page shows why it stopped.
  std::string settings_link_;  // Asked for on reaching the settings page: asking ends the last.

  // How far the factory reset has got: nothing yet, one tap, two taps, the twist left, and done.
  enum class Reset { idle, tapped, armed, left, done };
  Reset reset_ = Reset::idle;
  bool cancelled_ = false;  // The last try was cancelled, which the page says until it is left.
};

}  // namespace engine
