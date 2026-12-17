// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#pragma once
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <unistd.h>

namespace board {
// Use only descriptor I/O on this handle. On the dial, stdio split a frame
// into small transfers and took nearly three times as long as read().
inline bool read_at(FILE *file, uint64_t offset, uint8_t *out, size_t size) {
  if (offset > static_cast<uint64_t>(std::numeric_limits<off_t>::max())) return false;
  const int fd = fileno(file);
  const auto start = static_cast<off_t>(offset);
  if (lseek(fd, start, SEEK_SET) != start) return false;
  while (size) {
    const auto got = ::read(fd, out, size);
    if (got < 0 && errno == EINTR) continue;
    if (got <= 0) return false;
    out += got;
    size -= got;
  }
  return true;
}
}  // namespace board
