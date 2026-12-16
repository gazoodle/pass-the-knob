// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 AND Apache-2.0
//
// The PolyForm terms apply to Gazoodle's changes. Original decoder from the Waveshare demo:
// Copyright (c) 2016-2024 Espressif Systems (Shanghai) CO LTD
// Modified by planevina 2025-01-20. Apache-2.0 (see LICENSES/Apache-2.0.txt).
// Gazoodle adapted the contact sampling and counting for the Knob's C++ driver.
//
// Ported from the Would I Lie to Yule prototype (firmware/yule.h), which took it from the
// owner's ha-dial project (tools/meter-prototype/firmware/knob.h), a port of Waveshare's demo
// decoder (bidi_switch_knob.c).
#include "knob.h"

#include <atomic>
#include "driver/gpio.h"
#include "esp_timer.h"
#include "pins.h"

namespace knob {
namespace {

// The knob isn't quadrature. It has two contacts, one for each direction: a detent pulls one pin
// low clockwise and the other anticlockwise. The contact closes as the detent is climbed and lets
// go at the click, so a detent counts when its pin releases after at least two low samples, 3 ms
// apart. Counting when the contact closes was tried, and stepped before the click.
constexpr uint64_t sample_us = 3000;

// Calibration: one click sometimes pulses its contact a second time as the knob settles. Measured
// on this board: ten slow clicks counted eleven, the extra pulse starting 123 ms after the first
// let go. A pulse that starts within this many samples of the last one on the same pin is taken
// for that and ignored, unless the knob is spinning, when quick pulses are real detents. A spin
// therefore drops its second detent. Lower this if quick single clicks go missing.
constexpr int rebound_samples = 83;  // 250 ms.

struct Channel {
  gpio_num_t pin;
  int step;
  int low_for = 0, high_for = rebound_samples;
  bool spinning = false;
};
Channel channels[2] = {{pins::knob_clockwise, +1}, {pins::knob_anticlockwise, -1}};

std::atomic<int> turns{0};
void (*turn_seen)() = nullptr;

void sample(void *) {
  for (Channel &channel : channels) {
    if (gpio_get_level(channel.pin) == 0) {
      ++channel.low_for;
      continue;
    }

    if (channel.low_for >= 2) {  // A pulse has just let go. One low sample is bounce.
      const bool soon = channel.high_for < rebound_samples;
      if (!soon || channel.spinning) {
        turns += channel.step;
        turn_seen();
      }
      channel.spinning = soon;
      channel.high_for = 0;
    }
    channel.low_for = 0;
    if (channel.high_for < rebound_samples) ++channel.high_for;
  }
}

}  // namespace

void start(void (*on_turn)()) {
  turn_seen = on_turn;
  for (const Channel &channel : channels) {
    gpio_config_t io{};
    io.pin_bit_mask = 1ULL << channel.pin;
    io.mode = GPIO_MODE_INPUT;
    io.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&io));
  }

  // The timer runs for the life of the firmware, so nothing stops it.
  esp_timer_create_args_t args{};
  args.callback = sample;
  args.name = "knob";
  esp_timer_handle_t timer;
  ESP_ERROR_CHECK(esp_timer_create(&args, &timer));
  ESP_ERROR_CHECK(esp_timer_start_periodic(timer, sample_us));
}

int take() { return turns.exchange(0); }

}  // namespace knob
