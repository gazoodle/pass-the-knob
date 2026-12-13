// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
#include "navigator.h"

#include <algorithm>
#include <cmath>
#include "picture.h"

namespace engine {
namespace {

constexpr Colour background = rgb(10, 22, 58), accent = rgb(255, 196, 64), faint = rgb(90, 104, 150);
constexpr Colour warning = rgb(255, 120, 100), button = rgb(192, 57, 43), soft = rgb(205, 210, 228);
constexpr int middle = screen_size / 2;
constexpr const char *names[] = {"the welcome",    "the Wi-Fi code",    "the instruction",   "the page's code", "the games",
                                 "a game's page",  "the objection",     "the settings code", "the factory reset", "the pass-on page"};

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

// Who a game says it is for, as the objection puts it.
std::string made_for(const Choice &game) {
  const auto players = [](int count) { return std::to_string(count) + (count == 1 ? " player" : " players"); };
  if (game.most == 0) return "Played on the knob alone";
  if (game.most < 0) return "For " + std::to_string(game.fewest) + " or more players";
  if (game.fewest == 0) return "For up to " + players(game.most);
  if (game.fewest == game.most) return "For " + players(game.most);
  return "For " + std::to_string(game.fewest) + " to " + players(game.most);
}

std::string at_the_table(int seats, const char *nobody) {
  return seats == 0 ? nobody : std::to_string(seats) + (seats == 1 ? " is at the table" : " are at the table");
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
