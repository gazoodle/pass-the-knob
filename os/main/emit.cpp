// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "emit.h"
#include "board.h"
#include "card_read.h"
#include "screen.h"
#include "../../engine/card.h"
#include "emit_frame.h"
#include <atomic>
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

namespace emit {
namespace {
constexpr int w = engine::screen_size;
constexpr int pivot_frames = 24;
constexpr int64_t period = 1000000/24;

struct Film {
  std::unique_ptr<FILE, decltype(&fclose)> file{nullptr,fclose};
  static constexpr int depth = 24;
  Record ring[depth];
  Disc disc;
  engine::Frame page, board_frame{}, composite;
  unsigned frames = 0, shown = 0;
  int pivot = 0;
  int64_t due = 0, began = 0, reading = 0, expanding = 0, sending = 0, worst = 0;
  unsigned late = 0;
  SemaphoreHandle_t space = nullptr, ready = nullptr, finished = nullptr;
  std::atomic<bool> cancel{false}, failed{false};
  bool running = false;

  // The LCD pivot gives the reader a head start. Only this task uses the
  // descriptor after the header, so the FAT cursor never has to rewind.
  static void produce(void *arg) {
    auto &f = *static_cast<Film *>(arg);
    for (unsigned i=0;i<f.frames;++i) {
      xSemaphoreTake(f.space,portMAX_DELAY);
      if (f.cancel) break;
      auto *to = reinterpret_cast<uint8_t *>(&f.ring[i%depth]);
      const auto start = esp_timer_get_time();
      if (!board::read_next(f.file.get(),to,sizeof(Record))) {
        f.failed = true;
        break;
      }
      const auto elapsed = esp_timer_get_time()-start;
      f.reading += elapsed;
      f.worst = std::max(f.worst,elapsed);
      xSemaphoreGive(f.ready);
    }
    xSemaphoreGive(f.finished);
    vTaskDelete(nullptr);
  }

  ~Film() {
    if (running) {
      cancel = true;
      xSemaphoreGive(space);
      xSemaphoreTake(finished,portMAX_DELAY);
    }
    if (space) vSemaphoreDelete(space);
    if (ready) vSemaphoreDelete(ready);
    if (finished) vSemaphoreDelete(finished);
  }

  // Rotate the captured LCD around the same external hinge as Steam Room.
  void swing(int n) {
    const float t = float(n)/pivot_frames, a = 1.4f*t*t*(3-2*t);
    const int c = std::lround(std::cos(a)*65536), s = std::lround(std::sin(a)*65536);
    auto &out = composite;
    for (int y=0;y<w;++y) {
      int u = (400<<16)-400*c+(y+40)*s+32768;
      int v = -(40<<16)+400*s+(y+40)*c+32768;
      for (int x=0;x<w;++x,u+=c,v-=s) {
        const int i=u>>16, j=v>>16, dx=i-180, dy=j-180, d=dx*dx+dy*dy;
        out[y*w+x] = d<180*180 ? page[j*w+i] : d<183*183 ? 0xad55 :
                     d<186*186 ? 0x4208 : board_frame[y*w+x];
      }
    }
    screen::show(out.data());
  }
};
std::unique_ptr<Film> film;
}

bool active() { return bool(film); }
void stop() { film.reset(); }

bool start(const engine::Frame &page) {
  if (film) return false;
  // Why the film didn't play is said in the log: it used to fail with no word (2026-12-20).
  const auto failed = [](const char *why) {
    ESP_LOGW("emit", "The film wasn't played: %s", why);
    return false;
  };
  auto f = std::unique_ptr<Film>(new(std::nothrow) Film);
  if (!f) return failed("no memory for it");
  const auto path = std::string(board::card_root)+"/"+engine::Card::film;
  f->file.reset(fopen(path.c_str(),"rb"));
  engine::Pack pack;
  if (!f->file || !pack.open([&](uint64_t pos,size_t n,uint8_t *to) {
        return board::read_at(f->file.get(),pos,to,n);
      })) return failed("assets/emit.pack is not on the card, or is not a pack");
  const auto *item = pack.find("emit.bin");
  Header header;
  if (!item || item->size<sizeof header ||
      !board::read_at(f->file.get(),item->offset,reinterpret_cast<uint8_t *>(&header),sizeof header) ||
      !header.valid(item->size)) return failed("the pack has no film in it that can be played");
  f->frames = header.frames;
  f->page = page;
  f->space = xSemaphoreCreateCounting(Film::depth,Film::depth);
  f->ready = xSemaphoreCreateCounting(Film::depth,0);
  f->finished = xSemaphoreCreateBinary();
  if (!f->space || !f->ready || !f->finished ||
      xTaskCreatePinnedToCore(Film::produce,"emit",4608,f.get(),4,
                              nullptr,1-xPortGetCoreID())!=pdPASS) return failed("no memory to run it");
  f->running = true;
  film = std::move(f);
  ESP_LOGI("emit","Opening %u indexed frames, %u bytes free in PSRAM",film->frames,
           unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
  return true;
}

int animate() {
  auto &f = *film;
  const int64_t now = esp_timer_get_time();
  if (now<f.due) return (f.due-now+999)/1000;
  if (f.failed) {
    ESP_LOGW("emit","SD read failed after %u frames",f.shown);
    return -1;
  }
  if (!f.shown && !f.pivot) {
    if (!xSemaphoreTake(f.ready,pdMS_TO_TICKS(10))) return 1;
    f.disc.unpack(f.ring[0],f.board_frame.data());
    f.due = esp_timer_get_time();
  }
  if (!f.shown && f.pivot<pivot_frames) {
    f.swing(f.pivot++);
  } else if (f.shown<f.frames) {
    if (!f.shown) {
      f.due = f.began = esp_timer_get_time();
    } else {
      if (!xSemaphoreTake(f.ready,pdMS_TO_TICKS(10))) return 1;
      const auto start = esp_timer_get_time();
      f.disc.unpack(f.ring[f.shown%Film::depth],f.board_frame.data());
      f.expanding += esp_timer_get_time()-start;
    }
    xSemaphoreGive(f.space);
    const auto send = esp_timer_get_time();
    screen::show(f.board_frame.data());
    const auto end = esp_timer_get_time();
    f.sending += end-send;
    f.late += end>f.due+period;
    if (++f.shown==f.frames) {
      ESP_LOGI("emit","%u frames in %lld ms, mean us: read %lld (worst %lld), unpack %lld, send %lld, %u late",
               f.shown,(end-f.began)/1000,f.reading/f.frames,f.worst,
               f.expanding/(f.frames-1),f.sending/f.frames,f.late);
    }
  } else if (f.pivot) {
    f.swing(--f.pivot);
  } else return -1;
  f.due += period;
  return std::max<int64_t>(0,(f.due-esp_timer_get_time()+999)/1000);
}
}
