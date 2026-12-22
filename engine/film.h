// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A film of whole screens from console.pack: the one that takes the place of the Get Ready's
// wheel, and the help film that shows how a passed knob is taken (`help-hold.bin`, owner,
// 2026-12-22). The Get Ready's first (owner,
// 2026-12-20: "put the mechanism in to play a known countdown movie so that all we have to
// do is to upload one"). It is `ready.bin` in console.pack, made by tools/countdown: 24
// frames a second, the 5 seconds of the longest Get Ready and, if it has them, the half
// second of "Go". A shorter Get Ready starts part way in, so one film serves them all. With
// no film on the card, or one that can't be played, the engine draws its own (ready.h).
//
// The file is the number of frames, where each begins and where the last ends, all 32 bits
// with the low byte first and counted from the file's start, and then the frames. A frame is
// what tools/ignition makes for the start-up film, which Knob OS unpacks with unpack() too.
//
// A frame is read from the card as it is shown, and which frame is chosen by the time, so a
// slow card drops frames and never falls behind the count.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "board.h"
#include "card.h"
#include "pack.h"

namespace engine {
namespace film {

// One frame: how many bytes follow, a palette of 256 colours, and an index for each pixel.
// An index from 160 up is a run, of that less 157 pixels, of the colour whose index follows.
// False if it is not exactly `count` pixels. `p` is left after the frame.
inline bool unpack(const uint8_t *&p, const uint8_t *finish, uint16_t *out, int count) {
  uint32_t bytes;
  uint16_t palette[256];
  if (finish - p < 4) return false;
  std::memcpy(&bytes, p, sizeof bytes);
  p += sizeof bytes;
  if (bytes < sizeof palette || bytes > finish - p) return false;
  const auto *end = p + bytes;
  std::memcpy(palette, p, sizeof palette);
  p += sizeof palette;
  auto *limit = out + count;
  while (p < end && out < limit) {
    const int index = *p++;
    if (index < 160) {
      *out++ = palette[index];
    } else {
      const int run = index - 157;
      if (p == end || run > limit - out) return false;
      out = std::fill_n(out, run, palette[*p++]);
    }
  }
  return p == end && out == limit;
}

// Where each frame of a film begins and where the last ends, from the table at its head.
// `read(offset, size, bytes)` reads from the film. Empty unless there are 1 to `most` frames,
// in order from just after the table.
template <typename Read>
std::vector<uint32_t> starts(Read &&read, size_t most, std::vector<uint8_t> &bytes) {
  uint32_t frames = 0;
  if (read(0, 4, bytes) && bytes.size() == 4) std::memcpy(&frames, bytes.data(), 4);
  const size_t table = (static_cast<size_t>(frames) + 1) * 4;
  if (frames < 1 || frames > most || !read(4, table, bytes) || bytes.size() != table) return {};

  std::vector<uint32_t> starts(frames + 1);
  std::memcpy(starts.data(), bytes.data(), table);
  bool whole = starts.front() == 4 + table;
  for (size_t frame = 0; frame < frames; ++frame) whole = whole && starts[frame] < starts[frame + 1];
  return whole ? starts : std::vector<uint32_t>{};
}

}  // namespace film

class ReadyFilm {
 public:
  static constexpr int fps = 24, most_frames = 24 * 6;
  // The film's name in console.pack, and what it is for, as the log calls it.
  explicit ReadyFilm(const char *name = "ready.bin", const char *of = "countdown") : name_(name), of_(of) {}

  // How long the film lasts, or 0 with none.
  uint64_t ms(Board &board, Card &card) { return have(board, card) ? (starts_.size() - 1) * 1000 / fps : 0; }

  // The card may have another film, or none: it is looked for again when next wanted.
  void forget() { looked_ = false, starts_.clear(); }

  // Whether there is a film to play. The card is asked once, and again after forget().
  bool have(Board &board, Card &card) {
    if (!std::exchange(looked_, true)) look(board, card);
    return !starts_.empty();
  }

  // Draws the frame for this long into the film. False, with the frame to be drawn some
  // other way, when there is no film or it has ended.
  bool draw(Board &board, Card &card, Frame &frame, uint64_t ms) {
    if (!have(board, card) || ms / 1000 > 60) return false;
    const size_t index = ms * fps / 1000;
    if (index + 1 >= starts_.size()) return false;

    const size_t size = starts_[index + 1] - starts_[index];
    if (board.read(Card::own_pages, at_ + starts_[index], size, bytes_) && bytes_.size() == size) {
      const uint8_t *from = bytes_.data();
      if (film::unpack(from, from + size, frame.data(), static_cast<int>(frame.size()))) return ++shown_, true;
    }

    board.log("Frame " + std::to_string(index) + " of the " + of_ + "'s film can't be shown, so the knob draws its own");
    starts_.clear();
    return false;
  }

  // How many frames were shown since this was last asked, for the log.
  int take_shown() { return std::exchange(shown_, 0); }

 private:
  void look(Board &board, Card &card) {
    Pack pack;
    const Pack::File *file = card.open(Card::own_pages, pack) ? pack.find(name_) : nullptr;
    if (!file) return;  // Most cards have none, and that is not worth a line of the log.

    // The frames' places are checked here, once, so that showing one only has to read it.
    const auto read = [&](uint64_t offset, size_t size, std::vector<uint8_t> &into) { return board.read(Card::own_pages, file->offset + offset, size, into); };
    starts_ = film::starts(read, most_frames, bytes_);
    if (starts_.empty()) return board.log("The " + of_ + "'s film is not one the knob can play, so it draws its own");
    if (starts_.back() != file->size) return starts_.clear(), board.log("The " + of_ + "'s film is not whole, so the knob draws its own");

    at_ = file->offset;
    board.log("The " + of_ + " has a film of " + std::to_string(starts_.size() - 1) + " frames");
  }

  std::string name_, of_;
  bool looked_ = false;
  uint64_t at_ = 0;               // Where the film lies in console.pack.
  std::vector<uint32_t> starts_;  // Where each frame begins in it, and where the last ends. Empty with no film.
  std::vector<uint8_t> bytes_;    // The frame last read, kept so that each needs no new memory.
  int shown_ = 0;
};

}  // namespace engine
