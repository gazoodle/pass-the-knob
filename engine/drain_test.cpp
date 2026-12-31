// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The record of a battery running down (drain.h): what a minute's record is, where it goes,
// and what is read back from a file that has gone round, lost a line to the power, or is new.

#include <cassert>
#include "drain.h"

using namespace engine;
using namespace engine::drain;

namespace {

Minute minute(uint32_t number, int up, int millivolts, int bars, std::string_view doing, bool first = false) {
  return {number, first, up, millivolts, {Power::Source::battery, bars}, doing};
}

// Puts a record where its number says, as a board does.
void keep(std::string &file, const Minute &now) { file.replace(place(now.number), width, record(now)); }

void a_record_is_one_width_and_reads_back() {
  const std::string one = record(minute(7, 123, 3712, 2, "Trivia, 7 phones", true));
  assert(one.size() == width && one.back() == '\n');
  assert(one.substr(0, 11) == "00000007 * ");
  const auto read_back = read(one, place(7));
  assert(read_back && read_back->number == 7 && read_back->first);
  assert(read_back->words == "  2 h 03 min  3.71 V  Battery half  Trivia, 7 phones");

  // Too long for a record, it is cut at the end of a character, and still one width.
  std::string title;
  for (int count = 0; count < 60; ++count) title += "\xe2\x80\xa6";  // Sixty of "…", three bytes each.
  const std::string cut = record(minute(8, 0, 4000, 4, title));
  assert(cut.size() == width && cut.back() == '\n');
  const auto kept = read(cut, place(8));
  assert(kept && (static_cast<unsigned char>(kept->words.back()) & 0xc0) == 0x80);
  assert(kept->words.size() % 3 == std::string("  0 h 00 min  4.00 V  Battery full  ").size() % 3);

  // A line break in what the knob was doing would end the record early.
  assert(read(record(minute(9, 1, 3900, 3, "Two\nlines")), place(9))->words.find('\n') == std::string::npos);
}

void a_new_file_holds_nothing_and_starts_at_nought() {
  const std::string file = blank();
  assert(file.size() == records * width);
  assert(lines(file).empty() && next(file) == 0 && told(file).empty());
  assert(next("") == 0 && told("").empty());
}

void lines_come_back_oldest_first_with_a_gap_before_each_run() {
  std::string file = blank();
  keep(file, minute(0, 5, 4100, 4, "No game, 0 phones", true));
  keep(file, minute(1, 6, 4090, 4, "No game, 0 phones"));
  keep(file, minute(2, 1, 3800, 3, "Trivia, 2 phones", true));
  assert(next(file) == 3);
  assert(told(file) == "  0 h 05 min  4.10 V  Battery full  No game, 0 phones\n"
                       "  0 h 06 min  4.09 V  Battery full  No game, 0 phones\n"
                       "\n"
                       "  0 h 01 min  3.80 V  Battery three quarters  Trivia, 2 phones\n");
}

void the_file_goes_round_and_the_oldest_is_written_over() {
  std::string file = blank();
  for (uint32_t number = 0; number < records + 3; ++number) keep(file, minute(number, static_cast<int>(number), 3700, 2, "Trivia, 1 phone", number == 0));
  assert(file.size() == records * width);
  const std::vector<Line> found = lines(file);
  assert(found.size() == records && found.front().number == 3 && found.back().number == records + 2);
  assert(next(file) == records + 3);
  assert(place(records + 3) == 3 * width);
}

void a_line_the_power_spoilt_is_passed_over() {
  std::string file = blank();
  for (uint32_t number = 0; number < 4; ++number) keep(file, minute(number, static_cast<int>(number), 3700, 2, "Hot Potato, 3 phones"));

  // Half written: the rest of the record is whatever was there.
  file.replace(place(2), 40, std::string(40, '\0'));
  assert(lines(file).size() == 3 && next(file) == 4);

  // A record that is whole but not where its number goes is not believed either.
  file.replace(place(1), width, record(minute(200, 9, 3600, 1, "Out of place")));
  assert(lines(file).size() == 2 && next(file) == 4);
}

}  // namespace

int main() {
  a_record_is_one_width_and_reads_back();
  a_new_file_holds_nothing_and_starts_at_nought();
  lines_come_back_oldest_first_with_a_gap_before_each_run();
  the_file_goes_round_and_the_oldest_is_written_over();
  a_line_the_power_spoilt_is_passed_over();
}
