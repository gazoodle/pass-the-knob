// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// When the knob is felt as a game's time runs down (countdown.h).
#include "countdown.h"

#include <cassert>
#include <cstring>
#include <vector>

#include "fake_board.h"
#include "film.h"
#include "test_pack.h"

using namespace engine;

// A film as tools/countdown writes it, each frame one colour all over.
std::vector<uint8_t> film_of(const std::vector<uint16_t> &colours) {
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

void a_film_on_the_card_is_the_get_ready() {
  // The film's time: a Get Ready of 3 seconds starts 2 seconds in, and "Go" is its last half second.
  Countdown time;
  time.set(3000, 9000, true, 0);
  assert(time.film_ms(0) == 2000 && time.film_ms(3000) == 5000 && time.film_ms(3499) == 5499 && time.film_ms(3500) == Board::never);
  // A game that takes its time back as it begins is still at its "Go", and the film's.
  Countdown race;
  race.set(5000, 9000, true, 0), race.set(0, 0, false, 5000);
  assert(race.go(5100) && race.film_ms(5100) == 5100 && race.film_ms(5500) == Board::never);
  assert(time.next_frame(0, true) == Countdown::film_frame_ms && time.next_frame(3000, true) == 3000 + Countdown::film_frame_ms && time.next_frame(3000, false) == 3500);

  FakeBoard board;
  Card card(board);
  ReadyFilm film;
  const auto frame = std::make_unique<Frame>();

  // No film, and nothing said of it.
  board.files[Card::own_pages] = make_pack({{"version", bytes_of("1")}});
  assert(!film.have(board, card) && !film.draw(board, card, *frame, 0) && board.logged.empty());

  // Three frames at 24 a second: the time chooses the frame, and after the last there is none.
  board.files[Card::own_pages] = make_pack({{"ready.bin", film_of({0x1111, 0x2222, 0x3333})}});
  film.forget();
  assert(film.have(board, card) && board.logged.back() == "The countdown has a film of 3 frames");
  assert(film.draw(board, card, *frame, 0) && frame->front() == 0x1111 && frame->back() == 0x1111);
  assert(film.draw(board, card, *frame, 41) && frame->front() == 0x1111);
  assert(film.draw(board, card, *frame, 42) && frame->front() == 0x2222);
  assert(film.draw(board, card, *frame, 124) && frame->back() == 0x3333);
  assert(!film.draw(board, card, *frame, 125) && !film.draw(board, card, *frame, Board::never));
  assert(film.take_shown() == 4 && film.take_shown() == 0);

  // A film cut short is not played at all.
  auto cut = film_of({0x1111, 0x2222});
  cut.pop_back();
  board.files[Card::own_pages] = make_pack({{"ready.bin", cut}});
  film.forget();
  assert(!film.have(board, card) && board.logged.back() == "The countdown's film is not whole, so the knob draws its own");

  // A frame that is not a whole screen stops the film, and the knob says so once.
  auto bad = film_of({0x1111, 0x2222});
  bad[bad.size() - 1] = 200;  // The last index becomes a run with no colour after it.
  board.files[Card::own_pages] = make_pack({{"ready.bin", bad}});
  film.forget();
  assert(film.draw(board, card, *frame, 0) && !film.draw(board, card, *frame, 50) && !film.have(board, card));
  assert(board.logged.back() == "Frame 1 of the countdown's film can't be shown, so the knob draws its own");
}

int main() {
  // A minute that begins at 10 seconds. Nothing is felt before it begins or as it does, which
  // is the "Go". Then every 5 seconds to 30 left, every second to 5, twice a second to 2,
  // four times a second to the end, and the end.
  Countdown time;
  time.set(10000, 70000, false, 0);
  std::vector<uint64_t> left;
  for (uint64_t at = time.next_pulse(0); at != Board::never; at = time.next_pulse(at)) left.push_back(70000 - at);

  std::vector<uint64_t> wanted = {55000, 50000, 45000, 40000, 35000};
  for (uint64_t at = 30000; at > 5000; at -= 1000) wanted.push_back(at);
  for (uint64_t at = 5000; at > 2000; at -= 500) wanted.push_back(at);
  for (uint64_t at = 2000; at > 0; at -= 250) wanted.push_back(at);
  wanted.push_back(0);
  assert(left == wanted);

  // A wake that comes late is not made up for: the next is the next there is.
  assert(time.next_pulse(41234) == 42000 && time.next_pulse(69990) == 70000 && time.next_pulse(70000) == Board::never);

  // No time, no pulses.
  time.set(0, 0, false, 0);
  assert(time.next_pulse(5) == Board::never);

  a_film_on_the_card_is_the_get_ready();
}
