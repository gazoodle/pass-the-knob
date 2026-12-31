// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// How a battery ran down: a line for each minute a knob spends on its battery, saying how
// long it had been up, the cell's voltage and bars, and what the knob was doing. It is kept
// on the card as it is made, because a knob switched off by its switch saves nothing, and
// its log is gone with the power (owner, 2026-12-31).
//
// The file is a ring of records of one width, each a line of text padded with spaces. A
// record's number says where in the file it goes, so a minute is one write, in place, of a
// part of the file that is there already, and the power going during it spoils that line
// alone (owner: "only that one write might be at risk"). Adding to the end of a file would
// change the card's own tables at every line. A record's width divides a card's sector of
// 512 bytes, so none lies across two.
//
// A board does the reading and the writing (os/main/drain.cpp). This is what is in the file.

#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include "power.h"

namespace engine::drain {

constexpr size_t width = 128;    // A record, its last byte the end of its line.
constexpr size_t records = 480;  // Eight hours of minutes, and then the oldest is written over.
constexpr size_t digits = 8;     // Of a record's number: 190 years of minutes.
constexpr uint32_t numbers = 100000000;

struct Minute {
  uint32_t number = 0;     // One more than the record before it, across every run.
  bool first = false;      // The first since the knob started.
  int up_minutes = 0;      // How long the knob had been up.
  int millivolts = 0;
  Power power;
  std::string_view doing;  // The game and who was about, as the engine and the board say it.
};

// Where in the file a record goes.
inline size_t place(uint32_t number) { return number % records * width; }

// A minute as /log shows it.
inline std::string words(const Minute &minute) {
  char start[64];
  snprintf(start, sizeof start, "%3d h %02d min  %d.%02d V  ", minute.up_minutes / 60, minute.up_minutes % 60, minute.millivolts / 1000, minute.millivolts % 1000 / 10);
  return start + power_words(minute.power) + "  " + std::string(minute.doing);
}

// A minute as the file has it: its number, a star on a run's first, and its words, cut to
// fit at the end of a character and padded.
inline std::string record(const Minute &minute) {
  char start[digits + 4];
  snprintf(start, sizeof start, "%0*u %c ", static_cast<int>(digits), static_cast<unsigned>(minute.number % numbers), minute.first ? '*' : ' ');
  std::string line = start + words(minute);
  std::replace(line.begin(), line.end(), '\n', ' ');
  if (line.size() > width - 1) {
    size_t end = width - 1;
    while (end > 0 && (static_cast<unsigned char>(line[end]) & 0xc0) == 0x80) --end;  // Not part way through a character.
    line.resize(end);
  }
  line.resize(width - 1, ' ');
  return line + '\n';
}

// A file with nothing in it yet, as it is first written.
inline std::string blank() {
  std::string file(records * width, ' ');
  for (size_t record = 1; record <= records; ++record) file[record * width - 1] = '\n';
  return file;
}

struct Line {
  uint32_t number;
  bool first;
  std::string words;
};

// What one of the file's records holds. Nothing for one never written, one the power went
// during, or one that is not where its number says it goes.
inline std::optional<Line> read(std::string_view record, size_t at) {
  if (record.size() != width || record.back() != '\n' || record[digits] != ' ' || record[digits + 2] != ' ') return std::nullopt;
  if (record[digits + 1] != '*' && record[digits + 1] != ' ') return std::nullopt;
  uint32_t number = 0;
  for (const char digit : record.substr(0, digits)) {
    if (digit < '0' || digit > '9') return std::nullopt;
    number = number * 10 + static_cast<uint32_t>(digit - '0');
  }
  if (place(number) != at) return std::nullopt;
  const std::string_view words = record.substr(digits + 3, width - digits - 4);
  const size_t end = words.find_last_not_of(' ');
  if (end == std::string_view::npos) return std::nullopt;
  return Line{number, record[digits + 1] == '*', std::string(words.substr(0, end + 1))};
}

// Every line a file holds, the oldest first.
inline std::vector<Line> lines(std::string_view file) {
  std::vector<Line> found;
  for (size_t at = 0; at + width <= file.size() && at < records * width; at += width)
    if (auto line = read(file.substr(at, width), at)) found.push_back(std::move(*line));
  std::sort(found.begin(), found.end(), [](const Line &one, const Line &other) { return one.number < other.number; });
  return found;
}

// The number of the next record to write.
inline uint32_t next(std::string_view file) {
  const std::vector<Line> found = lines(file);
  return found.empty() ? 0 : (found.back().number + 1) % numbers;
}

// The file as /log shows it: a line for each minute, with a gap before each run of the knob.
inline std::string told(std::string_view file) {
  std::string text;
  for (const Line &line : lines(file)) {
    if (line.first && !text.empty()) text += '\n';
    text += line.words + '\n';
  }
  return text;
}

}  // namespace engine::drain
