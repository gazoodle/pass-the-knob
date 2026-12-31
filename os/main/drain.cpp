// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

#include "drain.h"

#include <cstdio>
#include <memory>
#include "../../engine/drain.h"
#include "battery.h"
#include "board.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "update.h"

namespace drain {
namespace {

const char *const tag = "drain";

// Beside the saved log, and kept through a factory reset as that is.
constexpr char path[] = "/sd/battery.log";
static_assert(std::string_view(path).substr(0, 3) == board::card_root);

constexpr int64_t minute_us = 60 * 1000000ll;

using File = std::unique_ptr<FILE, int (*)(FILE *)>;

// Touched by the board's task alone.
int64_t kept_at = -minute_us;  // When the last line was written, so the first is owed at once.
bool begun = false;            // The file has been read, and number is the next record's.
uint32_t number = 0;

// The whole file, or nothing if it is not there or not the size it is made.
std::string whole() {
  std::string file;
  if (const File from(fopen(path, "rb"), fclose); from) {
    file.resize(engine::drain::records * engine::drain::width + 1);
    file.resize(fread(file.data(), 1, file.size(), from.get()));
  }
  if (file.size() != engine::drain::records * engine::drain::width) file.clear();
  return file;
}

// Finds where the last run left off. A file that is missing, or not the size it should be,
// is made again with nothing in it: the one time the card's tables are changed for it.
bool begin() {
  std::string file = whole();
  if (file.empty()) {
    file = engine::drain::blank();
    const File into(fopen(path, "wb"), fclose);
    if (!into || fwrite(file.data(), 1, file.size(), into.get()) != file.size()) {
      ESP_LOGE(tag, "Couldn't make %s: the battery's minutes are not kept", path);
      return false;
    }
    ESP_LOGI(tag, "Made %s, for a line a minute on the battery", path);
  }
  number = engine::drain::next(file);
  return true;
}

}  // namespace

bool due(const engine::Power &now) {
  // Not while a firmware is written: the card is left alone then (update.h).
  return now.source == engine::Power::Source::battery && esp_timer_get_time() - kept_at >= minute_us && !update::writing();
}

void keep(const engine::Power &now, std::string_view doing) {
  const int64_t at = esp_timer_get_time();
  kept_at = at;  // Whether or not it is written: a card that can't be is not tried every five seconds.

  const bool first = !begun;
  if (!begun && !(begun = begin())) return;
  const std::string record = engine::drain::record({number, first, static_cast<int>(at / minute_us), battery::millivolts(), now, doing});

  // One write, in place, of a part of the file that is there already. Closing it is what
  // puts it on the card, so nothing of a minute waits in memory for the next.
  const File file(fopen(path, "r+b"), fclose);
  if (!file || fseek(file.get(), static_cast<long>(engine::drain::place(number)), SEEK_SET) != 0 ||
      fwrite(record.data(), 1, record.size(), file.get()) != record.size()) {
    ESP_LOGE(tag, "Couldn't write this minute's line to %s", path);
    return;
  }
  number = (number + 1) % engine::drain::numbers;
}

std::string report() { return engine::drain::told(whole()); }

}  // namespace drain
