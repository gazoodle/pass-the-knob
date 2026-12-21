// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Where a knob came from: the record its maker signed for it (tools/provenance), and what the
// knob says of it. A board keeps the record as one line and says whether a signature is the
// maker's; what the line means, and the words for it, are here, so the knob's screen and its
// pages say the same.
//
// A made knob's record is `<JSON as base64>.<the signature of that JSON as base64>`. One line
// with no spaces or quotes in it, because a record may be pasted in from a phone, whose
// clipboard changes quotes. The JSON has the chip's own address (`mac`, twelve hex digits), so a
// record copied to another knob is not that knob's. It also has `serial` and `made`, and
// whatever else its maker wrote, which nothing here reads.
//
// A knob cloned from another carries `clone:<its own mac>:<its parent's line>`, written by the
// knob that made it. Nobody signed that, and it says so: a clone is not authentic until its
// maker gives it a record of its own.
//
// A changed firmware can say anything on its own screen. What this keeps honest is a record
// carried from one knob to another by firmware that hasn't been changed.
#pragma once

#include <cstdlib>
#include <functional>
#include <string>
#include <string_view>

#include "faces.h"

namespace engine {

struct Origin {
  // `wrong` is a record that isn't this knob's, or isn't its maker's, or can't be read.
  enum class Kind { none, made, cloned, wrong } kind = Kind::none;
  int serial = 0;       // The made knob's number, or the number of the one a clone came from. 0 if not known.
  std::string about;    // For the About pages: "Knob No. 7, made 2026-12-21".
  std::string welcome;  // For the welcome, or nothing: "Cloned from Knob No. 7".
};

// Whether a signature is the maker's signature of some bytes. A board's to answer.
using Genuine = std::function<bool(std::string_view bytes, std::string_view signature)>;

namespace provenance {

inline constexpr std::string_view clone = "clone:";
// A record is a few hundred characters, and a clone of a clone a few more. Nothing longer is kept.
inline constexpr size_t longest = 1024;

// The value of a key in the record's JSON: a string without its quotes, or a number's digits.
// ponytail: no escapes and no nesting, which the records tools/provenance writes never have
// in the three keys read here. A JSON reader if a record ever needs more.
inline std::string field(std::string_view json, std::string_view key) {
  const std::string name = "\"" + std::string(key) + "\":";
  size_t at = json.find(name);
  if (at == std::string_view::npos) return "";
  at += name.size();
  while (at < json.size() && json[at] == ' ') ++at;
  const bool text = at < json.size() && json[at] == '"';
  const size_t from = text ? at + 1 : at;
  const size_t to = json.find_first_of(text ? "\"" : ",} ", from);
  return to == std::string_view::npos ? "" : std::string(json.substr(from, to - from));
}

}  // namespace provenance

// What a knob whose chip is `mac` makes of the record it keeps.
inline Origin origin(std::string_view line, std::string_view mac, const Genuine &genuine) {
  using namespace provenance;
  Origin is;
  if (line.empty()) {
    is.about = "No record of where it was made";
    return is;
  }

  // A clone says whose clone it is, back through every knob between to one that was made.
  bool cloned = false;
  for (bool first = true; line.substr(0, clone.size()) == clone; first = false) {
    const size_t colon = line.find(':', clone.size());
    const bool mine = colon != std::string_view::npos && line.substr(clone.size(), colon - clone.size()) == mac;
    if (colon == std::string_view::npos || (first && !mine)) {
      is.kind = Origin::Kind::wrong;
      is.about = "Its record is another knob's";
      return is;
    }
    cloned = true;
    line.remove_prefix(colon + 1);
  }

  const size_t dot = line.find('.');
  const std::string json = dot == std::string_view::npos ? "" : faces::decoded(line.substr(0, dot));
  const std::string signature = dot == std::string_view::npos ? "" : faces::decoded(line.substr(dot + 1));
  const bool signed_by_maker = !json.empty() && !signature.empty() && genuine(json, signature);
  if (signed_by_maker) is.serial = std::atoi(field(json, "serial").c_str());
  const std::string number = is.serial > 0 ? "Knob No. " + std::to_string(is.serial) : "";

  if (cloned) {
    is.kind = Origin::Kind::cloned;
    is.welcome = number.empty() ? "A cloned Knob" : "Cloned from " + number;
    is.about = is.welcome + ". Not authentic";
    return is;
  }
  if (!signed_by_maker) {
    is.kind = Origin::Kind::wrong;
    is.about = "Its record isn't its maker's";
    return is;
  }
  if (field(json, "mac") != mac) {
    is.kind = Origin::Kind::wrong;
    is.serial = 0;
    is.about = "Its record is another knob's";
    return is;
  }

  is.kind = Origin::Kind::made;
  const std::string made = field(json, "made");
  is.about = (number.empty() ? "A made Knob" : number) + (made.empty() ? "" : ", made " + made);
  return is;
}

// The record a knob writes for one it has cloned itself onto: its own line, said to be cloned.
inline std::string clone_record(std::string_view parent_line, std::string_view child_mac) {
  return std::string(provenance::clone) + std::string(child_mac) + ":" + std::string(parent_line);
}

}  // namespace engine
