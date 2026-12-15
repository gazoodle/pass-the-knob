// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Getting a pack (storage/README.md) onto the card: the knob fetches it from an address, as it
// fetches its firmware.
#pragma once
#include <string>
#include "esp_http_client.h"

namespace packs {

// How the knob asks for anything it fetches, a pack or its firmware. The buffers are far
// larger than ESP-IDF's 512 bytes because a GitHub release answers with an address of about
// 900 characters to go to instead (907 measured, 2026-12-15), and at 512 the fetch failed
// with "Out of buffer". The address must outlive what is returned.
esp_http_client_config_t request(const char *url);

// Downloads what is at an address into a file, going on to wherever its server says it is
// instead. False, with why, if it didn't all arrive, and then the file is not to be used.
bool download(const std::string &url, const char *into, std::string &why);

// Fetches the pack at this address and hands it to the board to put on the card. The file's
// name in the address is the pack's: console.pack is the console's pages, and any other is a
// game. It takes as long as the fetch does. `news` says how it went, for whoever asked.
// False if the pack was not fetched, when the card is as it was.
bool fetch(const std::string &url, std::string &news);

}  // namespace packs
