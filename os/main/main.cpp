// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Knob OS, first part: bringing up the board on plain ESP-IDF. A test screen shows that each
// part works. Turning the knob changes the colour, with a tick per detent. A tap in the middle
// turns the screen a quarter, and a tap anywhere else leaves a dot under the finger, which
// shows that touch follows the picture at every angle. The arrow points to the top.
#include <dirent.h>
#include <algorithm>
#include <cstdlib>
#include "driver/i2c_master.h"
#include "driver/sdmmc_host.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "haptic.h"
#include "knob.h"
#include "nvs_flash.h"
#include "pins.h"
#include "screen.h"

namespace {

const char *const tag = "os";
constexpr char sd_root[] = "/sd";

void start_settings() {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_LOGW(tag, "Settings were unreadable (%s) and are erased", esp_err_to_name(err));
    ESP_ERROR_CHECK(nvs_flash_erase());
    err = nvs_flash_init();
  }
  ESP_ERROR_CHECK(err);
}

i2c_master_bus_handle_t start_i2c() {
  i2c_master_bus_config_t config{};
  config.i2c_port = I2C_NUM_0;
  config.sda_io_num = pins::i2c_sda;
  config.scl_io_num = pins::i2c_scl;
  config.clk_source = I2C_CLK_SRC_DEFAULT;
  config.glitch_ignore_cnt = 7;
  config.flags.enable_internal_pullup = true;
  i2c_master_bus_handle_t bus = nullptr;
  ESP_ERROR_CHECK(i2c_new_master_bus(&config, &bus));
  return bus;
}

// Mounts the card and lists what is on it. Never formats: the card may hold things worth keeping.
void start_sd() {
  sdmmc_host_t host = SDMMC_HOST_DEFAULT();
  sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
  slot.width = 4;
  slot.clk = pins::sd_clock;
  slot.cmd = pins::sd_command;
  slot.d0 = pins::sd_data[0];
  slot.d1 = pins::sd_data[1];
  slot.d2 = pins::sd_data[2];
  slot.d3 = pins::sd_data[3];
  slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;

  esp_vfs_fat_sdmmc_mount_config_t mount{};
  mount.format_if_mount_failed = false;
  mount.max_files = 4;
  sdmmc_card_t *card = nullptr;
  const esp_err_t err = esp_vfs_fat_sdmmc_mount(sd_root, &host, &slot, &mount, &card);
  if (err != ESP_OK) {
    ESP_LOGE(tag, "The SD card didn't mount: %s", esp_err_to_name(err));
    return;
  }

  ESP_LOGI(tag, "SD card: %s, %llu MB", card->cid.name,
           static_cast<unsigned long long>(card->csd.capacity) * card->csd.sector_size / (1024 * 1024));
  DIR *dir = opendir(sd_root);
  if (dir == nullptr) return;
  for (dirent *entry; (entry = readdir(dir)) != nullptr;) ESP_LOGI(tag, "  %s", entry->d_name);
  closedir(dir);
}

// The test screen's drawing.

void fill_circle(int cx, int cy, int r, uint16_t colour) {
  for (int y = std::max(0, cy - r); y <= std::min(screen::size - 1, cy + r); ++y)
    for (int x = std::max(0, cx - r); x <= std::min(screen::size - 1, cx + r); ++x)
      if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r) screen::frame[y * screen::size + x] = colour;
}

void draw(int hue, int dot_x, int dot_y) {
  // Twelve colours round the wheel, one per detent.
  static constexpr uint16_t wheel[12] = {
      screen::colour(200, 30, 30),  screen::colour(200, 110, 0),  screen::colour(190, 180, 0),
      screen::colour(90, 180, 0),   screen::colour(0, 160, 40),   screen::colour(0, 160, 130),
      screen::colour(0, 140, 190),  screen::colour(0, 70, 200),   screen::colour(70, 30, 200),
      screen::colour(140, 20, 190), screen::colour(190, 20, 150), screen::colour(200, 20, 80)};
  const uint16_t background = wheel[((hue % 12) + 12) % 12], white = screen::colour(255, 255, 255);

  for (int i = 0; i < screen::size * screen::size; ++i) screen::frame[i] = background;
  // An arrow at the top, so the way up shows.
  for (int y = 24; y < 84; ++y)
    for (int x = 180 - (y - 24) / 2; x <= 180 + (y - 24) / 2; ++x) screen::frame[y * screen::size + x] = white;
  // The middle, which turns the screen.
  fill_circle(180, 180, 50, white);
  fill_circle(180, 180, 44, background);
  if (dot_x >= 0) fill_circle(dot_x, dot_y, 14, white);

  const int64_t began = esp_timer_get_time();
  screen::show();
  ESP_LOGD(tag, "Frame sent in %lld ms", (esp_timer_get_time() - began) / 1000);
}

}  // namespace

extern "C" void app_main() {
  ESP_LOGI(tag, "Knob OS %s", esp_app_get_description()->version);
  start_settings();
  i2c_master_bus_handle_t bus = start_i2c();
  screen::start(bus);
  haptic::start(bus);
  knob::start(xTaskGetCurrentTaskHandle());
  start_sd();

  int hue = 0, dot_x = -1, dot_y = -1;
  int64_t last_touch = 0;
  draw(hue, dot_x, dot_y);
  const int64_t began = esp_timer_get_time();
  draw(hue, dot_x, dot_y);
  ESP_LOGI(tag, "A whole frame takes %lld ms to send", (esp_timer_get_time() - began) / 1000);

  // Woken by a detent or a touch; nothing here polls.
  while (true) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    if (const int turned = knob::take()) {
      hue += turned;
      haptic::play(haptic::tick);
      ESP_LOGI(tag, "Knob: %+d", turned);
    }

    // The touch controller pulses its interrupt for as long as a finger is down. A touch more
    // than this long after the last one is a new tap.
    constexpr int64_t new_tap_us = 300 * 1000;
    int x, y;
    if (screen::touched(x, y)) {
      const int64_t now = esp_timer_get_time();
      const bool tap = now - last_touch > new_tap_us;
      last_touch = now;
      if (tap) {
        haptic::play(haptic::tap);
        ESP_LOGI(tag, "Tap at %d, %d", x, y);
        if ((x - 180) * (x - 180) + (y - 180) * (y - 180) <= 50 * 50) {
          screen::rotate(screen::rotation() + 1);
          dot_x = dot_y = -1;
        } else {
          dot_x = x, dot_y = y;
        }
      }
    }

    draw(hue, dot_x, dot_y);
  }
}
