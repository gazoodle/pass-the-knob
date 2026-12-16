// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "screen.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

#include "../../engine/card.h"
#include "board.h"

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "haptic.h"
#include "knob.h"

namespace screen {

namespace {
constexpr int pixels = size * size;
constexpr int fps = 24;
constexpr int frames = 84;
constexpr int texture = size * 2;
constexpr int64_t period = 1000000 / fps;
uint16_t *frame = nullptr, *hero = nullptr;
int64_t began = 0, next = 0, twist = 0;
int direction = 0, rendered = 0;
bool dirty = true;

// tools/ignition packs a palette and a stream of indices per frame. The last
// record is the large still used for the approach to the O.
bool unpack(const uint8_t *&p, const uint8_t *finish, uint16_t *out, int count) {
  uint32_t bytes;
  uint16_t palette[256];
  if (finish - p < 4) return false;
  std::memcpy(&bytes, p, sizeof bytes);
  p += sizeof bytes;
  if (bytes < sizeof palette || bytes > finish - p) return false;
  const auto *end = p + bytes;
  std::memcpy(palette, p, sizeof palette);
  p += sizeof palette;
  auto *limit = out + count;
  while (p < end && out < limit) {
    const int index = *p++;
    if (index < 160) {
      *out++ = palette[index];
    } else {
      const int run = index - 157;
      if (p == end || run > limit - out) return false;
      out = std::fill_n(out, run, palette[*p++]);
    }
  }
  return p == end && out == limit;
}

void release() {
  heap_caps_free(frame);
  heap_caps_free(hero);
  frame = hero = nullptr;
}

float ease(float progress) {
  const float t = std::clamp(progress, 0.f, 1.f);
  return t * t * (3 - 2 * t);
}

// Packed RGB565 channels with room for five bits of interpolation.
uint16_t mix(uint32_t a, uint32_t b, int weight) {
  constexpr uint32_t mask = 0x07e0f81f;
  a = (a | (a << 16)) & mask;
  b = (b | (b << 16)) & mask;
  const uint32_t c = (a + ((b - a) * weight >> 5)) & mask;
  return c | (c >> 16);
}

// Solve the projection once per column and row. The two surfaces share the
// same centre, but the screen is always sampled from the full engine frame.
struct Axis {
  int metal, glass, squared;
};

void project(Axis *axis, float centre, float progress, float radius) {
  const float origin = centre + (size/2 - centre) * progress;
  for (int i = 0; i < size; ++i) {
    const float d = (i + .5f - origin) / radius;
    axis[i] = {std::clamp(int(2 * centre + d * 74), 0, texture - 1),
               std::clamp(int((1 + d) * (size/2)), 0, size - 1), int(d * d * 10000)};
  }
}

void draw(const uint16_t *welcome, float progress, float turn, int fade, int shine) {
  const float radius = 37.f * std::pow(180.f / 37.f, progress);
  Axis xs[size], ys[size];
  project(xs, 220, progress, radius);
  project(ys, 213, progress, radius);
  const int c = std::lround(std::cos(turn) * 1024), s = std::lround(std::sin(turn) * 1024);
  const int sample = radius < 70 ? 1 : 0;
  uint16_t *out = frame;
  for (int y = 0; y < size; ++y) {
    const auto row = ys[y];
    const int bar = shine - y/3;
    for (int x = 0; x < size; ++x) {
      const auto col = xs[x];
      const int rr = row.squared + col.squared;
      if (rr < 10000) {
        const int u = std::clamp(col.glass, sample, size - 1 - sample);
        const int v = std::clamp(row.glass, sample, size - 1 - sample);
        const auto *p = welcome + v * size + u;
        // Four taps keep small lettering legible before the dive.
        const auto pixel = sample ? mix(mix(p[-size-1], p[-size+1], 16), mix(p[size-1], p[size+1], 16), 16) : *p;
        *out++ = fade == 32 ? pixel : mix(0, pixel, fade);
      } else if (s && rr > 12400 && rr < 15400) {
        // Only the knurled grip follows the hand. The LCD stays upright.
        const int u = col.metal - 440, v = row.metal - 426;
        *out++ = hero[(426 + ((c*v - s*u + 512) >> 10)) * texture + 440 + ((c*u + s*v + 512) >> 10)];
      } else {
        auto pixel = hero[row.metal * texture + col.metal];
        const int distance = std::abs(x - bar);
        if (distance < 45 && (pixel & 0x7e0) > 256)
          pixel = mix(pixel, 0xe7ff, (45 - distance) / 4);
        *out++ = pixel;
      }
    }
  }
  show(frame);
}

}  // namespace

void ignition() {
  // Read ahead before starting the clock so SD latency can't stall a frame.
  const auto path = std::string(board::card_root) + "/" + engine::Card::own_pages;
  const std::unique_ptr<FILE, decltype(&fclose)> file(fopen(path.c_str(), "rb"), fclose);
  const auto read = [&](uint64_t offset, size_t bytes, uint8_t *into) {
    return offset <= LONG_MAX && fseek(file.get(), static_cast<long>(offset), SEEK_SET) == 0 &&
           fread(into, 1, bytes, file.get()) == bytes;
  };
  engine::Pack pack;
  const auto *movie = file && pack.open(read) ? pack.find("ignition.bin") : nullptr;
  if (!movie || !movie->size) return;

  // Older packs use the original 24 fps. Only the film follows the card's timing.
  int64_t duration_ms = frames * 1000 / fps;
  const auto *timing = pack.find("ignition.ms");
  char text[8]{};
  if (timing && timing->size < sizeof text &&
      read(timing->offset, timing->size, reinterpret_cast<uint8_t *>(text))) {
    char *end;
    const long ms = std::strtol(text, &end, 10);
    if (*end == '\n') ++end;
    if (end == text + timing->size && ms >= 1000 && ms <= 10000) duration_ms = ms;
  }

  const std::unique_ptr<uint8_t, decltype(&heap_caps_free)> film(
      static_cast<uint8_t *>(heap_caps_malloc(movie->size, MALLOC_CAP_SPIRAM)), heap_caps_free);
  if (!film || !read(movie->offset, movie->size, film.get())) {
    ESP_LOGW("ignition", "Couldn't load ignition.bin from console.pack");
    return;
  }
  frame = static_cast<uint16_t *>(heap_caps_malloc(pixels * sizeof(uint16_t), MALLOC_CAP_SPIRAM));
  hero = static_cast<uint16_t *>(heap_caps_malloc(texture * texture * sizeof(uint16_t), MALLOC_CAP_SPIRAM));
  const auto start = esp_timer_get_time();
  const uint8_t *p = film.get(), *finish = p + movie->size;
  if (frame && hero) {
    for (int i = 0; i < frames; ++i) {
      if (!unpack(p, finish, frame, pixels)) break;
      show(frame);
      const auto left = start + (i + 1) * duration_ms * 1000 / frames - esp_timer_get_time();
      if (left > 0) vTaskDelay(pdMS_TO_TICKS(left / 1000));
      if (i + 1 == frames && unpack(p, finish, hero, texture * texture) && p == finish) {
        began = esp_timer_get_time();
        next = began;
        ESP_LOGI("ignition", "Cold Forged: %d frames in %lld ms", frames, (began - start)/1000);
        return;
      }
    }
  }
  ESP_LOGW("ignition", "Skipping the introduction: bad film or not enough memory");
  release();
}

bool introducing() { return hero != nullptr; }
void refresh_intro() { dirty = true; }

void descend(int detents) {
  if (twist) return;
  direction = detents > 0 ? 1 : -1;
  twist = esp_timer_get_time();
  next = twist;
  haptic::play(haptic::tick);
}

int animate(const uint16_t *welcome, bool dimmed) {
  const auto now = esp_timer_get_time();
  if (!dirty && now < next) return std::clamp<int>((next - now + 999) / 1000, 1, 1000);
  dirty = false;
  if (twist) {
    const float elapsed = (now - twist) / 1000000.f;
    if (elapsed >= 1.5f) {
      show(welcome);
      release();
      knob::take();  // Discard the tail of the triggering spin.
      ESP_LOGI("ignition", "Welcome reached in %lld ms (%d frames)", (now - twist)/1000, rendered);
      return 1000;
    }
    draw(welcome, ease((elapsed-.12f)/1.38f), direction*.25f*ease(elapsed/.31f), 32, -100);
    ++rendered;
  } else {
    const int64_t ms = (now - began)/1000;
    const int sweep = ms % 9000;
    const int fade = std::lround(32 * ease((ms - 1000)/1000.f));
    const int shine = dimmed ? -100 : sweep * 3/5 - 60;
    draw(welcome, 0, 0, fade, shine);
    if (ms >= 2000 && (sweep >= 950 || dimmed)) {
      if (!next || now - began < 3000000) ESP_LOGI("ignition", "Holding for a physical twist");
      next = now + (9000 - sweep) * 1000LL;
      return std::min(1000, 9000 - sweep);
    }
  }
  if (now >= next) next = std::max(next + period, now);
  return std::max<int>(0, (next - esp_timer_get_time()) / 1000);
}

}  // namespace screen
