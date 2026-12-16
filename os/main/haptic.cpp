// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Set up as Waveshare's demo does (an ERM motor in open loop, ROM library A, internal trigger),
// as the owner's ha-dial project and the Would I Lie to Yule prototype do. One community survey
// of this board reports an LRA motor instead; the clicks were felt and liked as they are.
#include "haptic.h"

#include <initializer_list>

#include "esp_log.h"

namespace haptic {
namespace {

const char *const tag = "haptic";
constexpr uint16_t address = 0x5A;
constexpr int timeout_ms = 50;
i2c_master_dev_handle_t device = nullptr;

esp_err_t write(uint8_t reg, uint8_t value) {
  const uint8_t data[2] = {reg, value};
  return i2c_master_transmit(device, data, sizeof data, timeout_ms);
}

uint8_t read(uint8_t reg) {
  uint8_t value = 0;
  i2c_master_transmit_receive(device, &reg, 1, &value, 1, timeout_ms);
  return value;
}

}  // namespace

bool start(i2c_master_bus_handle_t bus) {
  i2c_device_config_t config{};
  config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
  config.device_address = address;
  config.scl_speed_hz = 400 * 1000;
  ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &config, &device));

  const esp_err_t err = write(0x01, 0x00);  // MODE: out of standby, internal trigger.
  if (err != ESP_OK) {
    ESP_LOGE(tag, "The haptic driver didn't answer on I2C (%s): there will be no clicks", esp_err_to_name(err));
    i2c_master_bus_rm_device(device);
    device = nullptr;
    return false;
  }

  write(0x02, 0x00);                                              // RTPIN: no real-time playback.
  for (uint8_t reg : {0x0D, 0x0E, 0x0F, 0x10}) write(reg, 0x00);  // No overdrive, sustain or brake.
  write(0x13, 0x64);                                              // AUDIOMAX.
  write(0x1A, read(0x1A) & 0x7F);                                 // FEEDBACK: an ERM, not an LRA.
  write(0x1D, read(0x1D) | 0x20);                                 // CONTROL3: ERM open loop.
  write(0x03, 1);                                                 // LIBRARY: ERM library A.
  ESP_LOGI(tag, "Started");
  return true;
}

void play(uint8_t effect) {
  if (device == nullptr) return;
  write(0x04, effect);  // WAVESEQ1.
  write(0x05, 0);       // WAVESEQ2: the sequence ends.
  write(0x0C, 1);       // GO.
}

}  // namespace haptic
