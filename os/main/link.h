// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The serial link to the knob's second chip (os/esp32/). It is a small network of the two
// chips, made by Espressif's eppp_link: this chip is 10.207.31.1 and the second is 10.207.31.2.
// The link has two wires and no flow control, and loses a byte now and then (docs/design-notes.md
// has the measurements), so everything on it goes by TCP, which sends what was lost again.
//
// The second chip's pages are reached through this one, under /esp32: /esp32/log is its log,
// and in a development build (CONFIG_KNOB_DEV) its firmware is replaced with
//   curl --data-binary @os/esp32/build/knob-esp32.bin http://pass-the-knob.local/esp32/update
// and /link?baud=3000000&kb=1024 tries the link at another speed: that much each way, how long
// it took and what was lost.
#pragma once
#include <functional>
#include <string>
#include "esp_http_server.h"

namespace link_to_esp32 {

// What the second chip says of itself, as the About pages show it: its firmware's version and
// where its own pages are. While it doesn't answer the version is "Not answering", with no
// address.
struct About {
  std::string version, address;
};
// What it last said, at once: the About page is drawn from this on the engine's task, where a
// second spent asking was a second with the last page still on the glass (owner, 2026-12-22).
About about();
// Asks it now, which takes up to a second, and keeps the answer for about(). The board is told
// (board::update_changed()) if it differs from what was kept. Never from the engine's task.
// It is asked when its connection for controllers comes up or ends (pads.cpp), which is when
// it has started or stopped, and by an update, which must know what it runs now.
About learn();

// Replaces the second chip's firmware with this file, which it checks and then restarts into.
// False, with why, if it didn't take it, and then it runs what it ran before.
// `sent` is told the size of each piece as it goes.
bool update(const char *file, std::string &why, const std::function<void(size_t)> &sent = {});

// Starts the link and adds /esp32 to the server. Needs the network (esp_netif) started.
// The second chip's firmware as a new chip is given it, whole (its /image), to be written from
// where that chip's bootloader goes. False, with why, if it didn't give it.
bool image(std::string &into, std::string &why);

void start(httpd_handle_t server);

}  // namespace link_to_esp32
