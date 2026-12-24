// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The card's files, for whoever is developing the knob: /card lists every file with its size,
// and /card/<path> is that file. A whole-screen picture posted to /card/dev/<name> goes into
// the card's dev folder, which the knob shows on its dev page (engine/board.h), and nothing
// posted there takes that picture away. The knob itself is worked from a computer too, so that a
// script can play a game on it: a line posted to /dial is one of the words tools/sim takes for
// its dial ("turn 2", "tap 180 180", "hold 180 180", "longhold 180 180"), or "crash", which
// faults on purpose to try what a crash leaves behind (diag.cpp), and /dial.bmp is the
// screen as the engine last drew it. Only a development build (CONFIG_KNOB_DEV) serves them, as
// the card holds the welcome a knob was given and whatever else was put on it.
// The web server does one thing at a time, so the phones wait while a big file is sent.
#pragma once
#include "esp_http_server.h"

namespace files {

// Adds the addresses to the server, in a development build. Otherwise it does nothing.
void serve(httpd_handle_t server);

}  // namespace files
