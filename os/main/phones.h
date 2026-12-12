// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The phones: the knob's Wi-Fi (wifi.h), the pages it serves from the card, and the WebSocket
// each phone keeps open. What phones do is reported through board::phone_joined,
// phone_said and phone_gone.
#pragma once
#include <string_view>

namespace phones {

void start();
// False, having sent nothing, if that phone's connection has ended.
bool send(int phone, std::string_view message);
// Ends a phone's connection. It is not reported as gone.
void drop(int phone);

}  // namespace phones
