// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What to try:
//   Turn the knob: the colour changes, with a tick per detent.
//   Tap: a small dot. Double tap: a ring round it. Hold: a big dot, with a click as it holds.
//   Swipe: a dot where the finger went down and a line to where it came up. The line follows
//   the finger while it is dragged.
//   Hold then drag: the same, with the big dot at the start.
//   Double tap the middle: the screen turns a quarter. (That is the OS's own; the engine always
//   draws the right way up.)
//   Hold the middle: updates are allowed for five minutes, at http://192.168.4.1/update. (Also
//   the OS's own.)
//   The marks clear three seconds after the last touch.
//   A phone on the knob's network, at http://192.168.4.1/ or http://pass-the-knob.local/: what it says is sent to
//   every phone, and each touch and turn is sent to them all.
#include "bench.h"

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <set>
#include <string>
#include "esp_log.h"
#include "screen.h"
#include "update.h"

namespace bench {
namespace {

using engine::Frame;
using engine::Gesture;
using engine::Point;
using engine::screen_size;

const char *const tag = "bench";

constexpr uint16_t rgb(int red, int green, int blue) {
  return static_cast<uint16_t>(((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3));
}
constexpr uint16_t white = rgb(255, 255, 255);
// Twelve colours round the wheel, one per detent.
constexpr uint16_t wheel[12] = {rgb(200, 30, 30),  rgb(200, 110, 0),  rgb(190, 180, 0), rgb(90, 180, 0),
                                rgb(0, 160, 40),   rgb(0, 160, 130),  rgb(0, 140, 190), rgb(0, 70, 200),
                                rgb(70, 30, 200),  rgb(140, 20, 190), rgb(190, 20, 150), rgb(200, 20, 80)};
constexpr const char *names[] = {"tap", "double tap", "hold", "hold-drag", "north", "east", "south", "west", "moving"};
constexpr Point middle{screen_size / 2, screen_size / 2};
constexpr uint64_t marks_last_ms = 3000;

class Bench : public engine::Events {
 public:
  explicit Bench(engine::Board &board) : board_(board) {
    std::vector<uint8_t> page;
    if (board_.read("web/index.html", page)) ESP_LOGI(tag, "The card has a page of %u bytes", static_cast<unsigned>(page.size()));
    board_.listen(*this);
    draw();
  }

  void turned(int detents) override {
    hue_ += detents;
    board_.click(engine::Click::tick);
    tell("turned " + std::to_string(detents));
    draw();
  }

  void touched(const engine::Touch &touch) override {
    // A drag's movements are drawn but not told one by one: there are too many. They are
    // counted, and the count goes with whatever ends the drag.
    if (touch.gesture == Gesture::moving) {
      ++moves_;
      marked_ = true;
      mark_ = touch;
      board_.wake_at(board_.now() + marks_last_ms);
      draw();
      return;
    }

    const char *name = names[static_cast<int>(touch.gesture)];
    const std::string after = moves_ > 0 ? " after " + std::to_string(moves_) + " moves" : "";
    if (touch.gesture != Gesture::hold) moves_ = 0;
    tell(std::string(name) + after + " " + std::to_string(touch.down.x) + "," + std::to_string(touch.down.y) + " to " +
         std::to_string(touch.up.x) + "," + std::to_string(touch.up.y));

    if (touch.gesture == Gesture::double_tap && near(touch.down, middle, 50)) {
      screen::rotate(screen::rotation() + 1);
      marked_ = false;
    } else {
      marked_ = true;
      mark_ = touch;
    }
    if (touch.gesture == Gesture::hold && near(touch.down, middle, 50)) {
      update::allow();
      tell("updates are allowed for five minutes at /update");
    }
    if (touch.gesture != Gesture::hold_drag) board_.click(engine::Click::tap);
    board_.wake_at(board_.now() + marks_last_ms);
    draw();
  }

  void joined(int phone) override {
    phones_.insert(phone);
    board_.send(phone, "Hello, phone " + std::to_string(phone));
    tell("phone " + std::to_string(phone) + " joined");
  }

  void said(int phone, std::string_view message) override {
    // "drop" tries the board's drop(): the phone is put off and not reported as gone.
    if (message == "drop") {
      phones_.erase(phone);
      board_.drop(phone);
      tell("phone " + std::to_string(phone) + " was dropped");
      return;
    }
    tell("phone " + std::to_string(phone) + " said: " + std::string(message));
  }

  void gone(int phone) override {
    phones_.erase(phone);
    tell("phone " + std::to_string(phone) + " left");
  }

  void woke() override {
    marked_ = false;
    tell("marks cleared");
    draw();
  }

 private:
  static bool near(Point a, Point b, int radius) {
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) <= radius * radius;
  }

  // Logs it and sends it to every phone.
  void tell(const std::string &news) {
    ESP_LOGI(tag, "%s", news.c_str());
    for (const int phone : phones_)
      if (!board_.send(phone, news)) ESP_LOGW(tag, "Phone %d couldn't be sent to", phone);
  }

  void disc(Point centre, int radius, uint16_t colour) {
    for (int y = std::max(0, centre.y - radius); y <= std::min(screen_size - 1, centre.y + radius); ++y)
      for (int x = std::max(0, centre.x - radius); x <= std::min(screen_size - 1, centre.x + radius); ++x)
        if (near({x, y}, centre, radius)) (*frame_)[y * screen_size + x] = colour;
  }

  void line(Point from, Point to, uint16_t colour) {
    const int steps = std::max({std::abs(to.x - from.x), std::abs(to.y - from.y), 1});
    for (int step = 0; step <= steps; ++step)
      disc({from.x + (to.x - from.x) * step / steps, from.y + (to.y - from.y) * step / steps}, 2, colour);
  }

  void draw() {
    const uint16_t background = wheel[((hue_ % 12) + 12) % 12];
    frame_->fill(background);
    // An arrow at the top, so the way up shows.
    for (int y = 24; y < 84; ++y)
      for (int x = middle.x - (y - 24) / 2; x <= middle.x + (y - 24) / 2; ++x) (*frame_)[y * screen_size + x] = white;
    // The middle, where a double tap turns the screen.
    disc(middle, 50, white);
    disc(middle, 44, background);

    if (marked_) {
      const bool held = mark_.gesture == Gesture::hold || mark_.gesture == Gesture::hold_drag;
      if (mark_.gesture == Gesture::double_tap) {
        disc(mark_.down, 26, white);
        disc(mark_.down, 20, background);
      }
      line(mark_.down, mark_.up, white);
      disc(mark_.down, held ? 30 : 12, white);
    }
    board_.show(*frame_);
  }

  engine::Board &board_;
  std::unique_ptr<Frame> frame_ = std::make_unique<Frame>();
  std::set<int> phones_;
  int hue_ = 0;
  int moves_ = 0;  // Movements told since this drag began.
  bool marked_ = false;
  engine::Touch mark_{};
};

}  // namespace

void start(engine::Board &board) {
  static Bench bench(board);  // It lasts as long as the firmware.
}

}  // namespace bench
