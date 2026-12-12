// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Everything that happens (a detent, a finger, a phone, a timer) is put on one queue, from
// whichever task or interrupt saw it, and run() takes them off one at a time. That is how the
// contract's promise of one thread is kept, and why nothing here or in the engine needs a lock.
#include "board.h"

#include <cstdio>
#include <memory>
#include <set>
#include "../../engine/gestures.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "haptic.h"
#include "knob.h"
#include "phones.h"
#include "screen.h"

namespace board {
namespace {

const char *const tag = "board";

enum class Kind : uint8_t { turned, finger, finger_check, hold, wake, joined, said, gone };
struct Event {
  Kind kind;
  int phone = 0;
  std::string *message = nullptr;  // Owned by the event, for `said`.
};

// Calibration: the touch controller interrupts over and over while a finger is down and goes
// quiet when it lifts. This long without an interrupt is taken for the finger coming up.
// Untried: if one touch is reported as several, raise it.
constexpr uint64_t release_ms = 80;

QueueHandle_t queue = nullptr;

// False if the queue was full and the event is lost.
bool post(const Event &event) { return xQueueSend(queue, &event, 0) == pdTRUE; }

void post_or_log(Kind kind) {
  if (!post({kind})) ESP_LOGE(tag, "The event queue is full: event %d is lost", static_cast<int>(kind));
}

// Lost touch interrupts can't be logged from the interrupt, and don't matter: the next one, or
// the release timer, catches up.
void finger_seen() {
  const Event event{Kind::finger};
  BaseType_t higher = pdFALSE;
  xQueueSendFromISR(queue, &event, &higher);
  portYIELD_FROM_ISR(higher);
}

// A one-shot timer that posts an event. It lasts as long as the firmware.
class Timer {
 public:
  explicit Timer(Kind kind) : kind_(kind) {}

  void start() {
    esp_timer_create_args_t args{};
    args.callback = [](void *self) { post_or_log(static_cast<Timer *>(self)->kind_); };
    args.arg = this;
    args.name = "board";
    ESP_ERROR_CHECK(esp_timer_create(&args, &timer_));
  }

  // Fires once when the clock reaches `at`, replacing any time set before. `never` only cancels.
  void set(uint64_t at, uint64_t now) {
    esp_timer_stop(timer_);  // An error only says it wasn't running.
    if (at == engine::Board::never) return;
    ESP_ERROR_CHECK(esp_timer_start_once(timer_, (at > now ? at - now : 0) * 1000));
  }

 private:
  Kind kind_;
  esp_timer_handle_t timer_ = nullptr;
};

class Knob : public engine::Board {
 public:
  void listen(engine::Events &events) override { events_ = &events; }

  void show(const engine::Frame &frame) override {
    static_assert(engine::screen_size == screen::size);
    const int64_t began = esp_timer_get_time();
    screen::show(frame.data());
    // Said once at start-up, as a measure to watch, and for every frame when debugging.
    static bool said = false;
    ESP_LOG_LEVEL(said ? ESP_LOG_DEBUG : ESP_LOG_INFO, tag, "Frame sent in %lld ms", (esp_timer_get_time() - began) / 1000);
    said = true;
  }

  void click(engine::Click click) override {
    haptic::play(click == engine::Click::tick ? haptic::tick : haptic::tap);
  }

  bool send(int phone, std::string_view message) override {
    return phones_.count(phone) == 1 && phones::send(phone, message);
  }

  void drop(int phone) override {
    if (phones_.erase(phone) == 1) phones::drop(phone);
  }

  bool read(std::string_view path, std::vector<uint8_t> &into) override {
    into.clear();
    if (path.find("..") != std::string_view::npos) {
      ESP_LOGE(tag, "Refused to read %.*s: it climbs out of the card", static_cast<int>(path.size()), path.data());
      return false;
    }

    const std::string full = std::string(card_root) + "/" + std::string(path);
    const std::unique_ptr<FILE, int (*)(FILE *)> file(fopen(full.c_str(), "rb"), fclose);
    if (!file) {
      ESP_LOGW(tag, "Couldn't open %s", full.c_str());
      return false;
    }

    fseek(file.get(), 0, SEEK_END);
    const long size = ftell(file.get());
    fseek(file.get(), 0, SEEK_SET);
    if (size < 0) return false;
    into.resize(size);
    if (fread(into.data(), 1, size, file.get()) != static_cast<size_t>(size)) {
      ESP_LOGE(tag, "Couldn't read all of %s", full.c_str());
      into.clear();
      return false;
    }
    return true;
  }

  uint64_t now() override { return esp_timer_get_time() / 1000; }

  void wake_at(uint64_t time) override {
    wake_ = time;
    wake_timer_.set(time, now());
  }

  uint32_t random() override { return esp_random(); }

  void start_timers() {
    wake_timer_.start();
    hold_timer_.start();
    release_timer_.start();
  }

  void handle(const Event &event) {
    const std::unique_ptr<std::string> message(event.message);
    switch (event.kind) {
      case Kind::turned:
        if (const int detents = knob::take()) events_->turned(detents);
        break;
      case Kind::finger:
        finger();
        break;
      case Kind::finger_check:
        // The timer may have fired just as another interrupt came. Only a real silence counts.
        if (finger_ && now() - finger_at_ >= release_ms) lifted();
        break;
      case Kind::hold:
        if (const auto touch = gestures_.held(now())) events_->touched(*touch);
        break;
      case Kind::wake:
        // A wake that was replaced or cancelled after its timer fired is not delivered.
        if (wake_ != never && now() >= wake_) {
          wake_ = never;
          events_->woke();
        }
        break;
      case Kind::joined:
        phones_.insert(event.phone);
        events_->joined(event.phone);
        break;
      case Kind::said:
        // Something a phone said before it was dropped may still be in the queue.
        if (phones_.count(event.phone) == 1) events_->said(event.phone, *message);
        break;
      case Kind::gone:
        if (phones_.erase(event.phone) == 1) events_->gone(event.phone);
        break;
    }
  }

 private:
  // The touch controller interrupted: the finger is down, has moved, or has just lifted.
  void finger() {
    int x, y;
    if (!screen::touched(x, y)) {
      if (finger_) lifted();
      return;
    }

    const uint64_t time = now();
    if (!finger_) {
      finger_ = true;
      gestures_.down({x, y}, time);
    } else if (const auto touch = gestures_.moved({x, y})) {
      events_->touched(*touch);
    }
    finger_at_ = time;
    release_timer_.set(time + release_ms, time);
    hold_timer_.set(gestures_.hold_at(), time);
  }

  void lifted() {
    const uint64_t time = now();
    finger_ = false;
    release_timer_.set(never, time);
    hold_timer_.set(never, time);
    if (const auto touch = gestures_.up(time)) events_->touched(*touch);
  }

  engine::Events *events_ = nullptr;
  std::set<int> phones_;  // The connections the engine knows and hasn't dropped.
  uint64_t wake_ = never;
  Timer wake_timer_{Kind::wake}, hold_timer_{Kind::hold}, release_timer_{Kind::finger_check};
  engine::Gestures gestures_;
  bool finger_ = false;
  uint64_t finger_at_ = 0;  // When the controller last reported the finger.
};

Knob the_knob;

}  // namespace

engine::Board &start(i2c_master_bus_handle_t bus) {
  queue = xQueueCreate(64, sizeof(Event));
  if (queue == nullptr) abort();

  the_knob.start_timers();
  screen::start(bus, finger_seen);
  haptic::start(bus);
  knob::start([] { post_or_log(Kind::turned); });
  phones::start();
  return the_knob;
}

void run() {
  while (true) {
    Event event;
    xQueueReceive(queue, &event, portMAX_DELAY);
    // The touch controller interrupts faster than a frame can be drawn. Each interrupt only says
    // to look where the finger is now, so a run of them waiting is one look, at the latest place.
    Event next;
    while (event.kind == Kind::finger && xQueuePeek(queue, &next, 0) == pdTRUE && next.kind == Kind::finger)
      xQueueReceive(queue, &next, 0);
    the_knob.handle(event);
  }
}

void phone_joined(int phone) {
  if (post({Kind::joined, phone})) return;
  // The engine will never hear of this phone, so it can't stay connected.
  ESP_LOGE(tag, "The event queue is full: phone %d is turned away", phone);
  phones::drop(phone);
}

void phone_said(int phone, std::unique_ptr<std::string> message) {
  if (post({Kind::said, phone, message.get()})) {
    message.release();  // The event has it now, and handle() frees it.
    return;
  }
  ESP_LOGE(tag, "The event queue is full: a message from phone %d is lost", phone);
}

void phone_gone(int phone) {
  if (!post({Kind::gone, phone})) ESP_LOGE(tag, "The event queue is full: phone %d leaving is lost", phone);
}

}  // namespace board
