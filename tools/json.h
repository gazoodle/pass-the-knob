// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What tools/monkey checks every message to a phone with: that it is JSON and UTF-8, and what
// it says for a key. Not a JSON library: only what the monkey needs, with no escapes in a
// string read with string_at().
#pragma once
#include <cctype>
#include <optional>
#include <string>
#include <string_view>

inline bool among(std::string_view chars, char c) { return c != '\0' && chars.find(c) != std::string_view::npos; }

// Whether text is one JSON value and nothing more: every page JSON.parse()s what it is told.
struct Json {
  std::string_view s;
  size_t i = 0;
  bool more() const { return i < s.size(); }
  void space() {
    while (more() && among(" \t\r\n", s[i])) ++i;
  }
  bool word(std::string_view w) { return s.substr(i, w.size()) == w ? (i += w.size(), true) : false; }
  bool string() {
    if (!more() || s[i] != '"') return false;
    for (++i; more(); ++i) {
      const unsigned char c = s[i];
      if (c == '"') return ++i, true;
      if (c < 0x20) return false;
      if (c != '\\') continue;
      if (++i == s.size()) return false;
      if (s[i] == 'u') {
        for (int k = 0; k < 4; ++k)
          if (++i == s.size() || !std::isxdigit(static_cast<unsigned char>(s[i]))) return false;
      } else if (!among("\"\\/bfnrt", s[i])) {
        return false;
      }
    }
    return false;
  }
  bool number() {
    const size_t from = i;
    while (more() && (std::isdigit(static_cast<unsigned char>(s[i])) || among("-+.eE", s[i]))) ++i;
    return i > from && std::isdigit(static_cast<unsigned char>(s[i - 1]));
  }
  bool value() {
    space();
    if (!more()) return false;
    if (s[i] != '{' && s[i] != '[') {
      const bool ok = s[i] == '"' ? string() : word("true") || word("false") || word("null") || number();
      return space(), ok;
    }
    const char close = s[i] == '{' ? '}' : ']';
    ++i, space();
    if (more() && s[i] == close) return ++i, space(), true;
    for (;;) {
      if (close == '}' && !(space(), string() && (space(), more() && s[i++] == ':'))) return false;
      if (!value()) return false;
      if (more() && s[i] == ',') { ++i; continue; }
      if (more() && s[i] == close) return ++i, space(), true;
      return false;
    }
  }
  static bool valid(std::string_view text) {
    Json json{text};
    return json.value() && json.i == text.size();
  }
};

// Whether text is UTF-8, which a browser closes a WebSocket over if it isn't.
inline bool utf8(std::string_view text) {
  for (size_t i = 0; i < text.size();) {
    const unsigned char c = text[i];
    const int more = c < 0x80 ? 0 : (c >> 5) == 6 ? 1 : (c >> 4) == 14 ? 2 : (c >> 3) == 30 ? 3 : -1;
    if (more < 0 || text.size() - i <= static_cast<size_t>(more)) return false;
    for (int k = 1; k <= more; ++k)
      if ((static_cast<unsigned char>(text[i + k]) >> 6) != 2) return false;
    i += more + 1;
  }
  return true;
}

// The number or the string after `"key":` in a message, if it has one.
inline std::optional<int> number_at(std::string_view text, std::string_view key) {
  const size_t at = text.find("\"" + std::string(key) + "\":");
  if (at == std::string_view::npos) return std::nullopt;
  return std::atoi(std::string(text.substr(at + key.size() + 3, 12)).c_str());
}
inline std::string string_at(std::string_view text, std::string_view key) {
  const size_t at = text.find("\"" + std::string(key) + "\":\"");
  if (at == std::string_view::npos) return "";
  const size_t from = at + key.size() + 4;
  return std::string(text.substr(from, text.find('"', from) - from));
}
