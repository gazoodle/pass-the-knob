// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The phones: the knob's Wi-Fi (wifi.h), the pages it serves from a pack on the card, and the
// WebSocket each phone keeps open. What phones do is reported through board::phone_joined,
// phone_said and phone_gone.
#pragma once
#include <mutex>
#include <string>
#include <string_view>
#include "esp_http_server.h"

namespace phones {

void start();
// False, having sent nothing, if that phone's connection has ended.
bool send(int phone, std::string_view message);
// Ends a phone's connection. It is not reported as gone.
void drop(int phone);
// As engine::Board::serve(): the pages come from this pack from now on.
void serve(std::string_view pack);
// Answers a request with web/<path> from a pack on the card, named from the card's root, and
// puts how that went in `sent`. False, with nothing sent, if the pack has no such file.
bool send_page(httpd_req_t *req, const std::string &pack, const std::string &path, esp_err_t &sent);

// Reads what a request posted, if it is no longer than `longest`. False if it was too long,
// which the request has then been told, or if whoever sent it went away.
bool receive(httpd_req_t *req, size_t longest, std::string &body);
// Held by whoever replaces a pack on the card, so that no page is being sent from it.
std::mutex &card();

}  // namespace phones
