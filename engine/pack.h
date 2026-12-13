// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A pack: everything one game needs, in one file on the card, so it is fetched, replaced and
// removed as one thing. storage/README.md says what goes in it. The file is a tar archive in
// the old "ustar" form, which holds each file's bytes as they are, one after another, each
// behind a 512 byte header. So nothing is unpacked: a file in a pack is read from where it lies.
//
// The engine reads packs through the board, and Knob OS reads them for the phones' pages, so
// this is written against a function that reads part of the pack and nothing else.
#pragma once
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <string_view>

namespace engine {

class Pack {
 public:
  struct File {
    uint64_t offset;  // Where its bytes start in the pack.
    size_t size;
  };

  // Reads `size` bytes of the pack from `offset` into `into`. False if it can't read them all.
  using Reader = std::function<bool(uint64_t offset, size_t size, uint8_t *into)>;

  // Finds every file in the pack. False, with no files, if it is not a whole tar archive.
  bool open(const Reader &read) {
    files_.clear();
    uint8_t header[block];
    for (uint64_t at = 0; read(at, block, header);) {
      if (header[0] == 0) return true;  // The archive ends with empty blocks.
      if (std::memcmp(header + 257, "ustar", 5) != 0) break;

      size_t size = 0;
      for (int digit = 124; digit < 135 && header[digit] >= '0' && header[digit] <= '7'; ++digit)
        size = size * 8 + (header[digit] - '0');
      at += block;

      // Only plain files. Folders, links and tar's own notes are passed over.
      const char type = static_cast<char>(header[156]);
      if (type == '0' || type == 0) {
        std::string name = text(header + 345, 155);  // The folder, when the name was too long for one field.
        if (!name.empty()) name += '/';
        name += text(header, 100);
        if (name.compare(0, 2, "./") == 0) name.erase(0, 2);
        files_[name] = {at, size};
      }
      // On to the next header, past the file's bytes in whole blocks. Nothing is subtracted
      // here: on the knob size_t is 32 bits, and a file of no length once took this 4 GB on.
      at += (static_cast<uint64_t>(size) + block - 1) / block * block;
    }
    // It ran out, or ran into something that isn't a header, before the empty blocks at its end.
    files_.clear();
    return false;
  }

  // The file with this name, or nullptr.
  const File *find(std::string_view name) const {
    const auto found = files_.find(name);
    return found == files_.end() ? nullptr : &found->second;
  }

  bool empty() const { return files_.empty(); }

 private:
  static constexpr size_t block = 512;

  static std::string text(const uint8_t *field, size_t longest) {
    const char *start = reinterpret_cast<const char *>(field);
    return std::string(start, strnlen(start, longest));
  }

  std::map<std::string, File, std::less<>> files_;
};

}  // namespace engine
