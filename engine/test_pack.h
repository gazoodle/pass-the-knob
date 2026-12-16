// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// For tests and the tools that stand in for a knob: makes a pack (pack.h) from files, as
// tools/pack does with tar, and reads a file from this computer.
#pragma once
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace engine {

inline std::vector<uint8_t> bytes_of(const std::string &text) { return std::vector<uint8_t>(text.begin(), text.end()); }

// One file as tar's ustar form holds it: a header, then its bytes padded to a whole block.
// A name longer than the header's first field is split at a '/', as tar splits it.
inline void add_to_pack(std::vector<uint8_t> &tar, std::string name, const std::vector<uint8_t> &bytes, char type = '0') {
  std::string folder;
  if (name.size() > 100) {
    const size_t cut = name.rfind('/', 100);
    folder = name.substr(0, cut);
    name = name.substr(cut + 1);
  }
  std::vector<uint8_t> header(512, 0);
  std::copy(name.begin(), name.end(), header.begin());
  std::snprintf(reinterpret_cast<char *>(&header[124]), 12, "%011zo", bytes.size());
  header[156] = static_cast<uint8_t>(type);
  std::copy_n("ustar", 5, header.begin() + 257);
  std::copy(folder.begin(), folder.end(), header.begin() + 345);
  tar.insert(tar.end(), header.begin(), header.end());
  tar.insert(tar.end(), bytes.begin(), bytes.end());
  tar.resize((tar.size() + 511) / 512 * 512, 0);
}

inline std::vector<uint8_t> make_pack(const std::map<std::string, std::vector<uint8_t>> &files) {
  std::vector<uint8_t> tar;
  for (const auto &[name, bytes] : files) add_to_pack(tar, name, bytes);
  tar.resize(tar.size() + 1024, 0);  // The empty blocks that end an archive.
  return tar;
}

// Empty if the file can't be read.
inline std::vector<uint8_t> file_bytes(const std::string &path) {
  std::vector<uint8_t> bytes;
  if (std::FILE *file = std::fopen(path.c_str(), "rb")) {
    uint8_t chunk[4096];
    for (size_t got; (got = std::fread(chunk, 1, sizeof chunk, file)) > 0;) bytes.insert(bytes.end(), chunk, chunk + got);
    std::fclose(file);
  }
  return bytes;
}

}  // namespace engine
