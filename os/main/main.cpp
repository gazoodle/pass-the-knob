// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Knob OS: everything that touches the chip. It starts the board and hands it to the engine,
// which runs the navigator: the welcome, and the codes that bring a phone to the knob.
#include "../../engine/engine.h"
#include "../../engine/navigator.h"
#include "battery.h"
#include "board.h"
#include "config.h"
#include "diag.h"
#include "driver/i2c_master.h"
#include "driver/sdmmc_host.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_pthread.h"
#include "esp_task.h"
#include "esp_vfs_fat.h"
#include "nvs_flash.h"
#include "pins.h"
#include "screen.h"
#include "update.h"
#include <thread>

#ifdef CONFIG_KNOB_BATTERY_DIAGNOSTIC
#include "../../engine/canvas.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
#include <memory>
#endif

namespace {

const char *const tag = "os";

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

// Mounts the card. Never formats: the card may hold things worth keeping.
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
  const esp_err_t err = esp_vfs_fat_sdmmc_mount(board::card_root, &host, &slot, &mount, &card);
  if (err != ESP_OK) {
    ESP_LOGE(tag, "The SD card didn't mount: %s", esp_err_to_name(err));
    return;
  }

  ESP_LOGI(tag, "SD card: %s, %llu MB", card->cid.name,
           static_cast<unsigned long long>(card->csd.capacity) * card->csd.sector_size / (1024 * 1024));
}

#ifdef CONFIG_KNOB_BATTERY_DIAGNOSTIC
// The factory dial advances only above each threshold.
constexpr int battery_bars(int mv) {
  return (mv > 3600) + (mv > 3750) + (mv > 3900) + (mv > 4000);
}
static_assert(battery_bars(3600) == 0 && battery_bars(3680) == 1 && battery_bars(3900) == 2 &&
              battery_bars(3902) == 3 && battery_bars(4200) == 4);

void draw_battery(engine::Canvas &dial, int mv) {
  const bool usb = mv > battery::charger_mv;
  const int bars = battery_bars(mv);
  const auto outline = bars == 0 ? engine::rgb(255, 92, 80) : engine::white;
  dial.rect(133, 55, 88, 44, outline);
  dial.rect(221, 68, 6, 18, outline);
  dial.rect(137, 59, 80, 36, engine::black);
  if (usb) {
    // USB masks the cell voltage, so show the bolt alone.
    constexpr auto gold = engine::rgb(255, 204, 52);
    for (int row = 0; row < 16; ++row) {
      dial.rect(179 - row, 62 + row, 3 + row * 3 / 4, 1, gold);
      dial.rect(173 + row / 4, 76 + row, 16 - row, 1, gold);
    }
  } else {
    const auto fill = bars == 1 ? engine::rgb(255, 174, 48) : engine::rgb(78, 222, 148);
    for (int bar = 0; bar < bars; ++bar) dial.rect(141 + bar * 19, 63, 15, 28, fill);
  }
  dial.text(engine::small_font, usb ? "USB power" : "Battery", 180, 128, engine::white);
}

// Compare the rail at the top of the divider with a meter across the cell.
// The two can differ on USB. Keep the card and saved settings untouched.
[[noreturn]] void battery_diagnostic() {
  battery::start();
  screen::start(start_i2c(), [] {});
  auto frame = std::make_unique<engine::Frame>();
  engine::Canvas dial(*frame);
  TickType_t wake = xTaskGetTickCount();
  while (true) {
    const int mv = battery::millivolts();
    dial.fill(engine::black);
    char text[32];
    if (mv > 0) {
      draw_battery(dial, mv);
      std::snprintf(text, sizeof text, "%d.%03d V", mv / 1000, mv % 1000);
      dial.text(engine::giant_font, text, 180, 201, engine::white);
    } else {
      dial.text(engine::large_font, "ADC unavailable", 180, 191, engine::white);
    }
    dial.text(engine::small_font, "GPIO 1 x 2", 180, 238, engine::rgb(114, 216, 255));
    std::snprintf(text, sizeof text, "%lld s", esp_timer_get_time() / 1000000);
    dial.text(engine::small_font, text, 180, 266, engine::white);
    screen::show(frame->data());
    xTaskDelayUntil(&wake, pdMS_TO_TICKS(1000));
  }
}
#endif

}  // namespace

extern "C" void app_main() {
#ifdef CONFIG_KNOB_BATTERY_DIAGNOSTIC
  battery_diagnostic();
#endif
  diag::start();
  ESP_LOGI(tag, "Knob OS %s", esp_app_get_description()->version);
  start_settings();
  start_sd();
  battery::start();
  engine::Board &knob = board::start(start_i2c());

  // The engine runs on a thread made by pthread, not on this task. WAMR, which runs the games,
  // asks pthread which thread it is on, and on any other kind of task that question stops the
  // firmware. The stack is for the interpreter, which WAMR can't check for overflow on this chip.
  esp_pthread_cfg_t thread = esp_pthread_get_default_config();
  thread.thread_name = "engine";
  thread.stack_size = 32 * 1024;
  thread.prio = ESP_TASK_MAIN_PRIO;  // As it was on the main task.
  ESP_ERROR_CHECK(esp_pthread_set_cfg(&thread));
  std::thread([&knob] {
    // These last as long as the firmware.
    static engine::Navigator navigator;
    if (screen::introducing()) navigator.hold_welcome();
    static engine::Engine console(knob, navigator);

    // The first screen is drawn and everything an update needs is up, so this firmware is kept.
    // One that fails before here is rolled back at the next start.
    config::start();
    update::start();
    board::run();
  }).detach();
}
