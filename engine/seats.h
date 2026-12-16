// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The seats at the table, and what can be asked of them alone. table.h builds the table on
// these, with the phones that sit in them, the marshal and the go-ahead.

#pragma once

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>
#include "quoted.h"
#include "words.h"

namespace engine {

class Seats {
 public:
  static constexpr int nobody = -1;  // Console::tell() for the phones with no seat.

  int seats() const { return static_cast<int>(seats_.size()); }
  std::string name(int seat) const { return has(seat) ? seats_[seat].name : ""; }
  // How old whoever is in a seat is, or 0 if nobody has said.
  int age(int seat) const { return has(seat) ? seats_[seat].age : 0; }

  // The seat a controller was given to, or nobody.
  int seat_with_pad(int controller) const {
    for (int seat = 0; seat < seats(); ++seat)
      if (seats_[seat].pad == controller) return seat;
    return nobody;
  }

 protected:
  struct Seat {
    std::string name;
    int age = 0;           // In years, or 0 if nobody has said.
    uint32_t token = 0;    // None for someone seated with no phone, until a phone takes the seat.
    int nudges = 0;        // How many it has been sent. Its page makes its noise when this goes up.
    int nudger = nobody;   // The seat that sent the last, or nobody for whoever holds the knob.
    int line = 0;          // The number that came with the last.
    uint64_t rested_at = 0;  // When it may be nudged by a phone again.
    uint64_t ask_rested_at = 0;  // When it may ask to be the marshal again.
    uint64_t shout_rested_at = 0;  // When it may shout or think for the room again.
    bool ready = false;    // It has said it is ready for the go-ahead that is awaited.
    int pad = nobody;      // The controller it was given, if any.
    std::string face;      // Its selfie's file (faces.h), or nothing.
    std::string told;      // What the game last told it.
  };

  bool has(int seat) const { return seat >= 0 && seat < seats(); }

  // The seats as they are kept on the card, a line each: the token, the age, the selfie's
  // file or a dash, and the name. Only what makes a phone the same person again after a
  // restart: nudges, readiness, controllers and what a game said are not kept.
  std::string kept() const {
    std::string text;
    for (const Seat &seat : seats_) {
      char token[9];
      std::snprintf(token, sizeof token, "%08x", static_cast<unsigned>(seat.token));
      text += std::string(token) + " " + std::to_string(seat.age) + " " + (seat.face.empty() ? "-" : seat.face) + " " + seat.name + "\n";
    }
    return text;
  }
  // The seats put back from that. A line that can't be read ends it, as a file cut short by
  // the power going would.
  void restore(std::string_view text) {
    seats_.clear();
    while (!text.empty()) {
      const size_t end = text.find('\n');
      if (end == std::string_view::npos) return;
      const std::string_view line = text.substr(0, end);
      text.remove_prefix(end + 1);

      Seat seat;
      const size_t aged = line.find(' ', 9), faced = line.find(' ', aged + 1);
      if (line.size() < 9 || aged == std::string_view::npos || faced == std::string_view::npos) return;
      const bool token = std::from_chars(line.data(), line.data() + 8, seat.token, 16).ec == std::errc();
      const bool age = std::from_chars(line.data() + 9, line.data() + aged, seat.age).ec == std::errc();
      seat.face = line.substr(aged + 1, faced - aged - 1);
      seat.name = line.substr(faced + 1);
      if (!token || !age || seat.name.empty()) return;
      if (seat.face == "-") seat.face.clear();
      seats_.push_back(std::move(seat));
    }
  }

  int seat_with(std::string_view token_text) const {
    uint32_t token = 0;
    std::from_chars(token_text.data(), token_text.data() + token_text.size(), token, 16);
    for (int seat = 0; token != 0 && seat < seats(); ++seat)
      if (seats_[seat].token == token) return seat;
    return nobody;
  }

  // Whether a name is at the table already, in a seat other than this one.
  bool taken(std::string_view name, int but) const {
    for (int seat = 0; seat < seats(); ++seat)
      if (seat != but && words::same(seats_[seat].name, name)) return true;
    return false;
  }

  // What a phone is told of each seat beyond its name, as JSON members in seat order, each
  // only if some seat has one:
  //   ages    how old, 0 where nobody has said
  //   faces   the selfie, as the name its page asks for at /face/<name>, or "" for none
  //   pads    the controller the marshal gave it, or -1
  std::string lists() const {
    std::string json;
    list(json, "ages", [](const Seat &one) { return one.age != 0; }, [](const Seat &one) { return std::to_string(one.age); });
    list(json, "faces", [](const Seat &one) { return !one.face.empty(); }, [](const Seat &one) { return quoted(one.face); });
    list(json, "pads", [](const Seat &one) { return one.pad != nobody; }, [](const Seat &one) { return std::to_string(one.pad); });
    return json;
  }

  std::vector<Seat> seats_;

 private:
  template <typename Has, typename Each> void list(std::string &json, const char *key, Has has_one, Each each) const {
    if (std::none_of(seats_.begin(), seats_.end(), has_one)) return;
    json += std::string(",\"") + key + "\":[";
    for (int seat = 0; seat < seats(); ++seat) json += (seat ? "," : "") + each(seats_[seat]);
    json += "]";
  }
};

}  // namespace engine
