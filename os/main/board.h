// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The knob as the engine sees it: Knob OS's implementation of engine/board.h.
#pragma once
#include <memory>
#include <string>
#include "../../engine/board.h"
#include "driver/i2c_master.h"

namespace board {

// Where the SD card is mounted. A path the engine reads is a path below this.
inline constexpr char card_root[] = "/sd";

// Starts the screen, touch, knob, haptics, Wi-Fi and the phones' server. The card is mounted
// already. The board it returns lasts as long as the firmware.
engine::Board &start(i2c_master_bus_handle_t bus);

// Hands every event to the listener, one at a time, on the task that calls it. Never returns.
[[noreturn]] void run();

// For the phones' server, which runs on its own task: these only queue the event for run().
void phone_joined(int phone);
void phone_said(int phone, std::unique_ptr<std::string> message);
void phone_gone(int phone);
// A controller connected, went, or changed what it is doing (pads.h). From any task.
void pad_changed(int controller, const engine::Pad &now);
// For whoever is developing the knob (files.h): works the knob by the words tools/sim takes for
// its dial, such as "turn 2" and "tap 180 180". From any task: it queues the event. False if the
// queue was full.
bool dial(std::unique_ptr<std::string> command);
// The frame the engine last showed, or none before its first. The engine draws into it on its
// own task, so a copy made on another may be part of one picture and part of the next.
const engine::Frame *shown();
// Turns the screen a quarter clockwise and shows the picture that way up. From any task.
void turn_screen();
// What update.h says of an update has changed, so the engine is to ask again. From any task.
void update_changed();
// Where a file for this path on the card, from the card's root, is written before it takes
// its place: beside it, so that two arriving at once are kept apart.
std::string arrival(const std::string &path);
// A file has been written to arrival(path). It becomes the file at the path, replacing what
// was there, and the engine is told. From any task: it queues the event.
void card_arrived(const std::string &path);
// Waits until everything queued before this was called has been dealt with, such as every
// file that arrived being in its place. False if that took more than 30 seconds. Not from
// the task that calls run().
bool settle();
// Writes a small file to the card, at a path from its root, in the same way. False, with
// nothing changed, if the card couldn't be written to.
bool put(const std::string &path, std::string_view bytes);
// Removes a file from the card, or a folder with everything in it: a path from the card's
// root that starts with a slash, or nothing for everything on the card. False if any of it
// is still there. It tells nobody, so it is for what the engine has no file open on.
bool erase(const std::string &path);

}  // namespace board
