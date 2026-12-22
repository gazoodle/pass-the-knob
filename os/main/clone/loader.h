// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// One of the other knob's chips in its loader, for a knob cloning itself onto another (clone.h),
// through Espressif's esp-serial-flasher.
#pragma once

#include <algorithm>
#include <string>

#include "esp32_usb_cdc_acm_port.h"
#include "esp_loader.h"
#include "esp_log.h"
#include "progress.h"
#include "usb.h"

// The library's own MD5, which it keeps to itself. mbedTLS's can't be used beside it: the
// chip's ROM has a type of the same name as the library's.
extern "C" {
void MD5Init(struct MD5Context *context);
void MD5Update(struct MD5Context *context, unsigned char const *buf, unsigned len);
void MD5Final(unsigned char digest[16], struct MD5Context *context);
}

namespace clone {

// The speed of a serial bridge, set without being read first: the library's port reads it,
// which a CH340 can't answer, and a chip already told to change was left at one speed with
// the knob at another (2026-12-22).
inline bool set_speed(esp32_usb_cdc_acm_port_t &port, uint32_t baud) {
  cdc_acm_line_coding_t coding{};
  coding.dwDTERate = baud;
  coding.bDataBits = 8;
  return port._acm_device && cdc_acm_host_line_coding_set(port._acm_device, &coding) == ESP_OK;
}

// The library's port stops the firmware if it is used once its device has gone, as when the
// cable is pulled out, so each of these looks first. A cable pulled out between the look and
// the use still stops it.
inline esp32_usb_cdc_acm_port_t &ours(esp_loader_port_t *port) { return *reinterpret_cast<esp32_usb_cdc_acm_port_t *>(port); }
inline bool there(esp_loader_port_t *port) { return ours(port)._acm_device != nullptr; }
inline const esp_loader_port_ops_t *careful() {
  static esp_loader_port_ops_t ops = esp32_usb_cdc_acm_ops;
  ops.read = [](esp_loader_port_t *port, uint8_t *data, const uint16_t size, const uint32_t timeout) {
    return there(port) ? esp32_usb_cdc_acm_ops.read(port, data, size, timeout) : ESP_LOADER_ERROR_FAIL;
  };
  ops.write = [](esp_loader_port_t *port, const uint8_t *data, const uint16_t size, const uint32_t timeout) {
    return there(port) ? esp32_usb_cdc_acm_ops.write(port, data, size, timeout) : ESP_LOADER_ERROR_FAIL;
  };
  ops.enter_bootloader = [](esp_loader_port_t *port) {
    if (there(port)) esp32_usb_cdc_acm_ops.enter_bootloader(port);
  };
  ops.reset_target = [](esp_loader_port_t *port) {
    if (there(port)) esp32_usb_cdc_acm_ops.reset_target(port);
  };
  ops.change_transmission_rate = [](esp_loader_port_t *port, uint32_t baud) {
    return set_speed(ours(port), baud) ? ESP_LOADER_SUCCESS : ESP_LOADER_ERROR_FAIL;
  };
  return &ops;
}

inline uint32_t whole(uint32_t size) { return (size + 3) & ~3u; }  // The loader takes whole words.

// One at a time: the library's port is kept here.
class Loader {
 public:
  // Waits this long for the port to come.
  Loader(uint16_t vendor, uint16_t product, uint32_t wait_ms) {
    port_ = {};
    port_.port.ops = careful();
    port_.device_vid = vendor;
    port_.device_pid = product;
    port_.connection_timeout_ms = wait_ms;
    port_.out_buffer_size = 4096;
    open_ = esp_loader_init_serial(&loader_, &port_.port) == ESP_LOADER_SUCCESS;
  }
  ~Loader() {
    if (open_) esp_loader_deinit(&loader_);
  }
  Loader(const Loader &) = delete;
  Loader &operator=(const Loader &) = delete;
  explicit operator bool() const { return open_; }

  // Why this isn't the chip of a knob, or nothing if it is and is in its loader. A chip behind
  // a serial bridge is given `baud`: it answers first at the speed its loader starts at, and
  // is then spoken to at that.
  std::string connect(target_chip_t kind, uint32_t flash, uint32_t baud = 0) {
    constexpr uint32_t starts_at = 115200;
    if (baud && !set_speed(port_, starts_at)) return "the bridge to the other Knob's second chip wouldn't be set up";
    esp_loader_connect_args_t args = ESP_LOADER_CONNECT_DEFAULT();
    if (const auto err = esp_loader_connect(&loader_, &args); err != ESP_LOADER_SUCCESS) {
      ESP_LOGE(tag, "The other knob's loader didn't answer (%d)", err);
      return "the other Knob's chip wouldn't take a firmware";
    }
    uint32_t has = 0;
    if (esp_loader_get_target(&loader_) != kind || esp_loader_flash_detect_size(&loader_, &has) != ESP_LOADER_SUCCESS || has != flash)
      return "what is on the cable isn't a Knob";
    if (baud > starts_at && esp_loader_change_transmission_rate(&loader_, baud) != ESP_LOADER_SUCCESS) return "the other Knob's second chip wouldn't change its speed";
    return "";
  }

  // Whether the chip's flash already holds, at `to`, the `size` bytes that `read(block, at,
  // size)` gives a block at a time: the chip says what it has there as an MD5.
  template <typename Read>
  bool has(uint32_t to, uint32_t size, const Read &read) {
    MD5Context sum;
    MD5Init(&sum);
    for (uint32_t at = 0; at < size; at += sizeof block_) {
      const uint32_t part = std::min<uint32_t>(size - at, sizeof block_);
      if (!read(block_, at, part)) return false;
      MD5Update(&sum, block_, part);
    }
    uint8_t raw[16];
    MD5Final(raw, &sum);
    uint8_t hex[32];  // As the chip's own loader says it.
    for (int at = 0; at < 16; at++) hex[at * 2] = "0123456789abcdef"[raw[at] >> 4], hex[at * 2 + 1] = "0123456789abcdef"[raw[at] & 15];
    return esp_loader_flash_verify_known_md5(&loader_, to, size, hex) == ESP_LOADER_SUCCESS;
  }

  // Writes those bytes there. Why it couldn't, or nothing.
  template <typename Read>
  std::string write(uint32_t to, uint32_t size, Gauge &gauge, const Read &read) {
    esp_loader_flash_cfg_t flashing{};
    flashing.offset = to;
    flashing.image_size = size;
    flashing.block_size = sizeof block_;
    auto err = esp_loader_flash_start(&loader_, &flashing);  // Which erases that much, and may take a while.
    for (uint32_t at = 0; err == ESP_LOADER_SUCCESS && at < size; at += sizeof block_) {
      const uint32_t part = std::min<uint32_t>(size - at, sizeof block_);
      std::fill_n(block_, sizeof block_, 0xff);
      if (!read(block_, at, part)) return "this Knob couldn't read what it was sending";
      err = esp_loader_flash_write(&loader_, &flashing, block_, part);
      gauge.add(part);
    }
    // Which has the other chip say what it now holds there, and checks that against what was sent.
    if (err == ESP_LOADER_SUCCESS) err = esp_loader_flash_finish(&loader_, &flashing);
    if (err == ESP_LOADER_SUCCESS) return "";
    ESP_LOGE(tag, "Writing 0x%lx of the other knob's flash failed (%d)", static_cast<unsigned long>(to), err);
    return err == ESP_LOADER_ERROR_INVALID_MD5 ? "the firmware didn't arrive on the other Knob as it was sent" : "the other Knob stopped answering part way";
  }

  void restart() { esp_loader_reset_target(&loader_); }

 private:
  static inline esp32_usb_cdc_acm_port_t port_;
  static inline uint8_t block_[1024];
  esp_loader_t loader_;
  bool open_ = false;
};

}  // namespace clone
