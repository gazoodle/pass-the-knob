// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The knob's configuration, all of it, done from a phone at /config: which Wi-Fi the knob is on
// (wifi.h), the screen's way up and brightness, the welcome on the knob's first page, the Xbox
// controllers (pads.h), and fetching a new firmware or a game from an address. The knob has no settings screens of its own.
//
// Anyone on the knob's network can open the page, so it works only with the key that link()
// puts in the page's address. The knob shows that address as a code, so whoever can see the
// screen may change the settings. A knob with no home network saved has nothing to protect and
// asks for no key, which is how it is first set up.
#pragma once
#include <functional>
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
// Restarts the knob a second from now, with everything kept. False if it couldn't be started.
bool restart_in_a_second();

// The settings as JSON, for the page at /config (settings.h) and for whoever came with this
// key. Everyone is told the firmware's "version" and the "engine"'s, "where" the knob is and
// whether that is its "own_wifi", its "address", the "second" chip's version and "second_address" (link.h), its "power", what there is to "update" in a sentence (update.h), how many "games" are on the card, the "card" in words and its size and free space in
// bytes ("card_bytes", "card_free"), whether it is a "dev" build, and whether they are "allowed" to
// change anything. The About page shows those. Someone who is allowed is also told
// the "key" to post with, "ssid", "has_password", the "networks" remembered by name with the one joined first, "home", "brightness", "url", the "release"'s address, the update's
// "status", the "welcome" words with "longest_welcome" and "welcome_bare", and the controllers
// (pads.h): whether the second chip is "pads_answering", whether it is "pairing", and the
// "pads" connected, a name or null for each of the four.
std::string state(std::string_view key);
// How much of the card is free, as the About pages say it: "84% free of 499 MB", "No card".
std::string card();
// Handles what the page posts, a JSON object. "key" is the key the page came with. To save:
// "ssid", "password", "url", "release" and "brightness" (a missing one is left as it is). To act: "turn":
// true turns the screen a quarter, "home": true or false changes the Wi-Fi mode and restarts,
// and "go": true fetches the firmware. "welcome" saves the welcome's words and "welcome_bare"
// whether the knob's own are left off, "pack" fetches a pack, "pads": "pair" or "forget" looks
// for a new controller or forgets them all, and "reset": true forgets everything; each of those
// does nothing else. Returns what to tell the person, and whether it
// was accepted.
std::string post(std::string_view body, bool &accepted);
// What the page posts to /config/welcome: the welcome's picture, a whole screen as the engine
// takes one (engine/picture.h), or nothing, to take the picture away. Answers as post() does.
std::string welcome_picture(std::string_view key, std::string_view bytes, bool &accepted);
// What the page asks of /config/networks: the networks the knob can hear now, as wifi::heard()
// gives them, a JSON list of {"name", "bars", "open", "remembered"}. The knob listens when
// this is asked and at no other time. Not accepted, and the answer is words for the person,
// if it can't listen now.
std::string networks(std::string_view key, bool &accepted);
// What the page posts to /config/pack: a pack's file, as packs::take() is given one. Answers
// as post() does.
std::string pack_file(std::string_view key, const std::string &name, size_t size, const std::function<int(char *, size_t)> &read, bool &accepted);

}  // namespace config
