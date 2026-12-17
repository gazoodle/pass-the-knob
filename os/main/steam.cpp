// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "steam.h"
#include "../../engine/canvas.h"
#include "../../engine/card.h"
#include "board.h"
#include "card_read.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "runoff.h"
#include "haptic.h"
#include "screen.h"
#include <memory>

namespace steam {
namespace {
constexpr int parked = glass::Runoff::parked, swept = glass::Runoff::swept, last = 360;
constexpr int64_t period = 1000000 / 24;
constexpr int64_t blink = 400000, hint = 5000000, automatic = 12000000;

struct Room {
  glass::Pane pane;
  glass::Runoff water;
  int64_t wet_at = 0, maximum = 0, total = 0;
  int frames = 0, paused = 0, late = 0;
  engine::Frame capture;
  uint32_t *data = nullptr;
  size_t words = 0, offset = 0;
  int frame = -1, target = parked;
  int64_t due = 0, idle = 0;
  bool automatic_wipe = false, prompting = false;
  static constexpr int banner = 237*glass::width;
  glass::Pixel behind[34*glass::width];
  TaskHandle_t worker = nullptr;
  SemaphoreHandle_t done = nullptr;
  int x, y;

  ~Room() {
    if (worker) xTaskNotify(worker, 2, eSetValueWithOverwrite);
    if (done) vSemaphoreDelete(done);
    heap_caps_free(data);
  }
};

std::unique_ptr<Room> room;

// The two cores write disjoint rows. The panel only sees a completed frame.
void odd_rows(void *arg) {
  auto &r = *static_cast<Room *>(arg);
  uint32_t command;
  while (xTaskNotifyWait(0, UINT32_MAX, &command, portMAX_DELAY) && command == 1) {
    r.pane.rotate(r.x, r.y, 1, 2);
    xSemaphoreGive(r.done);
  }
  vTaskDelete(nullptr);
}

void split(glass::Pane &pane, int x, int y) {
  room->x = x;
  room->y = y;
  xTaskNotify(room->worker, 1, eSetValueWithOverwrite);
  pane.rotate(x, y, 0, 2);
  xSemaphoreTake(room->done, portMAX_DELAY);
}

bool load(const engine::Frame &page) {
  const auto path = std::string(board::card_root) + "/" + engine::Card::own_pages;
  std::unique_ptr<FILE, decltype(&fclose)> file(fopen(path.c_str(), "rb"), fclose);
  engine::Pack pack;
  if (!file || !pack.open([&](uint64_t at, size_t n, uint8_t *to) {
        return board::read_at(file.get(), at, to, n);
      })) return false;
  const auto *item = pack.find("steam.bin");
  if (!item || !item->size || item->size % 4 || item->size > 4*1024*1024) return false;
  auto data = static_cast<uint32_t *>(heap_caps_malloc(item->size, MALLOC_CAP_SPIRAM));
  if (!data) return false;
  room.reset(new (std::nothrow) Room);
  if (!room) {
    heap_caps_free(data);
    return false;
  }
  room->data = data;
  room->words = item->size / 4;
  if (!board::read_at(file.get(), item->offset, reinterpret_cast<uint8_t *>(data), item->size)) return false;
  if (!room->water.load(data,room->words)) return false;
  room->words -= glass::Runoff::words;
  room->capture = page;
  if (!room->pane.begin(room->capture.data(), data, room->words)) return false;
  room->done = xSemaphoreCreateBinary();
  if (room->done && xTaskCreatePinnedToCore(odd_rows, "pivot", 4096, room.get(), 4,
                                           &room->worker, 1-xPortGetCoreID()) == pdPASS)
    room->pane.parallel = split;
  return true;
}

int wait_ms(int64_t due) {
  return std::max<int64_t>(0, (due-esp_timer_get_time()+999)/1000);
}
}  // namespace

void start(const engine::Frame &page) {
  if (room) return;
  const auto start = esp_timer_get_time();
  if (!load(page)) {
    room.reset();
    ESP_LOGW("steam", "No room or missing optics, keeping the page");
    return;
  }
  room->due = esp_timer_get_time();
  ESP_LOGI("steam", "Loaded in %lld ms, %u PSRAM bytes left", (room->due-start)/1000,
           static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
}

bool active() { return room != nullptr; }
void stop() {
  if (room && room->frames)
    ESP_LOGI("steam", "Water: %d frames (%d paused), mean %lld us, max %lld us, %d over budget",
             room->frames,room->paused,room->total/room->frames,room->maximum,room->late);
  room.reset();
}

void turn(int detents) {
  if (!room || room->frame < parked || room->frame >= swept || room->automatic_wipe || !detents) return;
  if (room->frame == room->target && !room->water.draining()) room->due = esp_timer_get_time();
  room->target = std::min(swept, room->target + 3*std::abs(std::clamp(detents,-15,15)));
  room->idle = esp_timer_get_time();
}

int animate() {
  auto &r = *room;
  const int64_t now = esp_timer_get_time();
  if (now < r.due) return wait_ms(r.due);
  const bool waiting = r.frame == r.target && r.frame < swept;
  const auto elapsed = now-r.idle;
  const bool paused = waiting && elapsed < automatic;
  const int light = r.pane.light;
  const int blink_state = ((now-r.wet_at)/blink)%2 == 0;
  bool changed = false;
  if (paused) {
    r.pane.indicator(blink_state);
    if (elapsed >= hint && !r.prompting) {
      r.prompting = changed = true;
      std::memcpy(r.behind,r.pane.image.data()+Room::banner,sizeof r.behind);
      engine::Canvas dial(r.pane.image);
      dial.rect(96,237,168,34,engine::black);
      dial.text(engine::small_font,"Twist to wipe",180,261,engine::white);
    }
  } else {
    if (waiting) {
      r.target = swept;
      r.automatic_wipe = true;
    }
    if (r.frame >= last || r.offset >= r.words) return -1;
    if (r.prompting) {
      std::memcpy(r.pane.image.data()+Room::banner,r.behind,sizeof r.behind);
      r.prompting = false;
      changed = true;
    }
    const auto *p = r.data+r.offset;
    const int angle = r.pane.sine;
    ++r.frame;
    if (r.frame == glass::Runoff::first) r.wet_at = now;
    const int lamp = r.frame > glass::Runoff::first && r.frame < glass::Runoff::clear ? blink_state : -1;
    if (!r.pane.step(p,r.words-r.offset,r.frame==0,lamp)) return -1;
    r.offset += *p;
    if (r.frame == parked) r.idle = now;
    if (r.frame == parked || r.frame == 142) haptic::play(haptic::tick);
    if (r.frame == 284 || r.frame == 333) haptic::play(haptic::tap);
    if (r.frame == last) return -1;
    changed = changed || (r.frame && (*p > 4 || r.pane.sine != angle));
  }

  const bool wet = r.frame >= glass::Runoff::first && r.frame < glass::Runoff::clear;
  if (wet) {
    changed = changed || r.water.draining() || r.water.creeping();
    r.water.tick(r.pane,r.frame,!paused,(now-r.wet_at)/period,r.prompting);
  }
  if (changed || light != r.pane.light) screen::show(r.pane.image.data());
  if (wet) {
    r.water.erase(r.pane);
    const int64_t cost = esp_timer_get_time()-now;
    r.total += cost;
    r.maximum = std::max(r.maximum,cost);
    ++r.frames;
    r.paused += paused;
    r.late += cost>period;
  }
  r.due = now+period;
  if (paused && !r.water.draining()) {
    r.due = r.wet_at+((now-r.wet_at)/blink+1)*blink;
    r.due = std::min(r.due,r.idle+(elapsed<hint ? hint : automatic));
    if (r.water.creeping()) r.due = std::min(r.due,now+3*period);
  }
  return wait_ms(r.due);
}
}  // namespace steam
