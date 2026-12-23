// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "diag.h"

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string_view>
#include "battery.h"
#include "board.h"
#include "esp_app_desc.h"
#include "esp_attr.h"
#include "esp_cache.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

namespace diag {
namespace {

const char *const tag = "diag";
constexpr char saved_path[] = "/sd/last-run.log";
static_assert(std::string_view(saved_path).substr(0, 3) == board::card_root);

// The log is kept in memory that a restart leaves as it was, and so is what the engine's task
// was at and what the watchdog said as it gave up. A crash or a hang saves nothing, so the
// next start finds them there and saves them (start(), recover()). Why: on 2026-12-21 the
// owner's knob was restarted by its watchdog three times in an evening and nothing said
// what had hung. Switching the knob off loses it, as that memory loses its power.
//
// The memory is the other memory, not the internal, which is short: sdkconfig.defaults
// allows that, and without it this would be 32 KB of internal memory.
#ifndef CONFIG_SPIRAM_ALLOW_NOINIT_SEG_EXTERNAL_MEMORY
#error "The kept log needs CONFIG_SPIRAM_ALLOW_NOINIT_SEG_EXTERNAL_MEMORY (os/sdkconfig.defaults)"
#endif
//
// The other memory is reached through a cache, and a restart throws away what the cache has
// not yet written to it: the first build of this kept nothing (seen on the knob, 2026-12-21).
// So each line is written through as it is kept (keep()), and what changes all the time, such
// as where the next byte goes and what the engine's task is at, is in the clock's memory,
// which has no cache and is as small as it sounds.
constexpr size_t kept_bytes = 32 * 1024;
constexpr uint32_t whole = 0x4b6e6f62;  // The memory holds a run's log, and not what a power-up left in it.
struct Kept {
  uint32_t mark;
  size_t next;         // Where the next byte goes.
  bool wrapped;        // The oldest bytes have been written over.
  const char *doing;   // What the engine's task is at (doing()), and since when.
  int64_t since;
  int64_t barked;      // When the watchdog gave up, and what it said of whom.
  char starved[200];
  char *text;          // The log itself, kept_bytes of it.
};
RTC_NOINIT_ATTR Kept kept;
EXT_RAM_NOINIT_ATTR char kept_text[kept_bytes];
std::unique_ptr<std::string> before;  // What the last run left, if it ended badly, until recover() saves it.
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
vprintf_like_t usb = nullptr;

// The log that is kept, oldest first. A quick copy with the log held still, into room made first.
void append_log(std::string &text) {
  const size_t start = text.size();
  text.resize(start + kept_bytes);
  taskENTER_CRITICAL(&lock);
  const size_t next = kept.next, old = kept.wrapped ? kept_bytes - next : 0;
  std::memcpy(&text[start], kept.text + next, old);
  std::memcpy(&text[start + old], kept.text, next);
  taskEXIT_CRITICAL(&lock);
  text.resize(start + old + next);
}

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
    const size_t from = kept.next;
    for (size_t i = 0; i < size; ++i) {
      kept.text[kept.next] = line[i];
      if (++kept.next == kept_bytes) kept.next = 0, kept.wrapped = true;
    }
    const bool round = kept.next < from;
    taskEXIT_CRITICAL(&lock);
    // Through the cache, so that a restart finds it (above). All of it where the line went round the end.
    esp_cache_msync(round ? kept_text : kept_text + from, round ? kept_bytes : size,
                    ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_TYPE_DATA | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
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

#ifdef CONFIG_KNOB_DEV
// Every allocation that fails is said, with who asked and what was left. A development build
// only. Not from an interrupt or a task with little stack left, where saying it would be a
// second fault: those are counted, and /log says how many.
std::atomic<unsigned> unsaid{0};
std::atomic<bool> saying{false};

void failed(size_t size, uint32_t caps, const char *function) {
  if (xPortInIsrContext() || uxTaskGetStackHighWaterMark(nullptr) < 2048 || saying.exchange(true)) {
    ++unsaid;
    return;
  }
  ESP_LOGE(tag, "No memory for %u bytes of %s memory (caps 0x%x), asked for by %s in the task %s%s. Other memory free: %u",
           static_cast<unsigned>(size),
           caps & MALLOC_CAP_SPIRAM ? "other" : caps & MALLOC_CAP_DMA ? "DMA" : caps & MALLOC_CAP_INTERNAL ? "internal" : "any",
           static_cast<unsigned>(caps), function, pcTaskGetName(nullptr), Heap().words,
           static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
  saying = false;
}
#endif

}  // namespace

Heap::Heap() {
#ifdef CONFIG_KNOB_DEV
  snprintf(words, sizeof words, " [internal %u free, %u in one piece, %u at its lowest]",
           static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
           static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL)),
           static_cast<unsigned>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL)));
#else
  words[0] = '\0';
#endif
}

void start() {
  const bool fault = esp_reset_reason() != ESP_RST_POWERON && esp_reset_reason() != ESP_RST_USB &&
                     esp_reset_reason() != ESP_RST_SW;

  // What a run that crashed or hung left in memory, taken before this run writes over it.
  if (fault && kept.mark == whole && kept.next < kept_bytes && kept.text == kept_text) {
    kept.starved[sizeof kept.starved - 1] = '\0';
    char said[480];
    const char *const doing = kept.doing != nullptr ? kept.doing : "not yet running";
    if (kept.barked != 0)
      snprintf(said, sizeof said,
               "Kept in memory from a run that ended because %s.\nThe engine's task was %s, and had been for %lld ms "
               "when the watchdog gave up on:\n%s\n",
               reason(), doing, (kept.barked - kept.since) / 1000, kept.starved);
    else
      snprintf(said, sizeof said, "Kept in memory from a run that ended because %s.\nThe engine's task was %s.\n\n", reason(), doing);
    before = std::make_unique<std::string>(said);
    append_log(*before);
  }
  kept.mark = whole;
  kept.text = kept_text;
  kept.next = 0;
  kept.wrapped = false;
  kept.doing = nullptr;
  kept.since = kept.barked = 0;
  kept.starved[0] = '\0';
  usb = esp_log_set_vprintf(keep);
#ifdef CONFIG_KNOB_DEV
  heap_caps_register_failed_alloc_callback(failed);
#endif

  ESP_LOG_LEVEL(fault ? ESP_LOG_ERROR : ESP_LOG_INFO, tag, "Started because %s (reason %d)", reason(),
                static_cast<int>(esp_reset_reason()));
  if (before) ESP_LOGE(tag, "The log of the run that ended so was still in memory, and is saved once the card is up");
  else if (fault) ESP_LOGE(tag, "Nothing of the run that ended so was left in memory");
}

void doing(const char *what) {
  kept.doing = what;
  kept.since = esp_timer_get_time();
}

void recover() {
  if (!before) return;
  const std::unique_ptr<FILE, int (*)(FILE *)> file(fopen(saved_path, "wb"), fclose);
  if (!file || fwrite(before->data(), 1, before->size(), file.get()) != before->size())
    ESP_LOGE(tag, "Couldn't save the last run's log to %s", saved_path);
  else ESP_LOGE(tag, "The last run's log is saved, and /log shows it below this one");
  before.reset();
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
  char dev[240];
  snprintf(dev, sizeof dev,
           "A development build: its settings can be changed without the key\n"
           "Largest piece of internal memory: %u bytes. Allocations that failed and couldn't be logged: %u\n",
           static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL)), unsaid.load());
  text.insert(text.find('\n') + 1, dev);
#endif
  append_log(text);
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

// The task watchdog's own hook, called from its interrupt as it gives up, just before the chip
// restarts: when, and which tasks it had not heard from, are kept for the next start to say
// (start()). Nothing may be logged from here.
extern "C" void esp_task_wdt_isr_user_handler(void) {
  diag::kept.barked = esp_timer_get_time();
  diag::kept.starved[0] = '\0';
  esp_task_wdt_print_triggered_tasks(
      [](void *, const char *words) { strlcat(diag::kept.starved, words, sizeof diag::kept.starved); }, nullptr, nullptr);
}
