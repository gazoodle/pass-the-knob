// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Starts With…'s answers as game.h keeps and compares them: tidied, reduced to their letters
// and figures, and checked against the letter for a hint. It is part of game.h, included after
// the numbers to tune, of which it uses longest_answer.
#pragma once

inline char lower(char letter) { return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter + 32) : letter; }

// An answer as it is kept: without the spaces round it, and no longer than longest_answer.
inline std::string tidy(std::string_view text) {
  const size_t first = text.find_first_not_of(' ');
  if (first == std::string_view::npos) return {};
  text = text.substr(first, text.find_last_not_of(' ') - first + 1);

  // Cut at the start of a character, not in the middle of one.
  size_t size = std::min(text.size(), longest_answer);
  while (size < text.size() && size > 0 && (static_cast<unsigned char>(text[size]) & 0xC0) == 0x80) --size;
  return std::string(text.substr(0, size));
}

// What two answers are compared by: their letters and figures, with capitals, spaces and
// punctuation ignored. Anything nearer than that ("Tom" and "Thomas") is for the table.
inline std::string plain(std::string_view text) {
  std::string out;
  for (const char letter : text) {
    const char small = lower(letter);
    if ((small >= 'a' && small <= 'z') || (small >= '0' && small <= '9') || static_cast<unsigned char>(small) >= 0x80) out += small;
  }
  return out;
}

// Whether an answer starts with the letter, with or without "a", "an" or "the" before it: "A
// Christmas Carol" starts with A and with C. Only the hint uses this. The table decides.
inline bool starts_with(std::string_view answer, char letter) {
  const auto first_is = [&](std::string_view text) { return !text.empty() && lower(text.front()) == lower(letter); };
  if (first_is(answer)) return true;

  for (const std::string_view article : {"a ", "an ", "the "}) {
    if (answer.size() <= article.size()) continue;
    if (std::equal(article.begin(), article.end(), answer.begin(), [](char one, char other) { return one == lower(other); }))
      return first_is(answer.substr(answer.find_first_not_of(' ', article.size())));
  }
  return false;
}
