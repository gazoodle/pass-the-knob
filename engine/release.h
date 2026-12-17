// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A release, as a knob reads it: what is in it, and which of that is newer than what the knob
// has. A release is a folder of files at an address, and one of them, `release`, lists the
// rest, a line for each part of the system:
//
//   os 2026.12.2 knob-os.bin
//   esp32 2026.12.1 knob-esp32.bin
//   console 2026.12.2 console.pack
//   yule 2026.12.1 yule.pack
//
// The part, its version, its file, which is beside the list, and the file's size in bytes, by
// which a knob says how far a fetch has got. A list may leave the sizes out. `os` is Knob OS with the engine
// in it, `esp32` the second chip's firmware, `console` the console's pages, and any other
// part a game, by its pack's name. A line that isn't three or four words is passed over. tools/release writes it, and tools/version says what a version is.
//
// Portable, so that what a knob decides to fetch is tested on a computer. A board does the
// fetching (os/main/update.cpp).
#pragma once
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace engine::release {

inline constexpr char list_name[] = "release";
inline constexpr size_t longest_list = 8 * 1024;  // Far more than a list of every game needs.

struct Part {
  std::string name, version, file;
  size_t size = 0;  // The file's, in bytes, or 0 where the list doesn't say.
};

// A version as numbers that sort: the year, the month, the release, and the build, where a
// release comes after every build towards it. All zero for what isn't a version, such as the
// nothing a pack with no version has, which so sorts before every real one.
inline std::array<long, 4> ordered(std::string_view version) {
  const std::string text(version);
  long year = 0, month = 0, release = 0, build = 0;
  int read = 0;
  if (std::sscanf(text.c_str(), "%4ld.%2ld.%4ld%n", &year, &month, &release, &read) != 3 || year < 0 || month < 0 || release < 0) return {};

  const char *rest = text.c_str() + read;
  if (*rest == 0) return {year, month, release, 1000000};  // A release.
  int more = 0;
  if (std::sscanf(rest, "-b%6ld%n", &build, &more) != 1 || build < 0 || rest[more] != 0) return {};
  return {year, month, release, build};
}

inline bool newer(std::string_view one, std::string_view than) { return ordered(one) > ordered(than); }

// Whether a knob that leaves the house may fetch from an address. Over https, always. Over
// plain http only from a 10.x address, which is a home network's and where the owner's
// stand-in for GitHub is (owner, 2026-12-17). The host must be the four numbers themselves,
// so that neither 10.example.com nor a name after an '@' is taken for one.
inline bool trusted(std::string_view address) {
  if (address.substr(0, 8) == "https://") return true;
  if (address.substr(0, 10) != "http://10." || address.find('@') != std::string_view::npos) return false;
  const std::string_view host = address.substr(7, address.find_first_of(":/", 7) - 7);
  return host.find_first_not_of("0123456789.") == std::string_view::npos;
}

// The parts a list names, in its order.
inline std::vector<Part> listed(std::string_view list) {
  std::vector<Part> parts;
  while (!list.empty()) {
    const std::string_view line = list.substr(0, list.find('\n'));
    list.remove_prefix(std::min(line.size() + 1, list.size()));

    std::vector<std::string> words;
    for (size_t at = 0; at < line.size();) {
      const size_t from = line.find_first_not_of(" \r\t", at);
      if (from == std::string_view::npos) break;
      at = std::min(line.find_first_of(" \r\t", from), line.size());
      words.emplace_back(line.substr(from, at - from));
    }
    if (words.size() == 3 || words.size() == 4)
      parts.push_back({words[0], words[1], words[2], words.size() == 4 ? static_cast<size_t>(std::strtoull(words[3].c_str(), nullptr, 10)) : 0});
  }
  return parts;
}

// Which of a list's parts the knob should fetch: those newer than what it has, and games it
// has not got at all. `has` is each part the knob has and its version. Nothing is ever
// replaced by something older or the same, and what the list doesn't name is left alone.
inline std::vector<Part> wanted(const std::vector<Part> &parts, const std::map<std::string, std::string> &has) {
  std::vector<Part> fetch;
  for (const Part &part : parts) {
    const auto mine = has.find(part.name);
    if (ordered(part.version) != std::array<long, 4>{} && newer(part.version, mine == has.end() ? "" : mine->second)) fetch.push_back(part);
  }
  return fetch;
}

// The release these parts make: the newest of their versions, since a part's version is the
// release it last changed in. Nothing if there are none.
inline std::string version(const std::vector<Part> &fetch) {
  std::string newest;
  for (const Part &part : fetch)
    if (newer(part.version, newest)) newest = part.version;
  return newest;
}

// What is new, in words for the knob's screen and the About page: "Knob OS, the second chip,
// the knob's pages and 3 games". Nothing if nothing is.
inline std::string news(const std::vector<Part> &fetch) {
  std::vector<std::string> things;
  int games = 0;
  for (const Part &part : fetch) {
    if (part.name == "os") things.push_back("Knob OS");
    else if (part.name == "esp32") things.push_back("the second chip");
    else if (part.name == "console") things.push_back("the knob's pages");
    else ++games;
  }
  if (games > 0) things.push_back(std::to_string(games) + (games == 1 ? " game" : " games"));

  std::string words;
  for (size_t thing = 0; thing < things.size(); ++thing)
    words += (thing == 0 ? "" : thing + 1 == things.size() ? " and " : ", ") + things[thing];
  return words;
}

}  // namespace engine::release
