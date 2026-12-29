// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 AND Apache-2.0
//
// The PolyForm terms apply to Gazoodle's changes. Original decoder from the Waveshare demo:
// Copyright (c) 2016-2024 Espressif Systems (Shanghai) CO LTD
// Modified by planevina 2025-01-20. Apache-2.0 (see LICENSES/Apache-2.0.txt).
// Gazoodle adapted the contact sampling and counting for the Knob's C++ driver, and on
// 2026-12-27 replaced the sampling with interrupts (engine/ring.h has the rule and why).
//
// Ported from the Would I Lie to Yule prototype (firmware/yule.h), which took it from the
// owner's ha-dial project (tools/meter-prototype/firmware/knob.h), a port of Waveshare's demo
// decoder (bidi_switch_knob.c).
#include "knob.h"

#include <atomic>
#include <cstdio>
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ring.h"
#include "sdkconfig.h"

namespace knob {
namespace {

const char *const tag = "knob";

// The knob isn't quadrature. Its switch is a lever the ring's teeth push one way or the other
// (an SSCM110100 on Waveshare's schematic), with a contact for each: a detent pulls one pin
// low clockwise and the other anticlockwise. Every edge on either pin interrupts, and
// engine::Contact says from their times which were detents. Nothing runs while the ring is
// still. The interrupt is not kept in RAM, so one that comes while the flash is being written
// is taken late and its pulse is mismeasured: a firmware being installed ignores the ring
// anyway, and a setting being saved takes a moment.
struct Channel {
  gpio_num_t pin;
  int step;
  engine::Contact contact{};
};
Channel channels[2] = {{GPIO_NUM_NC, +1}, {GPIO_NUM_NC, -1}};

std::atomic<int> turns{0};
void (*turn_seen)() = nullptr;
TaskHandle_t teller = nullptr;

// A development build of either chip also keeps every edge, for trace(): the decoder's numbers
// came from such a record, and the second pulse of a slow click is still to be looked at in one
// (BACKLOG.md). It is to go once that is done.
#if defined(CONFIG_KNOB_DEV) || defined(CONFIG_UPDATE_AP)
#define KNOB_TRACE
struct Edge {
  uint32_t at;  // Microseconds, the low 32 bits.
  uint8_t pin;  // 0 for clockwise.
  uint8_t level;
};
constexpr size_t edges_kept = 1024;
Edge edges[edges_kept];
std::atomic<unsigned> edges_seen{0};
#endif

// The interrupt, for either pin.
void edge(void *which) {
  const auto index = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(which));
  Channel &channel = channels[index];
  const int64_t now = esp_timer_get_time();
  const int level = gpio_get_level(channel.pin);
#ifdef KNOB_TRACE
  edges[edges_seen.fetch_add(1) % edges_kept] = {static_cast<uint32_t>(now), index, static_cast<uint8_t>(level)};
#endif
  if (!channel.contact.edge(now, level == 0)) return;

  turns += channel.step;
  BaseType_t woken = pdFALSE;
  vTaskNotifyGiveFromISR(teller, &woken);
  portYIELD_FROM_ISR(woken);
}

// Says so from a task, since whoever is told may queue an event or send a line, which an
// interrupt can't. Several detents may be told of once: take() has them all.
void tell(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    turn_seen();
  }
}

}  // namespace

void start(int clockwise, int anticlockwise, void (*on_turn)()) {
  turn_seen = on_turn;
  channels[0].pin = static_cast<gpio_num_t>(clockwise);
  channels[1].pin = static_cast<gpio_num_t>(anticlockwise);
  // The task is for the life of the firmware, so nothing stops it.
  if (xTaskCreate(tell, "knob", 3072, nullptr, 6, &teller) != pdPASS) {
    ESP_LOGE(tag, "There was no memory to count the ring with: it will not twist");
    return;
  }

  gpio_install_isr_service(0);  // Whoever else installed it first is welcome to have.
  for (uintptr_t index = 0; index < 2; index++) {
    gpio_config_t io{};
    io.pin_bit_mask = 1ULL << channels[index].pin;
    io.mode = GPIO_MODE_INPUT;
    io.pull_up_en = GPIO_PULLUP_ENABLE;
    io.intr_type = GPIO_INTR_ANYEDGE;
    ESP_ERROR_CHECK(gpio_config(&io));
    ESP_ERROR_CHECK(gpio_isr_handler_add(channels[index].pin, edge, reinterpret_cast<void *>(index)));
  }
}

int take() { return turns.exchange(0); }

// Read with no lock while the interrupt writes, which figures for a log can stand.
std::string stats() {
  std::string words;
  for (const Channel &channel : channels) {
    const engine::Contact::Seen &seen = channel.contact.seen();
    char line[220];
    snprintf(line, sizeof line, "%s: %u counted, %u taken for a slow click's second pulse, %u closures too short to be a detent; pulses of under 1 ms, 1 to 2, 2 to 5, 5 to 20 and 20 or more: %u %u %u %u %u%s",
             channel.step > 0 ? "clockwise" : "anticlockwise", seen.counted, seen.rebounded, seen.chatter, seen.lengths[0], seen.lengths[1],
             seen.lengths[2], seen.lengths[3], seen.lengths[4], channel.step > 0 ? "\n" : "");
    words += line;
  }
  return words;
}

std::string trace() {
#ifdef KNOB_TRACE
  // The last edges, oldest first: microseconds since the edge before, the contact, and the
  // level it went to (0 is closed).
  const unsigned seen = edges_seen.load(), from = seen > edges_kept ? seen - edges_kept : 0;
  std::string words = std::to_string(seen) + " edges in this run, of which the last " + std::to_string(seen - from) + ":\n";
  for (unsigned n = from; n < seen; n++) {
    const Edge &now = edges[n % edges_kept];
    const uint32_t since = n == from ? 0 : now.at - edges[(n - 1) % edges_kept].at;
    char line[32];
    snprintf(line, sizeof line, "%u %c %u\n", static_cast<unsigned>(since), now.pin == 0 ? 'C' : 'A', now.level);
    words += line;
  }
  return words;
#else
  return "";
#endif
}

}  // namespace knob
