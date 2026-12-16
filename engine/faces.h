// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The pictures people take of themselves for their seats: selfies. table.h says who may send
// one and tells the pages whose is whose. This file keeps them on the card.
//
// A phone makes a small square JPEG (web/table.js) and says it as base64. The engine never
// decodes the picture, because only browsers show it: it is kept as it came, and the board
// serves it to the pages (board.h, faces_folder). A picture's file is named by a hash of its
// bytes. So a seat that moves down when another is taken away keeps its picture with nothing
// renamed, and a browser may keep a picture for good, since a new one has a new name.
//
// A phone may send a larger square with it, for the big screen's lobby (owner, 2026-12-15).
// The phone makes both, because it has the power to and the knob hasn't. The larger is kept
// beside the small one, under the small one's name with "big-" before it, so nothing else
// need know whether a seat has one: a page asks, and shows the small one if it hasn't.
#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include "board.h"

namespace engine::faces {

// The most bytes a picture may be. A square of 256 pixels is 10 to 15 KB as a JPEG.
inline constexpr size_t longest = 24 * 1024;
// And the larger one. A square of 512 pixels is 30 to 60 KB.
inline constexpr size_t longest_large = 64 * 1024;
// A phone says both in one message, with a few words before them.
static_assert((longest + longest_large) * 4 / 3 + 64 <= longest_said, "A selfie and its larger one must fit in what a phone may say");

// The larger picture's name, from its selfie's.
inline std::string large(std::string_view name) { return "big-" + std::string(name); }

inline std::string path(std::string_view name) { return std::string(faces_folder) + "/" + std::string(name); }

// What base64 stands for, or nothing if it isn't base64. Padding at the end is allowed.
inline std::string decoded(std::string_view text) {
  static constexpr std::array<int8_t, 256> values = [] {
    std::array<int8_t, 256> made{};
    for (auto &value : made) value = -1;
    const std::string_view letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    for (size_t at = 0; at < letters.size(); ++at) made[static_cast<unsigned char>(letters[at])] = static_cast<int8_t>(at);
    return made;
  }();
  while (!text.empty() && text.back() == '=') text.remove_suffix(1);

  std::string bytes;
  bytes.reserve(text.size() * 3 / 4);
  uint32_t bits = 0;
  int held = 0;
  for (const unsigned char letter : text) {
    if (values[letter] < 0) return "";
    bits = bits << 6 | static_cast<uint32_t>(values[letter]);
    if ((held += 6) >= 8) bytes += static_cast<char>(bits >> (held -= 8) & 0xFF);
  }
  return bytes;
}

// The JPEG that base64 stands for. Nothing, with the reason logged, for one that is not a
// JPEG or is longer than `most`.
inline std::string jpeg(Board &board, std::string_view base64, size_t most) {
  // Too long is turned away before it is decoded, so a phone can't make the knob do the work.
  std::string bytes = base64.size() > most * 4 / 3 + 4 ? "" : decoded(base64);
  if (bytes.size() < 4 || bytes.size() > most || bytes.compare(0, 3, "\xFF\xD8\xFF") != 0) {
    board.log("A selfie was not kept: it is not a JPEG of " + std::to_string(most / 1024) + " KB or less");
    return "";
  }
  return bytes;
}

// A sum of some bytes, FNV-1a: a picture's name, and what tells one reading of a file from
// another (engine.h).
inline uint32_t sum(std::string_view bytes) {
  uint32_t hash = 2166136261u;
  for (const unsigned char byte : bytes) hash = (hash ^ byte) * 16777619u;
  return hash;
}

// Keeps a picture, said as base64, and returns its file's name in faces_folder. Nothing, with
// the reason logged, for one that is not a JPEG, is too long, or couldn't be written.
inline std::string keep(Board &board, std::string_view base64) {
  const std::string bytes = jpeg(board, base64, longest);
  if (bytes.empty()) return "";

  char name[16];
  std::snprintf(name, sizeof name, "%08x.jpg", static_cast<unsigned>(sum(bytes)));

  if (!board.write(path(name), bytes)) {
    board.log("A selfie was not kept: the card couldn't be written to");
    return "";
  }
  return name;
}

// Keeps the larger picture of the selfie with this name. One that can't be kept is logged and
// done without: the selfie stands, and a big screen shows that.
inline void keep_large(Board &board, std::string_view name, std::string_view base64) {
  const std::string bytes = jpeg(board, base64, longest_large);
  if (!bytes.empty() && !board.write(path(large(name)), bytes)) board.log("A selfie's larger picture was not kept: the card couldn't be written to");
}

// Removes a selfie, and its larger picture if it has one.
inline void forget(Board &board, std::string_view name) {
  if (!board.write(path(name), "") || !board.write(path(large(name)), "")) board.log("A selfie couldn't be removed from the card: " + std::string(name));
}

// Removes every picture: the table has emptied, or the knob has started and has no table.
inline void clear(Board &board) {
  for (const std::string &name : board.list(faces_folder)) forget(board, name);
}

}  // namespace engine::faces
