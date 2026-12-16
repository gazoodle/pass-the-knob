// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the table does with the words phones send it: names checked and compared, and the
// numbers in a marshal's command read.

#pragma once

#include <algorithm>
#include <cctype>
#include <charconv>
#include <string_view>

namespace engine::words {

// A browser closes a connection that is sent text which isn't UTF-8, so a name that isn't
// would shut every phone out when it was told to them.
inline bool utf8(std::string_view text) {
  for (size_t at = 0; at < text.size();) {
    const unsigned char lead = text[at];
    const int more = lead < 0x80 ? 0 : (lead & 0xE0) == 0xC0 ? 1 : (lead & 0xF0) == 0xE0 ? 2 : (lead & 0xF8) == 0xF0 ? 3 : -1;
    if (more < 0 || at + more >= text.size()) return false;
    for (int byte = 1; byte <= more; ++byte)
      if ((static_cast<unsigned char>(text[at + byte]) & 0xC0) != 0x80) return false;
    at += more + 1;
  }
  return true;
}

// How many characters are in text that utf8() has passed: a name's length as its owner counts
// it, where an accented letter or an emoji is one.
inline size_t letters(std::string_view text) {
  size_t count = 0;
  for (const unsigned char byte : text) count += (byte & 0xC0) != 0x80;
  return count;
}

// Up to two numbers with a space between. One that isn't there is left as it was.
inline void numbers(std::string_view text, int &first, int &second) {
  const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), first);
  if (error == std::errc() && end != text.data() + text.size()) std::from_chars(end + 1, text.data() + text.size(), second);
}

// The number a text starts with, or `otherwise`.
inline int number(std::string_view text, int otherwise) {
  std::from_chars(text.data(), text.data() + text.size(), otherwise);
  return otherwise;
}

inline std::string_view trimmed(std::string_view name) {
  name = name.substr(std::min(name.find_first_not_of(' '), name.size()));
  return name.substr(0, name.find_last_not_of(' ') + 1);
}

inline bool same(std::string_view one, std::string_view other) {
  return std::equal(one.begin(), one.end(), other.begin(), other.end(), [](unsigned char a, unsigned char b) {
    return std::tolower(a) == std::tolower(b);
  });
}

}  // namespace engine::words
