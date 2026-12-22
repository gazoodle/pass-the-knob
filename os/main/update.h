// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Updating the knob from a release (engine/release.h): a folder of files at an address, with a
// list of what is in it. The knob looks once each time it is switched on, if it has joined a
// home network, and when the About page on its screen is held, and at no other time. It never
// installs anything by itself: the engine's Update page does that when someone holding the
// knob has made its gesture (owner, 2026-12-15).
//
// An install is two parts, and the knob says how far each has got. First it downloads
// everything: the new Knob OS into the spare slot, and the packs and the second chip's
// firmware onto the card, where they wait. If any of that fails, nothing has changed. Then it
// installs: the new Knob OS becomes the one to boot, the packs are put in place, the second
// chip is sent its firmware over the link, and the knob restarts once. If that stops part
// way, each part is whole or as it was, and the next look offers what is left.
//
// The release's files are staged on the card, so a knob with no card is updated from /config
// with a firmware's address, as before.
#pragma once
#include <string>
#include "../../engine/board.h"
#include "esp_err.h"

namespace update {

// Loads the release's address and looks, if the knob is on a home network. Needs the Wi-Fi,
// the card and the board started.
void start();

// Where the release is, such as "http://192.168.0.2:8000", with no slash at its end. Empty
// if none has been given. Saving one is false if it couldn't be kept.
std::string address();
bool remember(std::string address);

// What the engine asks through the board. look() and install() start a task and return at
// once, and board::update_changed() says when state() has something new.
engine::Update state();
void look();
void install();

// How the last look went, in a sentence for the About page: "New: Knob OS and 3 games. …",
// "Nothing new.", or why it couldn't look.
std::string words();

// Fetches the firmware at an address into the spare slot, checks it and makes it the one to
// boot. It takes as long as the fetch does, and the knob runs what it ran until it restarts.
esp_err_t firmware(const std::string &url);

// Whether a firmware is being written at this moment, whoever asked for it: the knob's own
// update page, /config or a computer. The board lets nothing reach the engine from the knob
// while it is.
bool writing();

}  // namespace update
