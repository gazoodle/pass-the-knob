// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A knob cloning itself onto another over a USB cable, with both on their batteries (owner,
// 2026-12-21). The knob's port is a host only while it looks or clones, and never while there
// is 5 V on it, which is a computer or a charger.
//
// A clone is three parts, and the knob says how far each has got. Knob OS: the other knob's
// main chip is put in its loader and given this knob's own bootloader, partition table and the
// Knob OS it is running, with nothing kept of its settings (Espressif's esp-serial-flasher).
// Its card: the new Knob OS is asked for the card as a computer asks (cable.h), and it is made
// to hold everything on this one but `state/`, `tmp/` and the saved log, which is what a
// factory reset would leave. And its second chip, which is behind the same port with the plug
// the other way up at that knob: this knob's own second chip gives its firmware over the link
// (link.h), and it is written through the other knob's serial bridge. The other knob is never
// backed up.
//
// A clone can be done again after stopping anywhere (owner, 2026-12-22). It begins with
// whichever way up the plug is, asks for it to be turned over, and does the other side. Each
// part is looked at first and left alone if the other knob has it: a firmware by the MD5 the
// chip gives of its flash, a file by its SHA-256, and a card that was filled and checked whole
// by the list left on it (`state/cloned`). The second chip is tried three times, more slowly.
//
// Not yet: the record that a knob is a clone (BACKLOG.md).
#pragma once
#include "../../engine/board.h"
#include "esp_http_server.h"

namespace clone {

// What the engine asks through the board, in the words of an update: `news` says a knob is on
// the cable, and is empty while none is. look() and start() each start a task and return at
// once, and board::update_changed() says when state() has something new.
engine::Update state();
void look();
void start();

// A development build's `/usb`: a GET looks and says what it found, and a POST starts a clone.
void serve(httpd_handle_t server);

}  // namespace clone
