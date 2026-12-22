// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The card, reached from a computer over the S3's own USB port, for the flasher
// (tools/flasher/flash.py): it backs a knob's card up, fills it with a release's packs, and
// puts a backup back.
//
// While Knob OS runs it listens on the serial port esptool writes the firmware through for one
// line, `knob card`, answers `ok card` and restarts into setting up, where nothing but the card
// runs: no engine, Wi-Fi or games. Setting up gives the USB port to the S3's own USB
// controller (TinyUSB), which is several times faster, so that port goes and a new one comes,
// Espressif's 0x303A with a product number other than 0x1001. Leaving gives it back. A command
// there is a line, answered `ok …` or `no <why>`, and a file's bytes follow the line that says
// how many:
//
//   knob card         `knob card ready <Knob OS's version>`
//   list              a line `<size> <path>` for each file, then `end`
//   get <path>        `ok <size>`, then the file, then a line of its SHA-256 as it was read
//   put <size> <path> the file, then `ok`. Its folders are made, and it replaces what was there
//   sum <path>        `ok <its SHA-256>`, read back from the card
//   erase             everything on the card is deleted
//   space             `ok <the card's size> <what is free>`, in bytes
//   restart           Knob OS starts as usual
//   from <who>        the screen says who is setting the knob up, in place of "a computer"
//
// A path is relative to the card's root. A cable unplugged for a minute also restarts the knob
// as usual.
#pragma once

#include "driver/i2c_master.h"

namespace cable {

// Listens for `knob card`, on a task of its own. Started only after the firmware has kept
// itself, so a firmware that can't start still rolls back.
void listen();

// True at the start that follows `knob card`, and only then.
bool wanted();

// Says on the screen that the knob is being set up, and answers the computer until it says
// `restart` or the cable is unplugged.
[[noreturn]] void serve(i2c_master_bus_handle_t bus);

}  // namespace cable
