// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The pictures people take of themselves for their seats: selfies. table.h says who may send
// one and tells the pages whose is whose. This file keeps them on the card.
//
// A phone makes a small square JPEG (web/table.js) and says it as base64. The engine never
// decodes the picture, because only browsers show it: it is kept as it came, and the board
// serves it to the pages (board.h, faces_folder). A picture's file is named by a hash of its
// bytes. So a seat that moves down when another is taken away keeps its picture with nothing
// renamed, and a browser may keep a picture for good, since a new one has a new name.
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

// Keeps a picture, said as base64, and returns its file's name in faces_folder. Nothing, with
// the reason logged, for one that is not a JPEG, is too long, or couldn't be written.
inline std::string keep(Board &board, std::string_view base64) {
  // Too long is turned away before it is decoded, so a phone can't make the knob do the work.
  const std::string bytes = base64.size() > longest * 4 / 3 + 4 ? "" : decoded(base64);
  if (bytes.size() < 4 || bytes.size() > longest || bytes.compare(0, 3, "\xFF\xD8\xFF") != 0) {
    board.log("A selfie was not kept: it is not a JPEG of " + std::to_string(longest / 1024) + " KB or less");
    return "";
  }

  uint32_t hash = 2166136261u;  // FNV-1a.
  for (const unsigned char byte : bytes) hash = (hash ^ byte) * 16777619u;
  char name[16];
  std::snprintf(name, sizeof name, "%08x.jpg", static_cast<unsigned>(hash));

  if (!board.write(path(name), bytes)) {
    board.log("A selfie was not kept: the card couldn't be written to");
    return "";
  }
  return name;
}

inline void forget(Board &board, std::string_view name) {
  if (!board.write(path(name), "")) board.log("A selfie couldn't be removed from the card: " + std::string(name));
}

// Removes every picture: the table has emptied, or the knob has started and has no table.
inline void clear(Board &board) {
  for (const std::string &name : board.list(faces_folder)) forget(board, name);
}

}  // namespace engine::faces
