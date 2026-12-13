// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The card's files, for whoever is developing the knob: /card lists every file with its size,
// and /card/<path> is that file. Only a development build (CONFIG_KNOB_DEV) serves them, as
// the card holds the welcome a knob was given and whatever else was put on it.
// The web server does one thing at a time, so the phones wait while a big file is sent.
#pragma once
#include "esp_http_server.h"

namespace files {

// Adds the addresses to the server, in a development build. Otherwise it does nothing.
void serve(httpd_handle_t server);

}  // namespace files
