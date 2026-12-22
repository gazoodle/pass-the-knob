// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A film for a test to play (film.h), in the form tools/countdown writes.
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
#include "board.h"

namespace engine {

// A film as tools/countdown writes it, each frame one colour all over.
inline std::vector<uint8_t> film_of(const std::vector<uint16_t> &colours) {
  std::vector<std::vector<uint8_t>> frames;
  for (const uint16_t colour : colours) {
    std::vector<uint8_t> frame(4 + 512, 0);
    std::memcpy(&frame[4 + 2 * 7], &colour, 2);  // The colour is the palette's seventh.
    int left = screen_size * screen_size;
    for (; left >= 98; left -= 98) frame.insert(frame.end(), {255, 7});  // A run of 98.
    frame.insert(frame.end(), left, 7);
    const uint32_t bytes = frame.size() - 4;
    std::memcpy(frame.data(), &bytes, 4);
    frames.push_back(frame);
  }
  std::vector<uint32_t> table = {static_cast<uint32_t>(frames.size()), static_cast<uint32_t>(4 + 4 * (frames.size() + 1))};
  for (const auto &frame : frames) table.push_back(table.back() + frame.size());
  std::vector<uint8_t> film(table.size() * 4);
  std::memcpy(film.data(), table.data(), film.size());
  for (const auto &frame : frames) film.insert(film.end(), frame.begin(), frame.end());
  return film;
}

}  // namespace engine
