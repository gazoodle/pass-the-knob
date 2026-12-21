// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A development build's `/usb`: what is on the other end of the knob's USB cable, found by
// being a host for a few seconds (usb_probe.cpp, a throw-away).
#pragma once

#include "esp_http_server.h"

namespace usb_probe {

void serve(httpd_handle_t server);

}  // namespace usb_probe
