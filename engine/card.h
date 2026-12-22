// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the engine reads off the card: the games' packs and what they say of themselves, the
// pictures behind the pages, the welcome a knob was given, and the dev page's pictures. It
// was part of engine.h until that grew too long (2026-12-15), and is as it was there.
#pragma once

#include <algorithm>
#include <cstdio>
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "board.h"
#include "game.h"
#include "pack.h"
#include "picture.h"

namespace engine {

class Card {
 public:
  explicit Card(Board &board) : board_(board) {}

  static constexpr char own_pages[] = "console.pack";
  // The Emit Machine's film, a pack of its own so that a change to the console's pages doesn't
  // fetch its 86 MB again. A release names it `emit`, and only the board plays it.
  static constexpr char film[] = "assets/emit.pack";
  static std::string pack_path(const std::string &name) { return "games/" + name + ".pack"; }

  bool open(const std::string &path, Pack &pack) {
    return pack.open([&](uint64_t offset, size_t size, uint8_t *into) {
      std::vector<uint8_t> bytes;
      if (!board_.read(path, offset, size, bytes) || bytes.size() != size) return false;
      std::copy(bytes.begin(), bytes.end(), into);
      return true;
    });
  }

  // A file on the card that is one whole screen. False, with nothing, if it is anything else.
  bool screen_at(const std::string &path, std::vector<uint8_t> &into) {
    // One byte more than a picture, to see whether there is more. An empty file is how a
    // picture is taken away again.
    if (board_.read(path, 0, picture_bytes + 1, into) && into.size() == picture_bytes) return true;
    if (!into.empty()) board_.log("The picture in " + path + " is not a whole screen, and is left out");
    into.clear();
    return false;
  }

  // Console::picture() and what follows it there (game.h).
  bool picture(std::string_view game, std::vector<uint8_t> &into, std::string_view file) {
    into.clear();
    const std::string path = game.empty() ? own_pages : pack_path(std::string(game));
    Pack pack;
    const Pack::File *art = open(path, pack) ? pack.find(file) : nullptr;
    if (!art) return false;
    if (art->size == picture_bytes && board_.read(path, art->offset, art->size, into) && into.size() == picture_bytes) return true;

    board_.log("The picture in " + path + " is not a whole screen, and is left out");
    into.clear();
    return false;
  }
  std::string welcome_words() {
    std::vector<uint8_t> bytes;
    if (!board_.read(welcome_words_path, 0, longest_welcome, bytes)) return "";
    std::string words = trimmed(std::string(bytes.begin(), bytes.end()));
    std::replace(words.begin(), words.end(), '\n', ' ');
    return words;
  }
  bool accepted() {
    std::vector<uint8_t> bytes;
    return board_.read(accepted_path, 0, 1, bytes) && !bytes.empty();
  }
  bool accept() { return board_.write(accepted_path, "1"); }
  bool welcome_bare() {
    std::vector<uint8_t> bytes;
    return board_.read(welcome_bare_path, 0, 1, bytes) && !bytes.empty();
  }
  std::vector<std::string> dev_pictures() {
    // An empty file is a picture that was taken away, as with the welcome's.
    // ponytail: the empty files stay on the card. Delete them when a board can delete a file.
    std::vector<std::string> names;
    std::vector<uint8_t> first;
    for (const std::string &name : board_.list(dev_folder))
      if (board_.read(std::string(dev_folder) + "/" + name, 0, 1, first) && !first.empty()) names.push_back(name);
    return names;
  }

  // The games on the card: every pack in games/ that has a game and a title in it, in the
  // order their `order` files give, lowest first. A pack with none comes after those with
  // one, and packs of the same order keep the card's alphabetical order of their files.
  std::vector<Choice> games(bool show_hidden) {
    std::vector<Choice> games;
    std::vector<std::pair<int, Choice>> found;
    for (const std::string &file : board_.list("games")) {
      static constexpr std::string_view ending = ".pack";
      if (file.size() <= ending.size() || file.compare(file.size() - ending.size(), ending.size(), ending) != 0) continue;
      const std::string name = file.substr(0, file.size() - ending.size());

      Pack pack;
      Choice game;
      game.name = name;
      if (open(pack_path(name), pack) && pack.find("game.wasm")) game.title = words(name, pack, "title", 60);
      game.title.resize(std::min(game.title.find('\n'), game.title.size()));
      if (game.title.empty()) {
        board_.log("games/" + file + " is not a game pack, and is left out");
        continue;
      }
      if (pack.find("hidden") && !show_hidden) {
        board_.log("games/" + file + " is hidden, and is left out");
        continue;
      }

      game.description = words(name, pack, "description", 240);
      std::replace(game.description.begin(), game.description.end(), '\n', ' ');
      game.how = words(name, pack, "web/how.txt", 1200);
      const std::string players = words(name, pack, "players", 12);
      const int read = std::sscanf(players.c_str(), "%d-%d", &game.fewest, &game.most);
      if (read == 1) game.most = game.fewest;
      if (read < 1 || game.fewest < 0 || game.most < game.fewest) {
        if (!players.empty()) board_.log("games/" + file + " says who it is for in a way the knob can't read: " + players);
        game.fewest = 0, game.most = -1;
      }

      const std::string order = words(name, pack, "order", 12);
      int place = std::numeric_limits<int>::max();
      if (!order.empty() && std::sscanf(order.c_str(), "%d", &place) != 1) {
        board_.log("games/" + file + " gives its place in an order the knob can't read: " + order);
        place = std::numeric_limits<int>::max();
      }
      found.emplace_back(place, std::move(game));
    }

    std::stable_sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    for (auto &[place, game] : found) games.push_back(std::move(game));
    return games;
  }

 private:
  static std::string trimmed(std::string text) {
    text.erase(text.find_last_not_of(" \r\n") + 1);
    return text;
  }

  // The start of a small text file in a game's pack, without the space at its end. Empty if
  // the pack has no such file.
  std::string words(const std::string &game, const Pack &pack, std::string_view name, size_t longest) {
    std::vector<uint8_t> bytes;
    const Pack::File *file = pack.find(name);
    if (!file || !board_.read(pack_path(game), file->offset, std::min(file->size, longest), bytes)) return "";
    return trimmed(std::string(bytes.begin(), bytes.end()));
  }

  Board &board_;
};

}  // namespace engine
