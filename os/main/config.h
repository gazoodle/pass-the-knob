// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The knob's configuration, all of it, done from a phone at /config: which Wi-Fi the knob is on
// (wifi.h), the screen's way up and brightness, and fetching a new firmware from an address.
// The knob has no settings screens of its own.
//
// Anyone on the knob's network can open the page, so it works only with the key that link()
// puts in the page's address. The knob shows that address as a code, so whoever can see the
// screen may change the settings. A knob with no home network saved has nothing to protect and
// asks for no key, which is how it is first set up.
#pragma once
#include <string>
#include <string_view>

namespace config {

// Loads the settings and keeps this firmware: until this is called, a restart would go back to
// the firmware before it. Call it once everything an update needs is running.
void start();

// The page's address, with a new key. The key before it stops working.
std::string link();

// Erases every setting and restarts the knob as it was when new, a second from now. False if
// it couldn't be started, and then nothing is changed. Asked for by the page below with its
// key, or by the factory reset page on the knob's own screen.
bool forget_everything();

// The page at /config, for whoever came with this key.
std::string page(std::string_view key);
// Handles what the page posts, a JSON object. "key" is the key the page came with. To save:
// "ssid", "password", "url" and "brightness" (a missing one is left as it is). To act: "turn":
// true turns the screen a quarter, "home": true or false changes the Wi-Fi mode and restarts,
// and "go": true fetches the firmware. Returns what to tell the person, and whether it was accepted.
std::string post(std::string_view body, bool &accepted);

}  // namespace config
