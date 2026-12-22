// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A deck: so many things dealt in a random order, none coming again until all have been out,
// from one game and one evening to the next. Where it has got to is kept on the card
// (knob::save()). Why: picking at random alone repeats three or four words in a game of 80
// from 868 (owner, 2026-12-14, for Round the Houses' words; Trivia's questions are the second
// to want it).
//
// The things are known by their numbers, 0 to count - 1, so one may be reworded where it
// stands. A deck kept for another count is no use, and is shuffled afresh.
//
// A practice round keeps nothing (practice.h), so the game after it opens the deck where the
// practice did. A practice therefore deals from the middle of what is left, or the game
// would begin with what the practice had just shown (owner, 2026-12-22, who had the same
// joke twice running in Christmas Cracker). That is why this includes practice.h, and so a
// game with a deck has a practice round.
#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "knob.h"
#include "practice.h"

namespace knob {

class Deck {
 public:
  // Takes up the deck kept under this name where it was left, or shuffles a new one.
  void open(std::string name, size_t count) {
    name_ = std::move(name);
    std::vector<uint16_t> kept(count + 3);  // One more than there should be, to see a longer one.
    const bool whole = load(name_, 0, kept.data(), kept.size() * 2) == static_cast<int>((count + 2) * 2);
    std::vector<bool> seen(count);
    bool good = whole && kept[0] == count && kept[1] <= count;
    for (size_t at = 0; good && at < count; ++at) {
      good = kept[at + 2] < count && !seen[kept[at + 2]];
      if (good) seen[kept[at + 2]] = true;
    }
    if (good) {
      order_.assign(kept.begin() + 2, kept.begin() + 2 + count);
      dealt_ = kept[1];
    } else {
      order_.resize(count);
      for (size_t at = 0; at < count; ++at) order_[at] = static_cast<uint16_t>(at);
      shuffle();
    }
    if (practising()) std::rotate(order_.begin() + dealt_, order_.begin() + dealt_ + (order_.size() - dealt_) / 2, order_.end());
  }
  size_t size() const { return order_.size(); }
  size_t dealt() const { return dealt_; }

  // The next thing. When every one has been out they are shuffled again. With `wanted`, the
  // first still in the deck that it says yes to comes now, and if there is none the next
  // does as it would have.
  template <typename Wanted> int deal(Wanted wanted) {
    if (dealt_ >= order_.size()) shuffle();
    for (size_t at = dealt_; at < order_.size(); ++at)
      if (wanted(order_[at])) {
        std::swap(order_[at], order_[dealt_]);
        break;
      }
    return order_[dealt_++];
  }
  int deal() {
    return deal([](int) { return true; });
  }
  // Whether anything still in the deck is wanted.
  template <typename Wanted> bool any(Wanted wanted) const {
    for (size_t at = dealt_; at < order_.size(); ++at)
      if (wanted(order_[at])) return true;
    return false;
  }

  // Keeps where the deck has got to: its size, how many have been dealt, and its order.
  // False if the card wouldn't take it, and then some may come round again.
  bool keep() const {
    std::vector<uint16_t> kept{static_cast<uint16_t>(order_.size()), static_cast<uint16_t>(dealt_)};
    kept.insert(kept.end(), order_.begin(), order_.end());
    return save(name_, {reinterpret_cast<const char *>(kept.data()), kept.size() * 2});
  }

 private:
  void shuffle() {
    for (size_t last = order_.size(); last > 1; --last) std::swap(order_[last - 1], order_[random() % last]);
    dealt_ = 0;
  }

  std::string name_;
  std::vector<uint16_t> order_;
  size_t dealt_ = 0;
};

}  // namespace knob
