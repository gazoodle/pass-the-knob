// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "battery.h"

#include <algorithm>
#include <cstdio>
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
// ponytail: a straight line from flat to full. A lithium cell doesn't discharge in one, so the
// middle of the range reads a little off. Use the cell's curve if the percentage has to be right.
constexpr int flat_mv = 3300, full_mv = 4200;
constexpr int samples = 8;
// More than a cell can hold: the charger's own voltage, seen when the knob is on USB power
// with no cell fitted (4.8 V measured, 2026-12-13).
// ponytail: a cell being charged reads as a cell, so the knob then says "Battery". Read the
// charger's status pin, if the board brings one out, to say "charging".
constexpr int charger_mv = 4350;
// Calibration: below this a firmware is not started on. About a third left by the straight line
// above, chosen without a cell to try: the first cells arrive after 2026-12-15.
constexpr int low_mv = 3600;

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
  snprintf(text, sizeof text, "Battery: %d.%02d V, about %d%% if the knob is not on USB power.", mv / 1000, mv % 1000 / 10,
           std::clamp((mv - flat_mv) * 100 / (full_mv - flat_mv), 0, 100));
  return text;
}

std::string power() {
  const int mv = millivolts();
  if (mv == 0) return "Not known";
  if (mv > charger_mv) return "USB power";
  return "Battery " + std::to_string(std::clamp((mv - flat_mv) * 100 / (full_mv - flat_mv), 0, 100)) + "%";
}

bool low() {
  const int mv = millivolts();
  return mv != 0 && mv < low_mv;
}

}  // namespace battery
