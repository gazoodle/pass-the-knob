// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The other knob's two chips given this knob's firmwares, each only if it hasn't it already
// (clone.h).
#pragma once

#include <string>
#include <vector>

#include "esp_app_desc.h"
#include "esp_flash.h"
#include "esp_image_format.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "link.h"
#include "loader.h"

namespace clone {

// What a knob's two chips have of flash. Its second chip is an ESP32, whose bootloader is at
// `second_boot`, and what that chip has learnt lies from `second_learnt` to its first firmware
// slot at `second_first` (os/esp32/partitions.csv).
inline constexpr uint32_t knob_flash = 16 * 1024 * 1024, second_flash = 4 * 1024 * 1024;
inline constexpr uint32_t second_boot = 0x1000, second_learnt = 0x9000, second_first = 0x10000;

// A part of this knob's flash, and where it goes in the other's. With `blank`, nothing is read
// and that much of the other's is left erased.
struct Part {
  uint32_t from, size, to;
  bool blank = false;
};

// Why the other knob couldn't be given this one's Knob OS, or nothing if it has it.
inline std::string firmware() {
  // What goes across. The bootloader is as long as it is, in the room before the partition table.
  std::vector<uint8_t> boot(CONFIG_PARTITION_TABLE_OFFSET);
  if (esp_flash_read(nullptr, boot.data(), 0, boot.size()) != ESP_OK) return "this Knob couldn't read its own bootloader";
  while (!boot.empty() && boot.back() == 0xff) boot.pop_back();

  const esp_partition_t *running = esp_ota_get_running_partition();
  const esp_partition_t *first = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, nullptr);
  const esp_partition_t *settings = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_NVS, nullptr);
  const esp_partition_t *slot = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_OTA, nullptr);
  const esp_partition_pos_t where = {running->address, running->size};
  esp_image_metadata_t image{};
  if (!first || !settings || !slot || esp_image_get_metadata(&where, &image) != ESP_OK) return "this Knob couldn't read its own Knob OS";

  // The settings are left blank, so the clone starts as a new knob does, and so is the note of
  // which slot to start from, so it starts from the first, where Knob OS is put.
  const Part parts[] = {
      {0, whole(boot.size()), 0},
      {CONFIG_PARTITION_TABLE_OFFSET, 0x1000, CONFIG_PARTITION_TABLE_OFFSET},
      {0, settings->size, settings->address, true},
      {0, slot->size, slot->address, true},
      {running->address, whole(image.image_len), first->address},
  };
  const auto own = [](const Part &part) {
    return [&part](uint8_t *block, uint32_t at, uint32_t size) { return part.blank || esp_flash_read(nullptr, block, part.from + at, size) == ESP_OK; };
  };

  tell("Looking at the new Knob's Knob OS", true);
  Loader chip(espressif, loader_port, 15'000);
  if (!chip) return "the other Knob's main chip didn't answer";
  if (const std::string why = chip.connect(ESP32S3_CHIP, knob_flash); !why.empty()) return why;

  // A knob that has all of it already is left as it is, its settings too: it is a clone that
  // was stopped part way, or one being made again.
  bool has = true;
  for (const Part &part : parts) has = has && (part.blank || chip.has(part.to, part.size, own(part)));
  if (has) {
    ESP_LOGI(tag, "The other knob has this Knob OS already");
    chip.restart();
    return "";
  }

  uint64_t total = 0;
  for (const Part &part : parts) total += part.size;
  Gauge gauge{"Cloning Knob OS", total};
  gauge.add(0);
  for (const Part &part : parts)
    if (const std::string why = chip.write(part.to, part.size, gauge, own(part)); !why.empty()) return why;
  chip.restart();
  return "";
}

// One try at the other knob's second chip, at a speed.
inline std::string second_at(const std::string &image, uint32_t baud) {
  Loader chip(qinheng, bridge_port, 5000);
  if (!chip) return "the bridge to the other Knob's second chip didn't answer";
  if (const std::string why = chip.connect(ESP32_CHIP, second_flash, baud); !why.empty()) return why;

  const auto from = [&image](uint32_t start) {
    return [&image, start](uint8_t *block, uint32_t at, uint32_t size) {
      std::copy_n(image.data() + start + at, size, block);
      return true;
    };
  };
  // What it has learnt is no part of the firmware, so the two sides of that are compared.
  const uint32_t learnt = second_learnt - second_boot, first = second_first - second_boot;
  if (chip.has(second_boot, learnt, from(0)) && chip.has(second_first, image.size() - first, from(first))) {
    ESP_LOGI(tag, "The other knob's second chip has this firmware already");
    chip.restart();
    return "";
  }

  Gauge gauge{"Cloning the second chip", image.size()};
  gauge.add(0);
  const std::string why = chip.write(second_boot, image.size(), gauge, from(0));
  if (why.empty()) chip.restart();
  return why;
}

// Why the other knob's second chip couldn't be given this one's firmware, or nothing if it has
// it. It is behind a serial bridge that spoils what is sent fast, so it is tried more than
// once, and more slowly (owner, 2026-12-22: it "often barfs" at 460800).
inline std::string second() {
  tell("Reading this Knob's second chip", true);
  std::string image, why;
  if (!link_to_esp32::image(image, why)) return why;
  if (image.size() <= second_first - second_boot) return "this Knob's second chip gave too little to be its firmware";
  image.resize(whole(image.size()), '\xff');

  for (const uint32_t baud : {230400u, 115200u, 115200u}) {
    tell("Looking at the new Knob's second chip", true);
    if (why = second_at(image, baud); why.empty()) return "";
    ESP_LOGW(tag, "The second chip at %lu baud: %s", static_cast<unsigned long>(baud), why.c_str());
    vTaskDelay(pdMS_TO_TICKS(500));
  }
  return why;
}

}  // namespace clone
