// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#pragma once
#include <cstdio>
#include <string>
#include <string_view>

namespace engine {

// Text as a JSON string, quotes and all, for Console::tell().
inline std::string quoted(std::string_view text) {
  std::string out = "\"";
  for (const char character : text) {
    if (character == '"' || character == '\\') {
      out += '\\';
      out += character;
    } else if (static_cast<unsigned char>(character) < 0x20) {
      char code[8];
      std::snprintf(code, sizeof code, "\\u%04x", character);
      out += code;
    } else {
      out += character;
    }
  }
  return out + "\"";
}

}  // namespace engine
