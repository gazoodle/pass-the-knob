// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The navigator: the game the knob runs when no other is running. It is compiled into the
// firmware, so a knob with a blank card still shows its welcome. So far it gets a phone to
// the knob's pages; the menu of games comes with the games.
//
// The pages, one twist apart, in order:
//   On the knob's own Wi-Fi: the welcome, the code that joins a phone to the Wi-Fi, an
//   instruction to twist on, the code for the knob's page, and the code for its settings. The
//   screen moves to the instruction by itself the moment a phone joins the Wi-Fi, because on
//   2026-12-11 people scanned the first code and then didn't look for the second.
//   That is all a knob needs to play: it never has to be given a home network.
//   The settings link is asked for once, on reaching its page, because asking ends the last.
//   On a home network: the code for the knob's page, and the code for its settings. The home
//   network is never named or given as a code. The Wi-Fi code is only ever for the knob's own.
//   Last, either way, is the factory reset. It takes two taps, a twist left and a twist right,
//   in that order, and the page says which comes next. Anything else on the way cancels it,
//   so it can't be done by a knob knocked about in a bag. Until the first tap a twist moves
//   between the pages as it does everywhere else.
#pragma once
#include <string>
#include <vector>
#include "game.h"

namespace engine {

class Navigator : public Game {
 public:
  enum class Page { welcome, wifi, joined, page, settings, reset };

  void start(Console &console) override;
  void turned(int detents) override;
  void touched(const Touch &touch) override;
  void network_changed() override;
  void draw(Canvas &canvas) override;

  Page page() const { return page_; }
  // What the code on this page says to a phone, or nothing if the page has no code.
  std::string code() const;

 private:
  void arrange();
  void show(Page page, const char *why);
  void reset_step(bool right, const char *done);

  Console *console_ = nullptr;
  Network network_{};
  std::vector<Page> pages_;  // The pages there are now, in order. Never empty after start().
  Page page_ = Page::welcome;
  std::string settings_link_;  // Asked for on reaching the settings page: asking ends the last.

  // How far the factory reset has got: nothing yet, one tap, two taps, the twist left, and done.
  enum class Reset { idle, tapped, armed, left, done };
  Reset reset_ = Reset::idle;
  bool cancelled_ = false;  // The last try was cancelled, which the page says until it is left.
};

}  // namespace engine
