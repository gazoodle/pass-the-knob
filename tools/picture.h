// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Saves a frame as a .bmp picture, for the tools that show the knob's screen on a computer.
// What is outside the round glass is painted grey.
#pragma once
#include <cstdio>
#include <string>
#include "../engine/board.h"

inline void save(const engine::Frame &frame, const std::string &path) {
  const int size = engine::screen_size, bytes = size * size * 3;
  unsigned char header[54] = {'B', 'M'};
  const auto put = [&](int at, int value) {
    for (int byte = 0; byte < 4; ++byte) header[at + byte] = static_cast<unsigned char>(value >> (8 * byte));
  };
  put(2, 54 + bytes), put(10, 54), put(14, 40), put(18, size), put(22, -size), put(34, bytes);
  header[26] = 1, header[28] = 24;

  std::FILE *file = std::fopen(path.c_str(), "wb");
  if (!file) {
    std::perror(path.c_str());
    return;
  }
  std::fwrite(header, 1, sizeof header, file);
  for (int y = 0; y < size; ++y)
    for (int x = 0; x < size; ++x) {
      const uint16_t pixel = frame[y * size + x];
      const int dx = 2 * x - (size - 1), dy = 2 * y - (size - 1);
      const bool glass = dx * dx + dy * dy <= size * size;
      const unsigned char bgr[3] = {static_cast<unsigned char>(glass ? (pixel & 0x1F) << 3 : 128),
                                    static_cast<unsigned char>(glass ? ((pixel >> 5) & 0x3F) << 2 : 128),
                                    static_cast<unsigned char>(glass ? (pixel >> 11) << 3 : 128)};
      std::fwrite(bgr, 1, 3, file);
    }
  std::fclose(file);
}
