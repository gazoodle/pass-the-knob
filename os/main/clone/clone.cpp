// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "../clone.h"

#include <atomic>
#include <mutex>
#include <string>

#include "battery.h"
#include "board.h"
#include "card.h"
#include "chips.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "progress.h"
#include "usb.h"

namespace clone {
namespace {

std::mutex lock;
engine::Update now;             // What the engine is told.
std::atomic<bool> busy{false};  // A look or a clone is running. One at a time.

// The other knob's main chip and its card. A knob left setting up by a clone that stopped part
// way is taken up where it is, if it has this Knob OS.
std::string main_side() {
  {
    Port left(card_port, 500);
    if (left) {
      left.take_up();
      if (knock(left, "knob card ready", 3) == std::string("knob card ready ") + esp_app_get_description()->version) return fill(left);
      std::string unsaid;
      left.ask("restart", 30, unsaid);
    }
  }
  const std::string why = firmware();
  return why.empty() ? card() : why;
}

// Why the other knob isn't yet a clone of this one, or nothing if it is. Each side is done
// only as far as it needs, so this can be done again after it has stopped anywhere, and it
// begins with whichever way up the plug is at the other knob.
std::string cloned() {
  if (battery::low()) return "the battery is low. Charge this Knob first";
  Host host;
  if (!host) return "this Knob's port couldn't be made to look";
  const Side first = on_cable(5);
  if (first == Side::none) return "no Knob answered on the cable";

  if (const std::string why = first == Side::main ? main_side() : second(); !why.empty()) return why;
  tell("Turn the plug over at the new Knob", true);
  const Side other = first == Side::main ? Side::second : Side::main;
  if (!turned_to(other, 300)) return "the plug wasn't turned over at the new Knob";
  return other == Side::main ? main_side() : second();
}

void cloning(void *) {
  ESP_LOGI(tag, "Cloning this knob onto the one on the cable");
  const std::string why = cloned();
  // What is done stays done, so doing it again carries on from here.
  const std::string said = why.empty() ? "Cloned. Unplug the new Knob" : "Not finished: " + why;
  ESP_LOG_LEVEL(why.empty() ? ESP_LOG_INFO : ESP_LOG_ERROR, tag, "%s", said.c_str());
  tell(said, false);
  busy = false;
  vTaskDelete(nullptr);
}

// What is on the cable: a knob to clone onto, or why not.
std::string looked() {
  std::string why;
  bool found = false;
  if (battery::level().source == engine::Power::Source::usb) {
    why = "This Knob is plugged in to power, and looks for another only on its battery.";
  } else {
    ESP_LOGI(tag, "Making the port a host, to look down the cable");
    Host host;
    found = host && on_cable(5) != Side::none;
    why = host ? "No Knob answered. Is it switched on, and does the cable carry data?" : "This Knob's port couldn't be made to look.";
  }
  ESP_LOGI(tag, "%s", found ? "A Knob is on the cable" : why.c_str());
  {
    const std::lock_guard<std::mutex> guard(lock);
    now.news = found ? "Another Knob is on the cable. Everything on it will be replaced" : "";
    now.clone = true;
    now.doing.clear();
    now.percent = -1;
  }
  board::update_changed();
  return found ? "A Knob is on the cable, and could be cloned onto.\n" : why + "\n";
}

void run(TaskFunction_t task) {
  if (busy.exchange(true)) return;
  if (xTaskCreate(task, "clone", 8192, nullptr, 5, nullptr) == pdPASS) return;
  ESP_LOGE(tag, "No memory for the task");
  busy = false;
}

#ifdef CONFIG_KNOB_DEV
esp_err_t dev(httpd_req_t *req) {
  std::string said = "A clone is started. /log says how it goes.\n";
  if (req->method == HTTP_POST) start();
  else if (busy.exchange(true)) said = "Busy.\n";
  else said = looked(), busy = false;
  httpd_resp_set_type(req, "text/plain; charset=utf-8");
  return httpd_resp_sendstr(req, said.c_str());
}
#endif

}  // namespace

void tell(const std::string &doing, bool cloning, int percent) {
  if (percent <= 0) ESP_LOGI(tag, "%s", doing.c_str());  // Each thing it does, once, and not each hundredth of it.
  {
    const std::lock_guard<std::mutex> guard(lock);
    now.doing = doing;
    now.installing = cloning;
    now.percent = percent;
  }
  board::update_changed();
}

engine::Update state() {
  const std::lock_guard<std::mutex> guard(lock);
  return now;
}

void look() {
  run([](void *) {
    looked();
    busy = false;
    vTaskDelete(nullptr);
  });
}

void start() { run(cloning); }

void serve([[maybe_unused]] httpd_handle_t server) {
#ifdef CONFIG_KNOB_DEV
  httpd_uri_t uri{};
  uri.uri = "/usb";
  uri.method = static_cast<httpd_method_t>(HTTP_ANY);  // One handler: the server has no room for two.
  uri.handler = dev;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &uri));
#endif
}

}  // namespace clone
