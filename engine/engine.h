// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The engine: it listens to the board, keeps the table, runs one game at a time, and owns the
// frame the game draws on. The game is the navigator, which is given to it and compiled into
// the firmware, until the navigator asks for a game from the card. That one runs until it
// quits or fails, and then the navigator is running again, where it left off.
//
// The card holds a pack for each game (pack.h, storage/README.md) in games/, and the console's
// own pages in console.pack.
#pragma once
#include <memory>
#include "board.h"
#include "game.h"
#include "pack.h"
#include "table.h"
#include "wasm_game.h"

namespace engine {

class Engine : public Events, private Console {
 public:
  // The board and the navigator outlast the engine.
  Engine(Board &board, Game &navigator) : board_(board), navigator_(navigator), table_(board) {
    board_.listen(*this);
    look_for_games();
    board_.serve(own_pages);
    navigator_.start(*this);
    stale_ = true;
    settle();
  }

  // Events.
  void turned(int detents) override {
    game().turned(detents);
    settle();
  }
  void touched(const Touch &touch) override {
    game().touched(touch);
    settle();
  }
  void joined(int phone) override { table_.joined(phone); }
  void said(int phone, std::string_view message) override {
    table_.said(phone, message, game());
    settle();
  }
  void gone(int phone) override { table_.gone(phone); }
  void network_changed() override {
    navigator_.network_changed();
    settle();
  }
  void woke() override {
    game().woke();
    settle();
  }
  void card_changed(std::string_view path) override {
    board_.log("The card has a new " + std::string(path));
    look_for_games();
    // A game that is running is started again from its new pack, which is what whoever sent
    // it wants to see. The table keeps its seats.
    if (loaded_ && path == pack_path(playing_.name)) next_ = playing_, leaving_ = true;
    navigator_.games_changed();
    if (path == own_pages && !loaded_) board_.serve(own_pages);  // The board looks at it afresh.
    settle();
  }

 private:
  static constexpr char own_pages[] = "console.pack";
  static std::string pack_path(const std::string &name) { return "games/" + name + ".pack"; }

  Game &game() { return loaded_ ? *loaded_ : navigator_; }

  // Console.
  void redraw() override { stale_ = true; }
  void click(Click click) override { board_.click(click); }
  void log(std::string_view sentence) override { board_.log(sentence); }
  uint64_t now() override { return board_.now(); }
  void wake_at(uint64_t time) override { board_.wake_at(time); }
  uint32_t random() override { return board_.random(); }
  int seats() override { return table_.seats(); }
  std::string seat_name(int seat) override { return table_.name(seat); }
  void tell(int seat, std::string_view state) override { table_.tell(seat, state); }
  void nudge(int seat) override { table_.nudge(seat); }
  bool read(std::string_view name, uint64_t offset, size_t size, std::vector<uint8_t> &into) override {
    into.clear();
    const Pack::File *file = loaded_ ? pack_.find(name) : nullptr;
    if (!file || offset > file->size) return false;
    return board_.read(pack_path(playing_.name), file->offset + offset, std::min<uint64_t>(size, file->size - offset), into);
  }
  void quit(std::string_view fault) override {
    leaving_ = true;
    fault_ = fault;
  }
  Network network() override { return board_.network(); }
  std::string config_link() override { return board_.config_link(); }
  void factory_reset() override { board_.factory_reset(); }
  const std::vector<Choice> &games() override { return games_; }
  void play(const Choice &game) override { next_ = game; }
  const std::string &fault() override { return fault_; }

  // Finishes with whatever the game was just told: changes game if one was asked for, then
  // draws and shows the screen once, however many times a redraw was asked for.
  void settle() {
    // A game's module is not left, or thrown away, while it is still running: that is why
    // quit() and play() only ask.
    while (leaving_ || !next_.name.empty()) change_game();
    if (!stale_) return;
    stale_ = false;
    game().draw(canvas_);
    board_.show(*frame_);
  }

  void change_game() {
    if (loaded_) {
      board_.log(playing_.title + " has ended");
      loaded_.reset();
      board_.wake_at(Board::never);  // Its wake is not the navigator's.
    }
    leaving_ = false;
    const Choice game = std::move(next_);
    next_ = {};
    stale_ = true;
    if (!game.name.empty() && start(game)) return;

    table_.page("");
    board_.serve(own_pages);
  }

  // Loads a game from its pack and starts it. False, with fault() saying why, if it can't be.
  bool start(const Choice &game) {
    const std::string path = pack_path(game.name);
    std::vector<uint8_t> module;
    const Pack::File *file = open(path, pack_) ? pack_.find("game.wasm") : nullptr;
    if (!file || !board_.read(path, file->offset, file->size, module) || module.size() != file->size) {
      fault_ = "its pack has no game in it";
    } else {
      fault_.clear();
      loaded_ = load_game(std::move(module), fault_);
    }
    if (!loaded_) {
      board_.log(game.title + " couldn't be started: " + fault_);
      return false;
    }

    playing_ = game;
    board_.log(game.title + " is starting");
    table_.page(game.name);
    board_.serve(path);
    loaded_->start(*this);
    return true;
  }

  bool open(const std::string &path, Pack &pack) {
    return pack.open([&](uint64_t offset, size_t size, uint8_t *into) {
      std::vector<uint8_t> bytes;
      if (!board_.read(path, offset, size, bytes) || bytes.size() != size) return false;
      std::copy(bytes.begin(), bytes.end(), into);
      return true;
    });
  }

  // The games on the card: every pack in games/ that has a game and a title in it.
  void look_for_games() {
    games_.clear();
    for (const std::string &file : board_.list("games")) {
      static constexpr std::string_view ending = ".pack";
      if (file.size() <= ending.size() || file.compare(file.size() - ending.size(), ending.size(), ending) != 0) continue;
      const std::string name = file.substr(0, file.size() - ending.size());

      Pack pack;
      std::vector<uint8_t> title;
      const Pack::File *titled = open(pack_path(name), pack) && pack.find("game.wasm") ? pack.find("title") : nullptr;
      if (!titled || !board_.read(pack_path(name), titled->offset, std::min<size_t>(titled->size, 60), title)) {
        board_.log("games/" + file + " is not a game pack, and is left out");
        continue;
      }
      std::string text(title.begin(), title.end());
      text.resize(std::min(text.find('\n'), text.size()));
      games_.push_back({name, text});
    }
  }

  Board &board_;
  Game &navigator_;
  Table table_;
  std::vector<Choice> games_;

  std::unique_ptr<Game> loaded_;  // The game from the card, while one is running.
  Choice playing_;                // Which one it is.
  Pack pack_;                     // Its pack.
  Choice next_;                   // The game asked for with play(), until it is started.
  bool leaving_ = false;          // The running game asked to quit, or failed.
  std::string fault_;

  std::unique_ptr<Frame> frame_ = std::make_unique<Frame>();
  Canvas canvas_{*frame_};
  bool stale_ = false;
};

}  // namespace engine
