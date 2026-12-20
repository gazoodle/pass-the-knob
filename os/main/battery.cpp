// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "battery.h"

#include <atomic>
#include <cstdio>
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
// Calibration: a bar that is shown stays until the reading is this far under its edge. Why: on
// the bench at 4.0 V the reading wandered either side of the edge and the picture flicked
// between three bars and four. The figure is the builder's and hasn't been tried on a cell.
constexpr int slack_mv = 30;
// Calibration: below this a firmware is not started on. It is where the last bar goes.
constexpr int low_mv = edges_mv[0];

// How many bars a reading is, given how many were shown before it.
constexpr int quarters(int mv, int shown) {
  int bars = 0;
  for (const int edge : edges_mv) bars += mv > edge - (bars < shown ? slack_mv : 0);
  return bars;
}
static_assert(quarters(3600, 0) == 0 && quarters(3680, 0) == 1 && quarters(3900, 0) == 2 && quarters(3902, 0) == 3 &&
              quarters(4200, 0) == 4);
// A falling cell keeps its bar for the slack, a rising one gains it only above the edge, and
// only the bar at the edge is kept.
static_assert(quarters(3980, 4) == 4 && quarters(3980, 3) == 3 && quarters(3969, 4) == 3 && quarters(3580, 4) == 1 &&
              quarters(3560, 1) == 0);

std::atomic<int> shown{0};

// What a reading says of the knob's power.
engine::Power read(int mv) {
  if (mv == 0) return {};
  // On USB the supply is the charger's, so nothing is known of the cell, and the bars start
  // again when the plug comes out.
  if (mv > charger_mv) return shown = 0, engine::Power{engine::Power::Source::usb, 0};
  return {engine::Power::Source::battery, shown = quarters(mv, shown)};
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

std::string report() {
  const int mv = millivolts();
  if (mv == 0) return "Battery: its voltage can't be read.";

  char text[96];
  snprintf(text, sizeof text, "Battery: %d.%02d V at the supply. %s.", mv / 1000, mv % 1000 / 10,
           engine::power_words(read(mv)).c_str());
  return text;
}

engine::Power level() { return read(millivolts()); }

bool changed(engine::Power &now) {
  static engine::Power told;
  now = level();
  const bool differs = now.source != told.source || now.bars != told.bars;
  told = now;
  return differs;
}

bool low() {
  const int mv = millivolts();
  return mv != 0 && mv < low_mv;
}

}  // namespace battery
