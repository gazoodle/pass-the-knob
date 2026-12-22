// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Which of a list's things have been out, in any game that deals from that list. Why (owner,
// 2026-12-22): Trivia, Pub Quiz and Christmas Cracker ask Trivia's questions, each from a
// deck of its own (deck.h), and he was asked one in a cracker that he had had in a quiz.
//
// It is a bit for each thing, by the number the list's owner gives it, kept on the card
// under a name that begins "shared-", which the engine keeps in one place for every game
// (an engine before 2026.12.9 keeps it with the game's own, and then nothing is shared).
// When every one has been out it starts again. One kept for another count is no use.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "deck.h"
#include "knob.h"

namespace knob {

class Asked {
 public:
  void open(std::string_view list, size_t count) {
    name_ = "shared-" + std::string(list);
    count_ = count;
    bits_.assign((count + 7) / 8, 0);
    std::vector<uint8_t> kept(bits_.size() + 1);  // One more than there should be, to see a longer one.
    if (!bits_.empty() && load(name_, 0, kept.data(), kept.size()) == static_cast<int>(bits_.size())) bits_.assign(kept.begin(), kept.end() - 1);
  }
  bool has(size_t number) const { return number < count_ && (bits_[number / 8] >> (number % 8) & 1); }

  // This one has been out, and that is kept. False if the card wouldn't take it.
  bool mark(size_t number) {
    if (number >= count_) return true;
    bits_[number / 8] |= static_cast<uint8_t>(1 << (number % 8));
    size_t out = 0;
    for (size_t each = 0; each < count_; ++each) out += has(each);
    if (out == count_) bits_.assign(bits_.size(), 0);
    return keep();
  }
  bool keep() const {
    return save(name_, {reinterpret_cast<const char *>(bits_.data()), bits_.size()});
  }

 private:
  std::string name_;
  size_t count_ = 0;
  std::vector<uint8_t> bits_;
};

// The next from a deck that `fresh` and `wanted` both say yes to. Failing that, one that is
// fresh, and failing that the deck's next that is wanted, or its next.
template <typename Fresh, typename Wanted> int deal_fresh(Deck &deck, Fresh fresh, Wanted wanted) {
  if (deck.any([&](int number) { return fresh(number) && wanted(number); })) return deck.deal([&](int number) { return fresh(number) && wanted(number); });
  return deck.any(fresh) ? deck.deal(fresh) : deck.deal(wanted);
}

}  // namespace knob
