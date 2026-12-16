// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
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

// An index as tools/index-pack writes one, in front of the files it is told of.
std::vector<uint8_t> indexed(const std::string &index, const std::vector<uint8_t> &rest) {
  std::vector<uint8_t> tar;
  add_to_pack(tar, "index", bytes_of(index));
  tar.insert(tar.end(), rest.begin(), rest.end());
  return tar;
}

void an_index_saves_reading_every_header() {
  const std::vector<uint8_t> rest = make_pack({{"game.wasm", bytes_of(std::string(3000, 'w'))}, {"title", bytes_of("A game\n")}});
  const size_t end = rest.size() - 1024;
  const std::string index = "end " + std::to_string(end) + "\n512 3000 game.wasm\n4096 7 title\n";
  const std::vector<uint8_t> tar = indexed(index, rest);

  // Three reads: the first header, the index and the archive's end.
  Pack pack;
  int reads = 0;
  const Pack::Reader read = reader(tar);
  assert(pack.open([&](uint64_t offset, size_t size, uint8_t *into) { return ++reads, read(offset, size, into); }));
  assert(reads == 3);
  const Pack::File *title = pack.find("title");
  assert(title && title->size == 7 && std::memcmp(&tar[title->offset], "A game\n", 7) == 0);
  const Pack::File *game = pack.find("game.wasm");
  assert(game && game->size == 3000 && tar[game->offset] == 'w' && tar[game->offset + 2999] == 'w');

  // A pack cut short has no end where its index says, and holds nothing.
  std::vector<uint8_t> cut = tar;
  cut.resize(cut.size() - 1024);
  assert(!pack.open(reader(cut)) && pack.empty());

  // A wrong index is not believed: the files are found the long way, the index among them.
  const std::vector<uint8_t> wrong = indexed("end " + std::to_string(end) + "\n512 999999 game.wasm\n", rest);
  assert(pack.open(reader(wrong)) && pack.find("game.wasm")->size == 3000 && pack.find("index"));
}

int main() {
  files_are_found_where_they_lie();
  an_index_saves_reading_every_header();
  a_broken_pack_holds_nothing();
}
