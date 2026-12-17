// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What a knob makes of a release's list (release.h).
#include "release.h"

#include <cassert>

using namespace engine::release;

namespace {

void versions_sort_as_releases_do() {
  assert(newer("2026.12.2", "2026.12.1") && newer("2027.1.1", "2026.12.9") && newer("2026.12.10", "2026.12.9"));
  // A build comes before the release it is on the way to, and after the release before.
  assert(newer("2026.12.2-b1", "2026.12.1") && newer("2026.12.2", "2026.12.2-b40") && newer("2026.12.2-b10", "2026.12.2-b9"));
  assert(!newer("2026.12.1", "2026.12.1") && !newer("2026.12.1-b3", "2026.12.1-b3"));
  // Anything real is newer than what isn't a version: a pack with none, or the numbers of old.
  assert(newer("2026.12.1-b1", "") && newer("2026.12.1-b1", "0.29.2") == true);
  for (const char *wrong : {"", "2026.12", "2026.12.1-b", "2026.12.1b3", "v2026.12.1", "2026.12.1 ", "2026.-12.1", "2026.12.1-b3x"})
    assert(!newer(wrong, ""));
}

void a_list_is_a_line_for_each_part() {
  const std::vector<Part> parts = listed("os 2026.12.2 knob-os.bin\r\n\n# a line that says more\nyule  2026.12.1\tyule.pack\nhalf a\n");
  assert(parts.size() == 2 && parts[0].name == "os" && parts[0].version == "2026.12.2" && parts[0].file == "knob-os.bin");
  assert(parts[1].name == "yule" && parts[1].version == "2026.12.1" && parts[1].file == "yule.pack");
  assert(listed("").empty() && listed("<html>Not Found</html>").empty());

  // A fourth word is the file's size, and the release is the newest version in it.
  const std::vector<Part> sized = listed("os 2026.12.2-b3 knob-os.bin 3321456\nyule 2026.12.2 yule.pack\n");
  assert(sized.size() == 2 && sized[0].size == 3321456 && sized[1].size == 0);
  assert(version(sized) == "2026.12.2" && version({}).empty());
}

void only_what_is_newer_or_missing_is_fetched() {
  const std::vector<Part> parts = listed("os 2026.12.2 knob-os.bin\nesp32 2026.12.1 knob-esp32.bin\nconsole 2026.12.2 console.pack\n"
                                         "yule 2026.12.2-b3 yule.pack\ntrivia 2026.12.2 trivia.pack\nbad nonsense bad.pack\n");
  // The knob's own build is ahead of the list's Yule, has no Trivia, and has a game the list hasn't.
  const std::vector<Part> fetch =
      wanted(parts, {{"os", "2026.12.1"}, {"esp32", "2026.12.1"}, {"console", ""}, {"yule", "2026.12.2-b4"}, {"private", "2026.12.1"}});
  assert(fetch.size() == 3 && fetch[0].name == "os" && fetch[1].name == "console" && fetch[2].name == "trivia");
  assert(news(fetch) == "Knob OS, the knob's pages and 1 game");

  assert(wanted(parts, {{"os", "2026.12.2"}, {"esp32", "2026.12.1"}, {"console", "2026.12.2"}, {"yule", "2026.12.2"}, {"trivia", "2026.12.2"}}).empty());
  assert(news({}).empty() && news({{"esp32", "", ""}}) == "the second chip");
  assert(news({{"a", "", ""}, {"b", "", ""}}) == "2 games" && news({{"os", "", ""}, {"a", "", ""}}) == "Knob OS and 1 game");
}

void plain_http_is_fetched_only_from_a_10_address() {
  assert(trusted("https://github.com/someone/something/releases/latest/download"));
  assert(trusted("http://10.1.2.3:8000") && trusted("http://10.1.2.3/knob-os.bin") && trusted("http://10.1.2.3"));

  assert(!trusted("http://192.168.4.2:8000") && !trusted("http://110.1.2.3") && !trusted("http://example.com/10.1.2.3"));
  // Names made to look like one.
  assert(!trusted("http://10.example.com") && !trusted("http://10.1.2.3.example.com/") && !trusted("http://10.1.2.3:x@example.com/"));
  assert(!trusted("") && !trusted("ftp://10.1.2.3"));
}

}  // namespace

int main() {
  plain_http_is_fetched_only_from_a_10_address();
  versions_sort_as_releases_do();
  a_list_is_a_line_for_each_part();
  only_what_is_newer_or_missing_is_fetched();
}
