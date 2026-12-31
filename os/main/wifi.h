// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The knob's radio, which is in one of two modes, chosen by a setting:
//   its own: the knob is an open access point, "Pass the Knob", at 192.168.4.1. It plays anywhere.
//   home:    the knob joins a Wi-Fi network it has been given, the newest of those it
//            remembers that is in range, and is reached there, by phones
//            on that network and by a computer reading its log.
// Either way it answers to the name pass-the-knob.local.
#pragma once
#include <mutex>
#include <string>
#include <vector>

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

// Saves a home network to join from now. The knob remembers the last four it was given
// (engine/networks.h), and at each join takes the newest of them that it hears, so one taken
// out and given another Wi-Fi joins its own again at home. A null password keeps the one
// remembered for that name. No name forgets them all. False if it can't be saved.
bool remember(const std::string &name, const std::string *password);
std::vector<std::string> remembered();  // Their names, the one joined first.

// A network the knob can hear: its name, how strong from 1 to 4, whether it asks for no
// password, and whether the knob remembers it.
struct Heard {
  std::string name;
  int bars;
  bool open, remembered;
};
// Listens for networks, which takes two or three seconds, and adds them to `into`, the
// strongest first. Only when asked: phones on the knob's own Wi-Fi wait while it listens.
// False, and `why` says why, if it can't now.
bool heard(std::vector<Heard> &into, std::string &why);
// Saves the mode. It takes effect at the next start.
bool choose(bool home);

// A knob carried away from the access point it joined leaves it, once its signal has fallen,
// and joins the strongest. Only while `free` says that would interrupt nothing, which is
// asked on any task. mend() is for when what was in the way has ended.
void move_when(bool (*free)());
void mend();
// The home network's signal as it is now, in a sentence. Empty while not on one.
std::string signal();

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
  std::unique_lock<std::mutex> radio_;  // Held while the radio is beside its own access point.
};

}  // namespace wifi
