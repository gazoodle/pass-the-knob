// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The card's files as they are read and written whole: by a computer over the cable (cable.cpp)
// and by a knob cloning itself onto another (clone.cpp).
#pragma once

#include <dirent.h>
#include <fcntl.h>
#include <memory>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

#include "mbedtls/sha256.h"

namespace card_files {

// A file on the card, read and written without C's own buffer, which is 128 bytes here and
// would make every read of the card that small.
class File {
 public:
  File(const std::string &path, int flags) : fd_(path.empty() ? -1 : open(path.c_str(), flags, 0666)) {}
  ~File() { shut(); }
  File(const File &) = delete;
  File &operator=(const File &) = delete;
  explicit operator bool() const { return fd_ >= 0; }
  int fd() const { return fd_; }
  // Closes it early, for a file written: only then is it known to be whole on the card.
  bool shut() {
    const bool was = fd_ >= 0 && close(fd_) == 0;
    fd_ = -1;
    return was;
  }

 private:
  int fd_;
};

// Calls `each(full path, path on the card, size)` for every file under `folder`, and, with
// `folders`, `each(full path, "", -1)` for each folder after what is in it.
template <typename Each>
void walk(const std::string &folder, const std::string &under, bool folders, const Each &each) {
  const std::unique_ptr<DIR, int (*)(DIR *)> listing(opendir(folder.c_str()), closedir);
  for (const dirent *entry = listing ? readdir(listing.get()) : nullptr; entry; entry = readdir(listing.get())) {
    const std::string name = entry->d_name;
    if (name == "." || name == "..") continue;
    const std::string full = folder + "/" + name;
    struct stat about{};
    if (stat(full.c_str(), &about) != 0) continue;
    if (S_ISDIR(about.st_mode)) {
      walk(full, under + name + "/", folders, each);
      if (folders) each(full, std::string(), -1L);
    } else {
      each(full, under + name, static_cast<long>(about.st_size));
    }
  }
}

// A SHA-256 worked out as the bytes go by, said as hex.
class Hash {
 public:
  Hash() {
    mbedtls_sha256_init(&context_);
    mbedtls_sha256_starts(&context_, 0);
  }
  ~Hash() { mbedtls_sha256_free(&context_); }
  void add(const uint8_t *bytes, size_t size) { mbedtls_sha256_update(&context_, bytes, size); }
  std::string hex() {
    uint8_t hash[32];
    mbedtls_sha256_finish(&context_, hash);
    std::string said;
    for (const uint8_t byte : hash) {
      static constexpr char digits[] = "0123456789abcdef";
      said += digits[byte >> 4], said += digits[byte & 15];
    }
    return said;
  }

 private:
  mbedtls_sha256_context context_;
};

}  // namespace card_files
