// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The game's words fitted to the dial. The game breaks its lines for a terminal 70 columns
// wide and leaves a blank line between one thing it says and the next, so a single line end
// is only a space here and a blank line is the end of a paragraph.
#pragma once

#include <cctype>
#include <string>
#include <string_view>
#include <vector>

#include "knob.h"

namespace cave {

// Lines no wider than `width` pixels in this font. An empty line stands between paragraphs.
inline std::vector<std::string> wrap(std::string_view words, knob::Font font, int width) {
  std::vector<std::string> lines;
  std::string line, word;
  int line_ends = 0;  // In the space before the word being read.

  for (size_t i = 0; i <= words.size(); ++i) {
    const char ch = i == words.size() ? ' ' : words[i];
    if (!std::isspace(static_cast<unsigned char>(ch))) {
      if (word.empty() && line_ends >= 2 && (!line.empty() || !lines.empty())) {
        if (!line.empty()) lines.push_back(line);
        lines.emplace_back();
        line.clear();
      }
      word.push_back(ch);
      continue;
    }

    if (word.empty()) {
      line_ends += ch == '\n';
      continue;
    }
    const auto longer = line.empty() ? word : line + ' ' + word;
    if (!line.empty() && knob::text_width(font, longer) > width) {
      lines.push_back(line);
      line = word;
    } else {
      line = longer;
    }
    word.clear();
    line_ends = ch == '\n';
  }

  if (!line.empty()) lines.push_back(line);
  return lines;
}

// The first `count` lines with words on them. Where there is more to read the last ends
// "...", after a whole word.
inline std::vector<std::string> excerpt(const std::vector<std::string> &lines, size_t count, knob::Font font, int width) {
  std::vector<std::string> shown;
  size_t worded = 0;
  for (const auto &line : lines) {
    if (line.empty()) continue;
    if (++worded <= count) shown.push_back(line);
  }
  if (worded <= count || shown.empty()) return shown;

  auto &last = shown.back();
  while (knob::text_width(font, last + "...") > width && last.find(' ') != std::string::npos) {
    last.erase(last.find_last_of(' '));
  }
  // A sentence's own full stop would make four dots of it.
  while (!last.empty() && last.back() == '.') last.pop_back();
  last += "...";
  return shown;
}

inline std::string capitalised(std::string_view words) {
  std::string text(words);
  if (!text.empty()) text[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(text[0])));
  return text;
}

}  // namespace cave
