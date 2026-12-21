// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// NEVER TEST THIS: a throw-away, for one experiment, and it goes when cloning a Knob is built
// (BACKLOG.md, "Cloning a Knob").
//
// A development build's `/usb` makes the knob's USB port a host for a few seconds and says
// what it found there. It answers whether one knob can reach another over a cable with both on
// their batteries: the other's main chip, and with the plug turned over at its end, the serial
// bridge to its second chip, which may have no power when nothing puts 5 V on the cable.
#include "usb_probe.h"

#include <cstdio>
#include <string>

#include "battery.h"
#include "../../engine/power.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "hal/usb_serial_jtag_ll.h"
#include "usb/usb_host.h"

namespace usb_probe {
namespace {

#ifdef CONFIG_KNOB_DEV
const char *const tag = "usb probe";
constexpr int64_t looking_us = 6'000'000;

// What the host library tells its client: the address of each device as it is enumerated.
struct Found {
  uint8_t addresses[4];
  int count = 0;
};

void heard(const usb_host_client_event_msg_t *event, void *arg) {
  auto *found = static_cast<Found *>(arg);
  if (event->event == USB_HOST_CLIENT_EVENT_NEW_DEV && found->count < 4) found->addresses[found->count++] = event->new_dev.address;
}

// The port is a host while one of these lives, and esptool's serial port again after it.
struct Host {
  esp_err_t err;
  Host() {
    // The knob has no interrupt left at level 1 alone on the web server's core (2026-12-21:
    // "No free interrupt inputs for USB interrupt"), so any of the lower levels will do, and
    // failing that one shared with another.
    for (const int flags : {ESP_INTR_FLAG_LOWMED, ESP_INTR_FLAG_LOWMED | ESP_INTR_FLAG_SHARED}) {
      usb_host_config_t config{};
      config.intr_flags = flags;
      err = usb_host_install(&config);
      if (err == ESP_OK) break;
    }
  }
  ~Host() {
    if (err == ESP_OK) {
      // The library frees its devices only as its events are handled.
      usb_host_device_free_all();
      for (int turn = 0; turn < 20 && usb_host_uninstall() != ESP_OK; turn++) usb_host_lib_handle_events(pdMS_TO_TICKS(50), nullptr);
    }
    // As cable.cpp gives the port back. An install that fails has taken it all the same.
    usb_serial_jtag_ll_phy_enable_external(false);
  }
};

struct Client {
  usb_host_client_handle_t handle = nullptr;
  explicit Client(Found &found) {
    usb_host_client_config_t config{};
    config.max_num_event_msg = 5;
    config.async.client_event_callback = heard;
    config.async.callback_arg = &found;
    usb_host_client_register(&config, &handle);
  }
  ~Client() {
    if (handle) usb_host_client_deregister(handle);
  }
};

std::string look() {
  std::string said = "This knob is on: " + engine::power_words(battery::level()) + "\n";

  Host host;
  if (host.err != ESP_OK) return said + "The port couldn't be made a host: " + esp_err_to_name(host.err) + "\n";

  Found found;
  {
    Client client(found);
    if (!client.handle) return said + "The host had no room for a client\n";

    for (const int64_t until = esp_timer_get_time() + looking_us; esp_timer_get_time() < until;) {
      usb_host_lib_handle_events(pdMS_TO_TICKS(50), nullptr);
      usb_host_client_handle_events(client.handle, pdMS_TO_TICKS(50));
    }

    for (int at = 0; at < found.count; at++) {
      usb_device_handle_t device;
      const usb_device_desc_t *is;
      if (usb_host_device_open(client.handle, found.addresses[at], &device) != ESP_OK) continue;
      if (usb_host_get_device_descriptor(device, &is) == ESP_OK) {
        char line[96];
        const char *what = is->idVendor == 0x303a && is->idProduct == 0x1001 ? "an Espressif chip's own serial port, as a knob's main chip has"
                         : is->idVendor == 0x303a ? "Espressif's, but not a chip's own serial port"
                         : is->idVendor == 0x1a86 || is->idVendor == 0x10c4 || is->idVendor == 0x0403 ? "a serial bridge, as a knob's second chip is behind"
                         : "not known here";
        snprintf(line, sizeof line, "Found %04x:%04x, class %d: ", is->idVendor, is->idProduct, is->bDeviceClass);
        said += std::string(line) + what + "\n";
      }
      usb_host_device_close(client.handle, device);
    }
  }
  if (found.count == 0) said += "Nothing answered in 6 seconds\n";
  return said;
}

esp_err_t probe(httpd_req_t *req) {
  const std::string said = look();
  ESP_LOGI(tag, "%s", said.c_str());
  httpd_resp_set_type(req, "text/plain; charset=utf-8");
  return httpd_resp_sendstr(req, said.c_str());
}
#endif

}  // namespace

void serve([[maybe_unused]] httpd_handle_t server) {
#ifdef CONFIG_KNOB_DEV
  httpd_uri_t uri{};
  uri.uri = "/usb";
  uri.method = HTTP_GET;
  uri.handler = probe;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &uri));
#endif
}

}  // namespace usb_probe
