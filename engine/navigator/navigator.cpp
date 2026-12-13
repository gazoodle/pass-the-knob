// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the navigator does: the pages there are, and what a twist, a touch, a newcomer or a
// change of network or card does to them. drawing.cpp draws them.
#include "../navigator.h"

#include <algorithm>

namespace engine {
namespace {

constexpr const char *names[] = {"the welcome",    "the Wi-Fi code",    "the instruction",   "the page's code", "the games",
                                 "a game's page",  "the objection",     "the settings code", "the factory reset", "the pass-on page"};

}  // namespace

void Navigator::start(Console &console) {
  console_ = &console;
  network_ = console.network();
  arrange();
  show(0, "the knob started");
}

// Works out the pages there are now. False if the one that was showing is no longer among
// them, when the first is: the caller says why it is shown.
bool Navigator::arrange() {
  const Page was = pages_.empty() ? Page::welcome : pages_[at_];

  if (network_.own) pages_ = {Page::welcome, Page::wifi, Page::joined, Page::page};
  else pages_ = {Page::page};
  pages_.insert(pages_.end(), {Page::directory, Page::settings, Page::reset});

  at_ = first(was);
  if (at_ >= 0) return true;
  at_ = 0;
  return false;
}

// Where the first page of this kind is, or -1.
int Navigator::first(Page page) const {
  const auto found = std::find(pages_.begin(), pages_.end(), page);
  return found == pages_.end() ? -1 : static_cast<int>(found - pages_.begin());
}


void Navigator::show(int at, const std::string &why) {
  at_ = at;
  passed_ = browsing_ = objecting_ = false;
  if (pages_[at_] == Page::settings) settings_link_ = console_->config_link();
  cancelled_ = false;
  console_->log(std::string("Showing ") + names[static_cast<int>(pages_[at_])] + ", because " + why);
  console_->redraw();
}

// Shows a game's page, in the games.
void Navigator::browse(int game, const std::string &why) {
  game_ = game;
  browsed_ = chosen().name;
  browsing_ = true;
  objecting_ = false;
  console_->log("Showing " + chosen().title + "'s page, because " + why);
  console_->redraw();
}

void Navigator::play() {
  played_ = chosen().name;
  objecting_ = false;
  // The picture is a whole screen's worth of memory, which the game may want.
  picture_ = {};
  pictured_.reset();
  console_->click(Click::tap);
  console_->log("Starting " + chosen().title + ", because its page was tapped");
  console_->play(chosen());
}

// One step of the factory reset. `right` says whether what was done is what comes next.
void Navigator::reset_step(bool right, const char *done) {
  if (!right) {
    reset_ = Reset::idle;
    cancelled_ = true;
    console_->click(Click::tick);
    console_->log(std::string("Factory reset cancelled: ") + done);
  } else {
    reset_ = static_cast<Reset>(static_cast<int>(reset_) + 1);
    cancelled_ = false;
    console_->click(Click::tap);
    console_->log(std::string("Factory reset: ") + done);
    if (reset_ == Reset::done) console_->factory_reset();
  }
  console_->redraw();
}

void Navigator::touched(const Touch &touch) {
  // A drag's movements are not actions of their own: the swipe that ends it is.
  if (touch.gesture == Gesture::moving) return;
  // The second of two quick taps is told as a double tap.
  const bool tap = touch.gesture == Gesture::tap || touch.gesture == Gesture::double_tap;

  if (passed_) {
    if (!tap) return;
    console_->click(Click::tap);
    return show(network_.own ? first(Page::wifi) : first(Page::page), "the knob was passed on");
  }
  if (browsing_) {
    // A hold goes back: from the objection to the game's page, and from there up to the round.
    if (touch.gesture == Gesture::hold) {
      console_->click(Click::tick);
      return objecting_ ? browse(game_, "the objection was held") : show(at_, "a game's page was held");
    }
    if (!tap) return;
    if (objecting_ || chosen().suits(console_->seats())) return play();

    objecting_ = true;
    console_->click(Click::tick);
    console_->log("Objecting to " + chosen().title + ": " + made_for(chosen()) + ", and " + at_the_table(console_->seats(), "nobody is at the table"));
    return console_->redraw();
  }
  if (pages_[at_] == Page::directory) {
    if (!tap || console_->games().empty()) return;
    console_->click(Click::tap);
    return browse(std::min(game_, static_cast<int>(console_->games().size()) - 1), "the games were opened");
  }
  if (pages_[at_] != Page::reset || reset_ == Reset::done) return;

  if (reset_ == Reset::idle) {
    if (tap) reset_step(true, "tapped once");
  } else if (reset_ == Reset::tapped) {
    reset_step(tap, tap ? "tapped twice" : "the screen was touched another way");
  } else {
    reset_step(false, "the screen was touched when a twist was wanted");
  }
}

// One page for each event, however far the knob went, so a quick twist can't skip a page.
void Navigator::turned(int detents) {
  if (passed_) {
    console_->click(Click::tick);
    return show(network_.own ? first(Page::wifi) : first(Page::page), "the knob was passed on");
  }
  if (browsing_) {
    const int to = std::clamp(game_ + (detents > 0 ? 1 : -1), 0, static_cast<int>(console_->games().size()) - 1);
    if (to == game_ && !objecting_) return;
    console_->click(Click::tick);
    return browse(objecting_ ? game_ : to, "the knob was turned");
  }
  if (reset_ == Reset::done) return;
  if (reset_ == Reset::tapped) return reset_step(false, "the knob was turned when a tap was wanted");
  if (reset_ == Reset::armed) return reset_step(detents < 0, detents < 0 ? "twisted left" : "twisted right first");
  if (reset_ == Reset::left) return reset_step(detents > 0, detents > 0 ? "twisted right, so everything is forgotten" : "twisted left again");

  const int to = std::clamp(at_ + (detents > 0 ? 1 : -1), 0, static_cast<int>(pages_.size()) - 1);
  if (to == at_) return;

  console_->click(Click::tick);
  show(to, "the knob was turned");
}

// Someone new is at the table. While the knob is going round for people to join, it says so
// and asks to be passed on. Anywhere else the page is only drawn again, with the new count.
bool Navigator::seated(int seat) {
  const Page showing = page();
  if (showing == Page::wifi || showing == Page::joined || showing == Page::page || showing == Page::passed) {
    passed_ = true;
    newcomer_ = console_->seat_name(seat);
    console_->click(Click::tap);
    console_->log("Showing the pass-on page, because " + newcomer_ + " took a seat");
  }
  // The newcomer may be the one the game was short of.
  if (objecting_ && chosen().suits(console_->seats())) objecting_ = false;
  console_->redraw();
  return true;
}

void Navigator::network_changed() {
  const Network before = network_;
  network_ = console_->network();

  const Page was = pages_[at_];
  if (!arrange()) return show(0, "the network changed");
  if (passed_) return console_->redraw();
  if (before.joined == 0 && network_.joined > 0 && (was == Page::welcome || was == Page::wifi))
    return show(first(Page::joined), "a phone joined the knob's Wi-Fi");
  // The link on show leads to the old address.
  if (was == Page::settings && network_.address != before.address) return show(at_, "the knob's address changed");
  console_->redraw();
}

void Navigator::games_changed() {
  pictured_.reset();  // A pack that was replaced may have a new picture.
  if (!browsing_) return console_->redraw();

  // The page stays on the same game if it is still there, and otherwise on the one now in its place.
  const std::vector<Choice> &games = console_->games();
  if (games.empty()) return show(at_, "the last game left the card");
  const auto same = std::find_if(games.begin(), games.end(), [&](const Choice &game) { return game.name == browsed_; });
  if (same == games.end()) return browse(std::min(game_, static_cast<int>(games.size()) - 1), "its game left the card");
  game_ = static_cast<int>(same - games.begin());
  console_->redraw();
}

}  // namespace engine
