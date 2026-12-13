// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Reading packs (pack.h). The pack is made here byte by byte, as tar writes one. Prints nothing
// and exits 0 when it passes. Run it with tools/test.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <vector>
#include "pack.h"
#include "test_pack.h"

using namespace engine;

namespace {

Pack::Reader reader(const std::vector<uint8_t> &tar) {
  return [&tar](uint64_t offset, size_t size, uint8_t *into) {
    if (offset + size > tar.size()) return false;
    std::copy_n(tar.begin() + offset, size, into);
    return true;
  };
}

std::string text_of(const std::vector<uint8_t> &tar, const Pack::File &file) {
  return std::string(tar.begin() + file.offset, tar.begin() + file.offset + file.size);
}

void files_are_found_where_they_lie() {
  std::vector<uint8_t> tar;
  const std::string deep = "web/" + std::string(95, 'd') + "/assets/index.js";  // Too long for one field of the header.
  add_to_pack(tar, "./title", bytes_of("Would I Lie to Yule?\n"));
  add_to_pack(tar, "web/", {}, '5');                                    // A folder.
  add_to_pack(tar, "web/index.html.gz", bytes_of(std::string(700, 'x')));  // Longer than a block.
  add_to_pack(tar, deep, bytes_of("js"));
  add_to_pack(tar, "empty", {});
  tar.resize(tar.size() + 1024, 0);

  Pack pack;
  assert(pack.open(reader(tar)) && !pack.empty());
  assert(text_of(tar, *pack.find("title")) == "Would I Lie to Yule?\n");
  assert(text_of(tar, *pack.find("web/index.html.gz")) == std::string(700, 'x'));
  assert(text_of(tar, *pack.find(deep)) == "js");
  assert(pack.find("empty")->size == 0);
  assert(pack.find("web/") == nullptr && pack.find("web") == nullptr && pack.find("nothing") == nullptr);
}

void a_broken_pack_holds_nothing() {
  Pack pack;

  // Not a tar archive at all.
  const std::vector<uint8_t> noise(2048, 'n');
  assert(!pack.open(reader(noise)) && pack.empty());

  // Cut short, as a fetch that broke off would leave it.
  std::vector<uint8_t> tar;
  add_to_pack(tar, "title", bytes_of("A game\n"));
  add_to_pack(tar, "game.wasm", bytes_of(std::string(3000, 'w')));
  tar.resize(tar.size() - 1024);
  assert(!pack.open(reader(tar)) && pack.find("title") == nullptr);

  // Nothing there to read.
  assert(!pack.open(reader({})) && pack.empty());
}

}  // namespace

int main() {
  files_are_found_where_they_lie();
  a_broken_pack_holds_nothing();
}
