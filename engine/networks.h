// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The home networks a knob remembers, and which of them it joins. A knob that is taken to a
// pub and given its Wi-Fi remembers the one at home too, and joins it again there with
// nothing typed. It is here, not in the board, so that it is tested on a computer.
#pragma once
#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace engine {

struct Network {
  std::string name, password;
};

class Networks {
 public:
  // As many as are remembered. The oldest is forgotten for a fifth.
  static constexpr size_t most = 4;

  // The newest first, and the first is the one the knob joins.
  const std::vector<Network> &all() const { return all_; }

  // One as it was saved, for a board loading them, newest first. One with no name, a name
  // had already, or beyond the most, is left out.
  void load(Network saved) {
    if (saved.name.empty() || find(saved.name) != all_.end() || all_.size() == most) return;
    all_.push_back(std::move(saved));
  }

  // A network to join from now. A null password keeps the one remembered for that name, and
  // is none for a name that is new. No name forgets every network.
  void remember(const std::string &name, const std::string *password) {
    if (name.empty()) {
      all_.clear();
      return;
    }

    Network network{name, password ? *password : ""};
    if (const auto had = find(name); had != all_.end()) {
      if (!password) network.password = had->password;
      all_.erase(had);
    }
    all_.insert(all_.begin(), std::move(network));
    if (all_.size() > most) all_.pop_back();
  }

  // Puts first the newest of them that is among the names heard. False, with nothing
  // changed, if none is, and then the newest of all is still the one to try: its network
  // may be one that doesn't say its name.
  bool prefer(const std::vector<std::string> &heard) {
    const auto found = std::find_if(all_.begin(), all_.end(), [&](const Network &network) {
      return std::find(heard.begin(), heard.end(), network.name) != heard.end();
    });
    if (found == all_.end()) return false;
    std::rotate(all_.begin(), found, found + 1);
    return true;
  }

  bool knows(const std::string &name) const {
    return std::any_of(all_.begin(), all_.end(), [&](const Network &network) { return network.name == name; });
  }

 private:
  std::vector<Network>::iterator find(const std::string &name) {
    return std::find_if(all_.begin(), all_.end(), [&](const Network &network) { return network.name == name; });
  }

  std::vector<Network> all_;
};

}  // namespace engine
