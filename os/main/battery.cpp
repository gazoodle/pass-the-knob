// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "battery.h"

#include <atomic>
#include <cstdio>
#include <initializer_list>
#include "../../engine/power.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "pins.h"

namespace battery {
namespace {

const char *const tag = "battery";

// Calibration: the board halves the battery's voltage on its way to the pin. The figure is from
// a community project (pins.h) and has not been checked against a meter: if the voltage here
// disagrees with one, this is the number to change.
constexpr int divider = 2;
constexpr int samples = 8;

// Calibration: the factory firmware's picture has a bar above each of these, as measured on
// the bench (docs/battery-bench.md).
constexpr int edges_mv[] = {3600, 3750, 3900, 4000};
// Calibration: below this a firmware is not started on. It is where the last bar goes.
constexpr int low_mv = edges_mv[0];
// Calibration: at this the knob switches itself off (owner, 2026-12-22: "build the switch-off
// at 3.2V"). On the run-down of that day a 600 mAh cell held about 3.35 V for eight minutes,
// then went from 3.2 V to 3.0 V in five and to 2.6 V in five more, where the knob died.
constexpr int off_mv = 3200;
// Calibration: how many readings the bars are made from, which is half a minute of the
// board's heartbeats. The figure is the builder's.
constexpr int window = 6;

// How many bars a voltage is.
constexpr int quarters(int mv) {
  int bars = 0;
  for (const int edge : edges_mv) bars += mv > edge;
  return bars;
}
static_assert(quarters(3600) == 0 && quarters(3680) == 1 && quarters(3900) == 2 && quarters(3902) == 3 && quarters(4200) == 4);

// What the readings say of the knob's power. One reading is not believed: on 2026-12-22 a
// cell at 3.68 V was read once more than 100 mV lower, under some load, and the knob warned
// that its battery was empty. A load only ever makes a reading lower, so the bars are those
// of the highest of the last few, and nothing is said of the cell until there are that many.
// On the battery the bars only go down, since a cell in use gains nothing: the same day a
// cell at the edge of its last bar went back and forth over it and was warned of four times.
// USB is the charger's voltage, which no cell reaches, so one reading is enough for that,
// and the bars start again when the plug comes out.
struct Gauge {
  int recent[window] = {}, readings = 0, bars = 4;
  bool spent = false;  // On the battery, with every one of the last readings at its end.

  constexpr engine::Power feed(int mv) {
    if (mv == 0) return {};
    if (mv > charger_mv) return readings = 0, bars = 4, spent = false, engine::Power{engine::Power::Source::usb, 0};
    recent[readings++ % window] = mv;
    if (readings < window) return {};
    readings = window + readings % window;  // Still full, and never too large to count.

    int highest = 0;
    for (const int reading : recent) highest = reading > highest ? reading : highest;
    if (quarters(highest) < bars) bars = quarters(highest);
    spent = highest <= off_mv;
    return {engine::Power::Source::battery, bars};
  }
};

// The bars after these readings, or -1 while nothing is known of the cell and -2 on USB.
constexpr int after(std::initializer_list<int> readings) {
  Gauge gauge;
  engine::Power power;
  for (const int mv : readings) power = gauge.feed(mv);
  return power.source == engine::Power::Source::battery ? power.bars : power.source == engine::Power::Source::usb ? -2 : -1;
}
// Nothing is said until the window is full, and USB is said at once.
static_assert(after({3700, 3700, 3700, 3700, 3700}) == -1 && after({3700, 3700, 3700, 3700, 3700, 3700}) == 1 && after({4700}) == -2);
// One low reading among six changes nothing, and six of them take the bar.
static_assert(after({3700, 3700, 3700, 3700, 3700, 3700, 3500}) == 1 && after({3700, 3500, 3500, 3500, 3500, 3500, 3500}) == 0);
// A bar that has gone doesn't come back, until the knob has been plugged in.
static_assert(after({3700, 3700, 3700, 3700, 3700, 3700, 3800, 3800, 3800, 3800, 3800, 3800}) == 1);
static_assert(after({3700, 3700, 3700, 3700, 3700, 3700, 4700, 3800, 3800, 3800, 3800, 3800}) == -1 &&
              after({3700, 3700, 3700, 3700, 3700, 3700, 4700, 3800, 3800, 3800, 3800, 3800, 3800}) == 2);

// The cell is at its end only when six readings say so, and never on USB.
constexpr bool ended(std::initializer_list<int> readings) {
  Gauge gauge;
  for (const int mv : readings) gauge.feed(mv);
  return gauge.spent;
}
static_assert(ended({3200, 3100, 3100, 3100, 3100, 3100}) && !ended({3100, 3100, 3100, 3100, 3100}));
static_assert(!ended({3210, 3100, 3100, 3100, 3100, 3100}) && !ended({3100, 3100, 3100, 3100, 3100, 3100, 4700}));

Gauge gauge;  // Fed by the board's task alone, after start().
// What the gauge last said, for whichever task asks: the source, and the bars in the low bits.
std::atomic<int> kept{0};

engine::Power sample(int mv) {
  const engine::Power power = gauge.feed(mv);
  kept = static_cast<int>(power.source) * 8 + power.bars;
  return power;
}

std::string sentence(int mv, const engine::Power &power) {
  if (mv == 0) return "Battery: its voltage can't be read.";

  char text[96];
  snprintf(text, sizeof text, "Battery: %d.%02d V at the supply. %s.", mv / 1000, mv % 1000 / 10, engine::power_words(power).c_str());
  return text;
}

adc_oneshot_unit_handle_t unit = nullptr;
adc_cali_handle_t calibration = nullptr;
adc_channel_t channel;
bool ready = false;

}  // namespace

void start() {
  adc_unit_t which;
  esp_err_t err = adc_oneshot_io_to_channel(pins::battery, &which, &channel);

  adc_oneshot_unit_init_cfg_t init{};
  init.unit_id = which;
  if (err == ESP_OK) err = adc_oneshot_new_unit(&init, &unit);

  adc_oneshot_chan_cfg_t config{};
  config.atten = ADC_ATTEN_DB_12;  // Reads up to about 3.1 V, and half a full cell is 2.1 V.
  config.bitwidth = ADC_BITWIDTH_DEFAULT;
  if (err == ESP_OK) err = adc_oneshot_config_channel(unit, channel, &config);

  adc_cali_curve_fitting_config_t curve{};
  curve.unit_id = which;
  curve.chan = channel;
  curve.atten = config.atten;
  curve.bitwidth = config.bitwidth;
  if (err == ESP_OK) err = adc_cali_create_scheme_curve_fitting(&curve, &calibration);

  ready = err == ESP_OK;
  if (ready) ESP_LOGI(tag, "%s", report().c_str());
  else ESP_LOGE(tag, "The battery can't be read: %s", esp_err_to_name(err));
}

int millivolts() {
  if (!ready) return 0;

  int total = 0;
  for (int sample = 0; sample < samples; ++sample) {
    int at_pin;
    const esp_err_t err = adc_oneshot_get_calibrated_result(unit, calibration, channel, &at_pin);
    if (err != ESP_OK) {
      ESP_LOGE(tag, "The battery's voltage couldn't be read: %s", esp_err_to_name(err));
      return 0;
    }
    total += at_pin;
  }
  return total / samples * divider;
}

// The voltage as it is this moment, and the words for what the last few readings made of it.
std::string report() { return sentence(millivolts(), level()); }

engine::Power level() {
  const int now = kept;
  return {static_cast<engine::Power::Source>(now / 8), now % 8};
}

bool changed(engine::Power &now) {
  static engine::Power told;
  const int mv = millivolts();
  now = sample(mv);
  const bool differs = now.source != told.source || now.bars != told.bars;
  // Each change is logged with its voltage, so a cell that ran down leaves its curve behind.
  if (differs) ESP_LOGI(tag, "%s", sentence(mv, now).c_str());
  told = now;
  return differs;
}

bool spent() { return gauge.spent; }

bool low() {
  const int mv = millivolts();
  return mv != 0 && mv < low_mv;
}

}  // namespace battery
