// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
#include "navigator.h"

#include <algorithm>

namespace engine {
namespace {

constexpr Colour background = rgb(10, 22, 58), accent = rgb(255, 196, 64), faint = rgb(90, 104, 150);
constexpr int middle = screen_size / 2;
constexpr const char *names[] = {"the welcome",     "the Wi-Fi code",    "the instruction",
                                 "the page's code", "the settings code", "the factory reset"};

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

}  // namespace

void Navigator::start(Console &console) {
  console_ = &console;
  network_ = console.network();
  arrange();
  show(pages_.front(), "the knob started");
}

void Navigator::arrange() {
  if (network_.own)
    pages_ = {Page::welcome, Page::wifi, Page::joined, Page::page, Page::settings, Page::reset};
  else
    pages_ = {Page::page, Page::settings, Page::reset};
}

void Navigator::show(Page page, const char *why) {
  if (page == Page::settings) settings_link_ = console_->config_link();
  page_ = page;
  cancelled_ = false;
  console_->log(std::string("Showing ") + names[static_cast<int>(page)] + ", because " + why);
  console_->redraw();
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
  if (page_ != Page::reset || reset_ == Reset::done) return;
  // A drag's movements are not actions of their own: the swipe that ends it is.
  if (touch.gesture == Gesture::moving) return;

  // The second of two quick taps is told as a double tap.
  const bool tap = touch.gesture == Gesture::tap || touch.gesture == Gesture::double_tap;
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
  if (reset_ == Reset::done) return;
  if (reset_ == Reset::tapped) return reset_step(false, "the knob was turned when a tap was wanted");
  if (reset_ == Reset::armed) return reset_step(detents < 0, detents < 0 ? "twisted left" : "twisted right first");
  if (reset_ == Reset::left) return reset_step(detents > 0, detents > 0 ? "twisted right, so everything is forgotten" : "twisted left again");

  const int at = static_cast<int>(std::find(pages_.begin(), pages_.end(), page_) - pages_.begin());
  const int to = std::clamp(at + (detents > 0 ? 1 : -1), 0, static_cast<int>(pages_.size()) - 1);
  if (to == at) return;

  console_->click(Click::tick);
  show(pages_[to], "the knob was turned");
}

void Navigator::network_changed() {
  const Network before = network_;
  network_ = console_->network();
  arrange();

  if (std::find(pages_.begin(), pages_.end(), page_) == pages_.end()) return show(pages_.front(), "the network changed");
  if (before.joined == 0 && network_.joined > 0 && (page_ == Page::welcome || page_ == Page::wifi))
    return show(Page::joined, "a phone joined the knob's Wi-Fi");
  // The link on show leads to the old address.
  if (page_ == Page::settings && network_.address != before.address) return show(Page::settings, "the knob's address changed");
  console_->redraw();
}

std::string Navigator::code() const {
  switch (page_) {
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
  // The home Wi-Fi's name, if it fits where the screen is narrow.
  const std::string on = "Wi-Fi: " + network_.wifi_name;
  const std::string where = network_.own ? "Scan with your camera" : Canvas::width(small_font, on) <= 240 ? on : "On your home Wi-Fi";

  switch (page_) {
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

  // A dot for each page, with this one's lit, so it shows that a twist moves on.
  const int count = static_cast<int>(pages_.size());
  for (int dot = 0; dot < count; ++dot) {
    const bool here = pages_[dot] == page_;
    canvas.disc({middle + (2 * dot - (count - 1)) * 8, 332}, here ? 5 : 3, here ? white : faint);
  }
}

}  // namespace engine
