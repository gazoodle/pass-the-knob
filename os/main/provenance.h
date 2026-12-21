// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The record of where this knob was made (engine/provenance.h): kept in the knob's settings,
// through a factory reset too, and checked against the maker's public key, which is in the
// firmware (provenance.pem, written by tools/provenance init).
//
// `/provenance` says the chip's address, what the knob makes of its record, and the record. A
// record posted there is kept if it is the maker's and for this chip, and that is all the
// permission it needs: nobody but the maker can make one. It replaces the record before it,
// which is how a knob signed again, with a new battery say, is brought up to date.
#pragma once

#include <string>

#include "../../engine/provenance.h"
#include "esp_http_server.h"

namespace provenance {

// Reads the record. After the settings are up (nvs_flash_init).
void start();
void serve(httpd_handle_t server);

// The chip's own address, twelve hex digits, which Espressif burnt into it.
std::string mac();
// What the knob makes of its record, worked out when the record is read or changes.
engine::Origin origin();

// For a factory reset, which erases every setting: the record as it is kept, and keeping it again.
std::string record();
void restore(const std::string &line);

}  // namespace provenance
