// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "diag.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string_view>
#include "battery.h"
#include "board.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "sdkconfig.h"

namespace diag {
namespace {

const char *const tag = "diag";
constexpr char saved_path[] = "/sd/last-run.log";
static_assert(std::string_view(saved_path).substr(0, 3) == board::card_root);

// ponytail: the log is kept in memory and saved to the card only when the knob restarts itself
// (save()). A crash's last lines are still lost, though the reason for the restart is said at
// start-up. Write the log to the card as it goes if that isn't enough.
constexpr size_t kept_bytes = 32 * 1024;
char *kept = nullptr;
size_t next = 0;       // Where the next byte goes.
bool wrapped = false;  // The oldest bytes have been written over.
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
vprintf_like_t usb = nullptr;

// Every log line comes through here, from any task: it is kept, then sent on to USB as before.
int keep(const char *format, va_list args) {
  char line[256];
  va_list copy;
  va_copy(copy, args);
  const int length = vsnprintf(line, sizeof line, format, copy);
  va_end(copy);

  if (length > 0) {
    const size_t size = std::min<size_t>(length, sizeof line - 1);  // A longer line is cut short.
    taskENTER_CRITICAL(&lock);
    for (size_t i = 0; i < size; ++i) {
      kept[next] = line[i];
      if (++next == kept_bytes) next = 0, wrapped = true;
    }
    taskEXIT_CRITICAL(&lock);
  }
  return usb(format, args);
}

const char *reason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "it was switched on";
    case ESP_RST_SW: return "the firmware restarted it";
    case ESP_RST_PANIC: return "the firmware crashed";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: return "a watchdog restarted it: something hung";
    case ESP_RST_BROWNOUT: return "the supply voltage dropped too low";
    case ESP_RST_USB: return "a computer reset it over USB";
    default: return "an unlisted reason";
  }
}

}  // namespace

void start() {
  kept = static_cast<char *>(heap_caps_malloc(kept_bytes, MALLOC_CAP_SPIRAM));
  if (kept != nullptr) usb = esp_log_set_vprintf(keep);

  if (kept == nullptr) ESP_LOGE(tag, "No memory to keep the log in: /log will show the state only");
  const bool fault = esp_reset_reason() != ESP_RST_POWERON && esp_reset_reason() != ESP_RST_USB &&
                     esp_reset_reason() != ESP_RST_SW;
  ESP_LOG_LEVEL(fault ? ESP_LOG_ERROR : ESP_LOG_INFO, tag, "Started because %s (reason %d)", reason(),
                static_cast<int>(esp_reset_reason()));
}

namespace {

// This run's state and log.
std::string this_run() {
  char state[384];
  const int64_t up = esp_timer_get_time() / 1000000;
  snprintf(state, sizeof state,
           "Knob OS %s\nUp for %lld min %lld s, started because %s\n"
           "Internal memory free: %u bytes now, %u at its lowest\nOther memory free: %u bytes\n%s\n\n",
           esp_app_get_description()->version, up / 60, up % 60, reason(),
           static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
           static_cast<unsigned>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL)),
           static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)), battery::report().c_str());
  std::string text(state);
#ifdef CONFIG_KNOB_DEV
  text.insert(text.find('\n') + 1, "A development build: its settings can be changed without the key\n");
#endif
  if (kept == nullptr) return text;

  // Room first, then a quick copy with the log held still.
  const size_t start = text.size();
  text.resize(start + kept_bytes);
  taskENTER_CRITICAL(&lock);
  const size_t old = wrapped ? kept_bytes - next : 0;
  std::memcpy(&text[start], kept + next, old);
  std::memcpy(&text[start + old], kept, next);
  taskEXIT_CRITICAL(&lock);
  text.resize(start + old + next);
  return text;
}

}  // namespace

std::string report() {
  std::string text = this_run();

  const std::unique_ptr<FILE, int (*)(FILE *)> file(fopen(saved_path, "rb"), fclose);
  if (!file) return text;
  text += "\n\n======== Saved before the last restart the knob made itself ========\n\n";
  char chunk[1024];
  for (size_t got; (got = fread(chunk, 1, sizeof chunk, file.get())) > 0;) text.append(chunk, got);
  return text;
}

void save() {
  const std::string text = this_run();
  const std::unique_ptr<FILE, int (*)(FILE *)> file(fopen(saved_path, "wb"), fclose);
  if (!file || fwrite(text.data(), 1, text.size(), file.get()) != text.size())
    ESP_LOGE(tag, "Couldn't save the log to %s: the next start won't have it", saved_path);
}

}  // namespace diag
