// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Answers people type, compared as a person would compare them: "The Beatles" and "beatles"
// are the same, and "Micheal" is one slip from "Michael". It came out of Pub Quiz when Starts
// With… needed it too (owner, 2026-12-29). It uses nothing of the engine, so a game's rules
// can include it and still be tested on a computer.
#pragma once
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace knob {

// An answer as it is compared: its letters and digits alone, in small letters with no
// accents, without a leading "the", "a" or "an" or any "and". So "The Beatles" is "beatles"
// and "Gavin & Stacey" is "gavinstacey", as "gavin and stacey" is. Text is UTF-8. Letters
// beyond those are kept as they are.
inline std::string plain(std::string_view words) {
  // Latin-1's accented letters, U+00C0 to U+00FF, as the letters they are accents on, and
  // Latin Extended-A's, U+0100 to U+017F, which the dial's fonts have too.
  static constexpr char folded[] = "aaaaaaaceeeeiiiidnooooo*ouuuuytsaaaaaaaceeeeiiiidnooooo*ouuuuyty";
  static constexpr char extended[] =
      "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiii**jjkkklllllll"
      "lllnnnnnnnnnoooooooorrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
  static_assert(sizeof extended == 129);
  std::vector<std::string> found(1);
  for (size_t at = 0; at < words.size(); ++at) {
    const auto byte = static_cast<unsigned char>(words[at]);
    const auto next = static_cast<unsigned char>(at + 1 < words.size() ? words[at + 1] : 0);
    char letter = 0;
    if (byte >= 'A' && byte <= 'Z') letter = static_cast<char>(byte - 'A' + 'a');
    else if ((byte >= 'a' && byte <= 'z') || (byte >= '0' && byte <= '9')) letter = static_cast<char>(byte);
    else if (byte == 0xC3 && next >= 0x80 && next <= 0xBF) letter = folded[next - 0x80], ++at;
    else if ((byte == 0xC4 || byte == 0xC5) && next >= 0x80 && next <= 0xBF) letter = extended[(byte - 0xC4) * 64 + next - 0x80], ++at;
    else if (byte == 0xE2 && next == 0x80) at += 2;  // A curly quote or a dash, which a phone types by itself.
    else if (byte >= 0x80) letter = static_cast<char>(byte);

    if (letter && letter != '*') found.back() += letter;
    else if (byte < 0x80 && byte != '\'' && !found.back().empty()) found.emplace_back();
  }
  if (found.back().empty()) found.pop_back();

  std::string all;
  for (size_t word = 0; word < found.size(); ++word) {
    const bool article = word == 0 && found.size() > 1 && (found[0] == "the" || found[0] == "a" || found[0] == "an");
    if (!article && found[word] != "and") all += found[word];
  }
  return all;
}

// One slip of the thumb apart: a letter wrong, missing or extra, or two neighbours swapped,
// which is all that is left between the two once what they begin and end with alike is set
// aside. Not for a short answer or one with a digit in it, where a letter is the difference
// between Iran and Iraq, or 1966 and 1976.
inline bool slip(std::string_view one, std::string_view other) {
  const auto digit = [](char letter) { return letter >= '0' && letter <= '9'; };
  if (one.size() < 5 || other.size() < 5) return false;
  if (std::any_of(one.begin(), one.end(), digit) || std::any_of(other.begin(), other.end(), digit)) return false;

  while (!one.empty() && !other.empty() && one.front() == other.front()) one.remove_prefix(1), other.remove_prefix(1);
  while (!one.empty() && !other.empty() && one.back() == other.back()) one.remove_suffix(1), other.remove_suffix(1);
  if (one.size() + other.size() == 1 || (one.size() == 1 && other.size() == 1)) return true;
  return one.size() == 2 && other.size() == 2 && one[0] == other[1] && one[1] == other[0];
}

}  // namespace knob
