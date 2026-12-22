// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The knob's USB port as a host, and a serial port found on it, for a knob cloning itself onto
// another (clone.h).
#pragma once

#include <atomic>
#include <string>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/stream_buffer.h"
#include "freertos/task.h"
#include "hal/usb_serial_jtag_ll.h"
#include "usb/cdc_acm_host.h"
#include "esp_timer.h"
#include "usb/usb_host.h"
#include "usb/vcp_ch34x.h"

namespace clone {

inline const char *const tag = "clone";
// A knob's main chip is Espressif's: 0x1001 is the fixed port esptool reaches it through, and
// 0x4001 the port of TinyUSB's it has while setting up (cable.h), which is esp_tinyusb's number
// for a device that is a serial port and nothing else. Its second chip is behind a CH340.
inline constexpr uint16_t espressif = 0x303a, loader_port = 0x1001, card_port = 0x4001;
inline constexpr uint16_t qinheng = 0x1a86, bridge_port = 0x7523;

// The port is a host while one of these lives, and esptool's serial port again after it.
class Host {
 public:
  Host() {
    // The knob has no interrupt left at level 1 alone on the web server's core (2026-12-21:
    // "No free interrupt inputs for USB interrupt"), so any of the lower levels will do, and
    // failing that one shared with another.
    for (const int flags : {ESP_INTR_FLAG_LOWMED, ESP_INTR_FLAG_LOWMED | ESP_INTR_FLAG_SHARED}) {
      usb_host_config_t config{};
      config.intr_flags = flags;
      if ((err_ = usb_host_install(&config)) == ESP_OK) break;
    }
    if (err_ != ESP_OK) return;
    xTaskCreate(events, "usb host", 4096, this, 6, nullptr);
    drivers_ = cdc_acm_host_install(nullptr) == ESP_OK;
  }
  ~Host() {
    if (err_ == ESP_OK) {
      ESP_LOGI(tag, "Giving the port back");
      // A port just closed may not have let go yet, and the driver won't leave until it has.
      for (int turn = 0; drivers_ && turn < 20 && cdc_acm_host_uninstall() != ESP_OK; turn++) vTaskDelay(pdMS_TO_TICKS(50));
      // The task that handles the library's events takes it down, so nothing else is in it
      // then. Waited for with a semaphore of its own: a task's notifications are used by
      // stream buffers too, and one left over ended this wait at once, so the library was
      // taken down under that task and the knob restarted (2026-12-22).
      stop_ = true;
      xSemaphoreTake(stopped_, pdMS_TO_TICKS(5000));
    }
    // As cable.cpp gives the port back. An install that fails has taken it all the same.
    usb_serial_jtag_ll_phy_enable_external(false);
    vSemaphoreDelete(stopped_);
  }
  Host(const Host &) = delete;
  Host &operator=(const Host &) = delete;
  explicit operator bool() const { return err_ == ESP_OK && drivers_; }

 private:
  static void events(void *arg) {
    auto *host = static_cast<Host *>(arg);
    while (!host->stop_) {
      uint32_t flags = 0;
      usb_host_lib_handle_events(pdMS_TO_TICKS(50), &flags);
      if (flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) usb_host_device_free_all();
    }
    // The library frees its devices only as its events are handled.
    usb_host_device_free_all();
    esp_err_t left = usb_host_uninstall();
    for (int turn = 0; left != ESP_OK && turn < 40; turn++) usb_host_lib_handle_events(pdMS_TO_TICKS(50), nullptr), left = usb_host_uninstall();
    if (left != ESP_OK) ESP_LOGE(tag, "The port's host couldn't be taken down: %s", esp_err_to_name(left));
    xSemaphoreGive(host->stopped_);
    vTaskDelete(nullptr);
  }

  esp_err_t err_ = ESP_FAIL;
  bool drivers_ = false;
  std::atomic<bool> stop_{false};
  const SemaphoreHandle_t stopped_ = xSemaphoreCreateBinary();
};

// A serial port of the other knob's main chip, spoken to in lines as a computer does (cable.h).
class Port {
 public:
  // Waits this long for the port to come.
  Port(uint16_t product, uint32_t wait_ms) : heard_(xStreamBufferCreate(4096, 1)) {
    cdc_acm_host_open_config_t config{};
    config.vid = espressif;
    config.pid = product;
    config.connection_timeout_ms = wait_ms;
    config.out_buffer_size = 4096;
    config.in_buffer_size = 512;
    config.user_arg = this;
    config.data_cb = [](const uint8_t *data, size_t size, void *self) {
      xStreamBufferSend(static_cast<Port *>(self)->heard_, data, size, 0);
      return true;
    };
    // The port is closed by whoever has this, not here, where it may be in the middle of sending.
    config.event_cb = [](const cdc_acm_host_dev_event_data_t *event, void *self) {
      if (event->type == CDC_ACM_HOST_DEVICE_DISCONNECTED) static_cast<Port *>(self)->gone_ = true;
    };
    if (!heard_ || cdc_acm_host_open_v2(&config, &device_) != ESP_OK) device_ = nullptr;
  }
  ~Port() {
    if (device_) cdc_acm_host_close(device_);
    if (heard_) vStreamBufferDelete(heard_);
  }
  Port(const Port &) = delete;
  Port &operator=(const Port &) = delete;
  explicit operator bool() const { return device_ && !gone_; }

  // As a computer's serial driver says it has the port open.
  void take_up() { cdc_acm_host_set_control_line_state(device_, true, false); }

  bool send(const void *data, size_t size) {
    return *this && cdc_acm_host_data_tx_blocking(device_, static_cast<const uint8_t *>(data), size, 10'000) == ESP_OK;
  }
  bool send(const std::string &text) { return send(text.data(), text.size()); }

  // The next line that isn't empty, or nothing after this many seconds of silence. The knob
  // takes what is sent 2 KB at a time, and hands on a last part that ends in a full 64-byte
  // packet only when something follows it, so each silent second it is sent an empty line,
  // which is no command (as flash.py's line() does).
  std::string line(int seconds, bool nudge = true) {
    std::string text;
    for (int quiet = 0; quiet < seconds && *this;) {
      char c;
      if (xStreamBufferReceive(heard_, &c, 1, pdMS_TO_TICKS(1000)) == 0) {
        quiet++;
        if (nudge) send("\n");
      } else if (c == '\n') {
        if (!text.empty()) return text;
      } else if (c != '\r' && text.size() < 512) {
        text += c;
      }
    }
    return "";
  }

  // A command's answer with its `ok` taken off: empty if it was `no`, and `why` then says so.
  // An `ok` alone is a space, so that it isn't taken for a refusal.
  std::string ask(const std::string &command, int seconds, std::string &why) {
    const std::string said = send(command + "\n") ? line(seconds) : "";
    if (said == "ok") return " ";
    if (said.rfind("ok ", 0) == 0) return said.substr(3);
    why = said.rfind("no ", 0) == 0 ? "the other Knob said: " + said.substr(3) : "the other Knob stopped answering";
    return "";
  }

 private:
  StreamBufferHandle_t heard_;
  cdc_acm_dev_hdl_t device_ = nullptr;
  std::atomic<bool> gone_{false};
};

// Says `knob card` every three seconds until a line begins with `answer`, and is that line, or
// nothing if none did.
inline std::string knock(Port &port, const char *answer, int times) {
  for (int time = 0; time < times && port; time++) {
    port.send("knob card\n");
    for (const int64_t until = esp_timer_get_time() + 3'000'000; esp_timer_get_time() < until;)
      if (const std::string said = port.line(1, false); said.rfind(answer, 0) == 0) return said;
  }
  return "";
}

// Which of a knob's two chips is at the other end of the cable, which is which way up the plug
// is at that knob: its main chip, running or setting up, or the serial bridge to its second.
enum class Side { none, main, second };

inline bool present(Side side) {
  if (side == Side::main) return Port(loader_port, 300) || Port(card_port, 300);
  cdc_acm_host_device_config_t config{};
  config.connection_timeout_ms = 300;
  config.out_buffer_size = 64;
  cdc_acm_dev_hdl_t bridge = nullptr;
  if (ch34x_vcp_open(bridge_port, 0, &config, &bridge) != ESP_OK) return false;
  cdc_acm_host_close(bridge);
  return true;
}

// Whichever is there, looked for this long.
inline Side on_cable(int seconds) {
  for (const int64_t until = esp_timer_get_time() + seconds * 1'000'000ll;;) {
    for (const Side side : {Side::main, Side::second})
      if (present(side)) return side;
    if (esp_timer_get_time() >= until) return Side::none;
  }
}

// Waits this long for the plug to be turned to that side.
inline bool turned_to(Side side, int seconds) {
  for (const int64_t until = esp_timer_get_time() + seconds * 1'000'000ll; !present(side);) {
    if (esp_timer_get_time() >= until) return false;
    vTaskDelay(pdMS_TO_TICKS(700));
  }
  return true;
}

}  // namespace clone
