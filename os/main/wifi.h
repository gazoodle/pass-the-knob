// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The knob's radio, which is in one of two modes, chosen by a setting:
//   its own: the knob is an open access point, "Pass the Knob", at 192.168.4.1. It plays anywhere.
//   home:    the knob joins a Wi-Fi network it has been given, and is reached there, by phones
//            on that network and by a computer reading its log.
// Either way it answers to the name pass-the-knob.local.
#pragma once
#include <string>

namespace wifi {

// Starts the radio in the saved mode, and returns before a home network has been joined: that
// takes seconds, and on_change() says when it has happened. If the home network can't be
// joined within 20 seconds, the knob becomes its own access point for this run, and says so,
// so that it can always be reached.
void start();
// Waits until the start has joined the home network or given up on it.
void wait();

// Calls `changed`, from the Wi-Fi's own task, whenever something below changes: a phone joins
// or leaves the knob's Wi-Fi, the home network is found or lost, or one is saved where there
// was none. Set it before start().
void on_change(void (*changed)());

bool own();               // The knob is its own Wi-Fi now, whatever its setting says.
std::string own_name();   // The name of the knob's own Wi-Fi.
std::string address();    // Where the knob's pages are, such as "http://192.168.4.1".
int phones_joined();      // Phones on the knob's own Wi-Fi now.

// Where the knob is and how to reach it, in a sentence.
std::string where();
bool home();              // The saved mode, which is the running one unless joining failed.
std::string network();    // The home network's name, or empty if none has been given.
bool has_password();

// Saves the home network. A null password keeps the one there is. False if it can't be saved.
bool remember(const std::string &name, const std::string *password);
// Saves the mode. It takes effect at the next start.
bool choose(bool home);

// For as long as one of these lives, the knob can reach the home network if it has been given
// one: it is there already in home mode, and otherwise joins it beside its own access point,
// and leaves again at the end. ok() is false, and why() says why, if it couldn't join.
class Reach {
 public:
  Reach();
  ~Reach();
  Reach(const Reach &) = delete;
  Reach &operator=(const Reach &) = delete;
  bool ok() const { return ok_; }
  const std::string &why() const { return why_; }

 private:
  bool ok_ = true, joined_ = false;
  std::string why_;
};

}  // namespace wifi
