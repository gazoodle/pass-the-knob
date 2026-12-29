// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Getting a pack (storage/README.md) onto the card: the knob fetches it from an address, as it
// fetches its firmware.
#pragma once
#include <functional>
#include <string>
#include "esp_http_client.h"

namespace packs {

// How the knob asks for anything it fetches, a pack or its firmware. The buffers are far
// larger than ESP-IDF's 512 bytes because a GitHub release answers with an address of about
// 900 characters to go to instead (907 measured, 2026-12-15), and at 512 the fetch failed
// with "Out of buffer". The address must outlive what is returned.
esp_http_client_config_t request(const char *url);

// Whether this build may fetch from an address at all: a release build only from an https
// one or a plain http one at a 10.x address (engine::release::trusted()), and a development
// build from anywhere (sdkconfig.release). It is the address asked
// for that is checked, and not one its server sends the knob on to.
bool allowed(const std::string &url);

// Downloads what is at an address into a file, going on to wherever its server says it is
// instead. False, with why, if it didn't all arrive, and then the file is not to be used.
// `arrived` is told the size of each piece as it comes.
bool download(const std::string &url, const char *into, std::string &why, const std::function<void(size_t)> &arrived = {});

// Fetches the pack at this address as fetch() does, below, and checks it, but leaves it
// waiting: `path` is its place on the card, and board::card_arrived(path) puts it there.
bool stage(const std::string &url, std::string &news, std::string &path, const std::function<void(size_t)> &arrived = {});

// Fetches the pack at this address and hands it to the board to put on the card. The file's
// name in the address is the pack's: console.pack is the console's pages, and any other is a
// game. It takes as long as the fetch does. `news` says how it went, for whoever asked.
// False if the pack was not fetched, when the card is as it was.
bool fetch(const std::string &url, std::string &news);

// A pack that is sent to the knob and not fetched by it, from a phone that has the file
// (owner, 2026-12-29: a knob in a pub could reach no address that had one). `name` is the
// file's, which says where it goes as an address's end does, and `read` fills what it is
// given with the next of the pack's `size` bytes and answers how many, or less than one if
// it broke off. It is checked and put in place as a fetched one is.
bool take(const std::string &name, size_t size, const std::function<int(char *, size_t)> &read, std::string &news);

}  // namespace packs
