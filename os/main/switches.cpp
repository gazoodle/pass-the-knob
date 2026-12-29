// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "switches.h"
#include <atomic>
#include <cstdlib>
#include "esp_log.h"
#include "esp_timer.h"
#include "knob.h"
#include "nvs.h"
#include "pins.h"
#include "ring.h"

namespace switches {
namespace {

using engine::Ring;

const char *const tag = "switches";
constexpr char settings_namespace[] = "ring", used_key[] = "switch";

void (*turn_seen)() = nullptr;
std::atomic<int> others{0};                    // The second chip's detents since take().
std::atomic<unsigned> own_total{0}, other_total{0};  // Each switch's detents in this run, for /log.
std::atomic<Ring::Switch> used{Ring::Switch::own};
Ring ring;  // The board's task alone uses it.

const char *name(Ring::Switch which) { return which == Ring::Switch::own ? "this chip's switch" : "the second chip's switch"; }

Ring::Switch kept() {
  nvs_handle_t settings;
  uint8_t saved = 0;
  if (nvs_open(settings_namespace, NVS_READONLY, &settings) == ESP_OK) {
    nvs_get_u8(settings, used_key, &saved);
    nvs_close(settings);
  }
  return saved == 1 ? Ring::Switch::other : Ring::Switch::own;
}

void keep(Ring::Switch which) {
  nvs_handle_t settings;
  esp_err_t err = nvs_open(settings_namespace, NVS_READWRITE, &settings);
  if (err == ESP_OK) {
    err = nvs_set_u8(settings, used_key, which == Ring::Switch::other ? 1 : 0);
    if (err == ESP_OK) err = nvs_commit(settings);
    nvs_close(settings);
  }
  if (err != ESP_OK) ESP_LOGE(tag, "Couldn't keep which switch counts the ring, so the next start finds out again: %s", esp_err_to_name(err));
}

}  // namespace

void start(void (*on_turn)()) {
  turn_seen = on_turn;
  used = kept();
  ring = Ring(used);
  if (used == Ring::Switch::other) ESP_LOGW(tag, "The ring is counted by the second chip's switch, because this chip's stopped counting in an earlier run");
  knob::start(pins::knob_clockwise, pins::knob_anticlockwise, on_turn);
}

int take() {
  const int own = knob::take(), other = others.exchange(0);
  own_total += std::abs(own);
  other_total += std::abs(other);

  const int detents = ring.turned(own, other, esp_timer_get_time() / 1000);
  if (ring.used() != used) {
    // A switch has failed, which its owner can't see: the ring goes on working. So it is said
    // where it will be found, in the log, which is kept across restarts.
    ESP_LOGW(tag, "A switch on the ring has failed: %s counted nothing while %s clicked. %s is counted from now on, and at every start",
             name(used), name(ring.used()), name(ring.used()));
    used = ring.used();
    keep(used);
  }
  return detents;
}

void heard(int detents) {
  others += detents;
  if (turn_seen) turn_seen();
}

std::string report() {
  char words[160];
  snprintf(words, sizeof words, "The ring is counted by %s. In this run this chip's switch has counted %u detents and the second chip's %u",
           name(used), own_total.load(), other_total.load());
  return std::string(words) + "\nThis chip's switch, " + knob::stats();
}

}  // namespace switches
