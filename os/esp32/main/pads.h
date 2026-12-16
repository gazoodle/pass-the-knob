// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Xbox controllers over Bluetooth LE, and their buttons sent on to the S3 (pads.cpp says how).
#pragma once

namespace pads {

// Starts Bluetooth, reconnects the controllers this chip remembers whenever they are switched
// on, and listens for the S3 on the link. Needs the settings (NVS) and the network started.
void start();

}  // namespace pads
