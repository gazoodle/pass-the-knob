// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Getting a pack (storage/README.md) onto the card: the knob fetches it from an address, as it
// fetches its firmware.
#pragma once
#include <string>

namespace packs {

// Fetches the pack at this address and hands it to the board to put on the card. The file's
// name in the address is the pack's: console.pack is the console's pages, and any other is a
// game. It takes as long as the fetch does. `news` says how it went, for whoever asked.
// False if the pack was not fetched, when the card is as it was.
bool fetch(const std::string &url, std::string &news);

}  // namespace packs
