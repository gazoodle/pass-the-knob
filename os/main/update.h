// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The knob's upkeep, at /update: which Wi-Fi it is on (wifi.h), and fetching a new firmware from
// an address and restarting into it.
//
// Anyone on the knob's network can open the page, so nothing on it works until someone holding
// the knob allows it: allow() opens a window of a few minutes, and only then can the settings be
// changed or an update started.
#pragma once
#include <string>
#include <string_view>

namespace update {

// Loads the settings and keeps this firmware: until this is called, a restart would go back to
// the firmware before it. Call it once everything an update needs is running.
void start();

// Opens the window. For a physical action on the knob only, never for a request from a phone.
void allow();

// The page at /update.
std::string page();
// Handles what the page posts, a JSON object: "ssid", "password" and "url" to save (a missing
// one is left as it is), "home": true or false to change the Wi-Fi mode and restart, and
// "go": true to start the update. Returns what to tell the person,
// and whether it was accepted.
std::string post(std::string_view body, bool &accepted);

}  // namespace update
