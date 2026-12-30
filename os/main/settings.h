// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The settings page's addresses on the phones' server. What the settings are, and who may
// change them, is config.h's business: this is only how a page reaches them.
//
//   GET  /config          The page. The firmware has one of its own (settings.html), so a knob
//                         with a blank card can be set up. If the console's pack on the card
//                         has a skin, web/config/index.html, that is sent in its place.
//   GET  /config?plain    Always the firmware's own, so a skin that is broken can't shut
//                         anyone out of the settings.
//   GET  /config/state    The knob's settings as JSON (config::state()), for either page.
//   GET  /config/networks The networks the knob can hear (config::networks()), which it
//                         listens for when this is asked.
//   GET  /about           The About page: the firmware's own (about.html), or the console's
//                         pack's web/about/index.html. It shows what /config/state tells
//                         everyone, so it needs no key.
//   GET  /help            The help page: the firmware's own (help.html), or the console's pack's
//                         web/help/index.html, with its other files at /help/<file>.
//   GET  /help/steps      The knob's first instructions (engine/guide.h), as JSON: a list of
//                         {"heading", "words"}.
//   GET  /config/<file>   A skin's other files, from web/config/ in the console's pack.
//   POST /config          A change, as JSON (config::post()).
//   POST /config/welcome  The welcome's picture (config::welcome_picture()).
//
// The key from the settings code comes as ?k= on the page's address and on /config/state,
// /config/networks and /config/welcome, and as "key" in what is posted to /config.
#pragma once
#include "esp_http_server.h"

namespace settings {

// Registers the addresses. Call it before any wider pattern is registered.
void serve(httpd_handle_t server);

}  // namespace settings
