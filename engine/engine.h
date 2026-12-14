// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The engine: it listens to the board, keeps the table, runs one game at a time, and owns the
// frame the game draws on. The game is the navigator, which is given to it and compiled into
// the firmware, until the navigator asks for a game from the card. That one runs until it
// quits or fails, and then the navigator is running again, where it left off.
//
// The card holds a pack for each game (pack.h, storage/README.md) in games/, the console's
// own pages in console.pack, and the welcome the knob was given in welcome/.
//
// The table empties by itself once no phone has had a page open for ten minutes, so that
// people who have gone home stop counting, and the knob is back where it started. The
// evening's scores (scores.h) go with it. It never
// empties under a game from the card: the time starts again when that game ends.
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <memory>
#include <utility>
#include "board.h"
#include "game.h"
#include "pack.h"
#include "passing.h"
#include "picture.h"
#include "table.h"
#include "wasm_game.h"

namespace engine {

class Engine : public Events, private Console {
 public:
  // The board and the navigator outlast the engine. A game whose pack has a `hidden` file is
  // on the card and not offered, except by an engine that shows them, as the simulator's does:
  // that is where a game not fit to play yet is worked on.
  Engine(Board &board, Game &navigator, bool show_hidden = false)
      : board_(board), navigator_(navigator), show_hidden_(show_hidden), table_(board) {
    board_.listen(*this);
    look_for_games();
    board_.serve(own_pages);
    navigator_.start(*this);
    stale_ = true;
    settle();
  }

  // Events.
  void turned(int detents) override {
    if (passing_ == Table::nobody) game().turned(detents);
    settle();
  }
  void touched(const Touch &touch) override {
    // While the knob is changing hands, a tap says it has, and nothing else reaches the game
    // but a hold, which is how a game is left.
    const bool tap = touch.gesture == Gesture::tap || touch.gesture == Gesture::double_tap;
    if (passing_ == Table::nobody || touch.gesture == Gesture::hold) {
      game().touched(touch);
    } else if (tap) {
      const int seat = std::exchange(passing_, Table::nobody);
      board_.click(Click::tap);
      board_.log(table_.name(seat) + " has the knob");
      stale_ = true;
      game().passed(seat);
    }
    settle();
  }
  void joined(int phone) override { table_.joined(phone); }
  void said(int phone, std::string_view message) override {
    table_.said(phone, message, game());
    phones_changed();  // It may have said hello, which is when it starts to count.
    settle();
  }
  void gone(int phone) override {
    table_.gone(phone);
    phones_changed();
    settle();
  }
  void network_changed() override {
    navigator_.network_changed();
    settle();
  }
  // The board has one wake, which the engine shares between the game and the table.
  void woke() override {
    const uint64_t now = board_.now();
    if (empty_at_ <= now) {
      empty_at_ = Board::never;
      empty_table();
    }
    if (game_wake_ <= now) {
      game_wake_ = Board::never;
      game().woke();
    }
    arm();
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

  // A file on the card that is one whole screen. False, with nothing, if it is anything else.
  bool screen_at(const std::string &path, std::vector<uint8_t> &into) {
    // One byte more than a picture, to see whether there is more. An empty file is how a
    // picture is taken away again.
    if (board_.read(path, 0, picture_bytes + 1, into) && into.size() == picture_bytes) return true;
    if (!into.empty()) board_.log("The picture in " + path + " is not a whole screen, and is left out");
    into.clear();
    return false;
  }
  static constexpr uint64_t empty_after_ms = 10 * 60 * 1000;
  static std::string pack_path(const std::string &name) { return "games/" + name + ".pack"; }
  // Where the game that is running keeps a file. A game arrives over the air, so the name it
  // gives is checked, and so is how much it asks to keep.
  static constexpr size_t most_kept = 256 * 1024;
  static bool plain(std::string_view name) {
    return !name.empty() && name.size() <= 40 && std::all_of(name.begin(), name.end(), [](unsigned char letter) {
      return std::isalnum(letter) || letter == '-' || letter == '_';
    });
  }
  std::string kept_path(std::string_view name) const {
    return std::string(state_folder) + "/" + playing_.name + "/" + std::string(name);
  }

  Game &game() { return loaded_ ? *loaded_ : navigator_; }

  // Console.
  void redraw() override { stale_ = true; }
  void click(Click click) override { board_.click(click); }
  void log(std::string_view sentence) override { board_.log(sentence); }
  uint64_t now() override { return board_.now(); }
  void wake_at(uint64_t time) override {
    game_wake_ = time;
    arm();
  }
  uint32_t random() override { return board_.random(); }
  int seats() override { return table_.seats(); }
  std::string seat_name(int seat) override { return table_.name(seat); }
  int seat_age(int seat) override { return table_.age(seat); }
  bool seat_present(int seat) override { return table_.present(seat); }
  void pass(int seat) override {
    if (seat >= table_.seats()) return board_.log("The knob was not passed: the game named a seat nobody is in");
    passing_ = std::max(seat, Table::nobody);
    stale_ = true;
    if (seat >= 0) board_.log("The knob is to go to " + table_.name(seat));
  }
  void tell(int seat, std::string_view state) override { table_.tell(seat, state); }
  void nudge(int seat) override { table_.nudge(seat); }
  std::string knob_name() override { return table_.knob_name(); }
  void score(int who, std::string_view name, int points) override {
    // A game arrives over the air, so what it reports is checked. A name that isn't UTF-8
    // would close every phone's connection when it was told to them.
    const bool seat = who >= 0 && who < table_.seats();
    const bool made_up = who == Scores::spare && !name.empty() && name.size() <= Table::longest_name && Table::utf8(name);
    if (!seat && who != Scores::knob && !made_up) return board_.log("A score was left off the leaderboard: it was for nobody the knob knows");
    scores_.score(who, seat ? table_.name(who) : who == Scores::knob ? table_.knob_name() : std::string(name), points);
  }
  void score_pair(int one, int other, int points) override {
    const int seats = table_.seats();
    if (one < 0 || other < 0 || one >= seats || other >= seats || one == other) return board_.log("A pair's score was left off the leaderboard: they are not two seats");
    scores_.score_pair(one, table_.name(one), other, table_.name(other), points);
  }
  void scored(bool final) override {
    scores_.scored(final);
    if (final) board_.log(playing_.title + " is over, and its medals are given");
  }
  const Scores &scores() override { return scores_; }
  bool read(std::string_view name, uint64_t offset, size_t size, std::vector<uint8_t> &into) override {
    into.clear();
    const Pack::File *file = loaded_ ? pack_.find(name) : nullptr;
    if (!file || offset > file->size) return false;
    return board_.read(pack_path(playing_.name), file->offset + offset, std::min<uint64_t>(size, file->size - offset), into);
  }
  bool save(std::string_view name, std::string_view bytes) override {
    return loaded_ && plain(name) && bytes.size() <= most_kept && board_.write(kept_path(name), bytes);
  }
  bool load(std::string_view name, uint64_t offset, size_t size, std::vector<uint8_t> &into) override {
    into.clear();
    return loaded_ && plain(name) && board_.read(kept_path(name), offset, size, into);
  }
  void quit(std::string_view fault) override {
    leaving_ = true;
    fault_ = fault;
  }
  Network network() override { return board_.network(); }
  std::string config_link() override { return board_.config_link(); }
  About about() override { return board_.about(); }
  void factory_reset() override { board_.factory_reset(); }
  const std::vector<Choice> &games() override { return games_; }
  bool picture(std::string_view game, std::vector<uint8_t> &into) override {
    into.clear();
    const std::string path = game.empty() ? own_pages : pack_path(std::string(game));
    Pack pack;
    const Pack::File *art = open(path, pack) ? pack.find("art") : nullptr;
    if (!art) return false;
    if (art->size == picture_bytes && board_.read(path, art->offset, art->size, into) && into.size() == picture_bytes) return true;

    board_.log("The picture in " + path + " is not a whole screen, and is left out");
    into.clear();
    return false;
  }
  std::string welcome_words() override {
    std::vector<uint8_t> bytes;
    if (!board_.read(welcome_words_path, 0, longest_welcome, bytes)) return "";
    std::string words = trimmed(std::string(bytes.begin(), bytes.end()));
    std::replace(words.begin(), words.end(), '\n', ' ');
    return words;
  }
  bool accepted() override {
    std::vector<uint8_t> bytes;
    return board_.read(accepted_path, 0, 1, bytes) && !bytes.empty();
  }
  bool accept() override { return board_.write(accepted_path, "1"); }
  bool welcome_bare() override {
    std::vector<uint8_t> bytes;
    return board_.read(welcome_bare_path, 0, 1, bytes) && !bytes.empty();
  }
  bool welcome_picture(std::vector<uint8_t> &into) override { return screen_at(welcome_art_path, into); }
  std::vector<std::string> dev_pictures() override {
    // An empty file is a picture that was taken away, as with the welcome's.
    // ponytail: the empty files stay on the card. Delete them when a board can delete a file.
    std::vector<std::string> names;
    std::vector<uint8_t> first;
    for (const std::string &name : board_.list(dev_folder))
      if (board_.read(std::string(dev_folder) + "/" + name, 0, 1, first) && !first.empty()) names.push_back(name);
    return names;
  }
  bool dev_picture(const std::string &name, std::vector<uint8_t> &into) override { return screen_at(std::string(dev_folder) + "/" + name, into); }
  int phones() override { return table_.phones(); }
  void play(const Choice &game) override { next_ = game; }
  const std::string &fault() override { return fault_; }

  // Finishes with whatever the game was just told: changes game if one was asked for, then
  // draws and shows the screen once, however many times a redraw was asked for.
  void settle() {
    // A game's module is not left, or thrown away, while it is still running: that is why
    // quit() and play() only ask.
    while (leaving_ || !next_.name.empty()) change_game();
    if (scores_.take_changed()) table_.leaderboard(scores_.json());
    if (!stale_) return;
    stale_ = false;
    if (passing_ == Table::nobody) game().draw(canvas_);
    else draw_passing(canvas_, table_.name(passing_));
    board_.show(*frame_);
  }

  void change_game() {
    if (loaded_) {
      board_.log(playing_.title + " has ended");
      loaded_.reset();
      passing_ = Table::nobody;
      scores_.forget_game();
      game_wake_ = Board::never;  // Its wake is not the navigator's.
      arm();
    }
    leaving_ = false;
    const Choice game = std::move(next_);
    next_ = {};
    stale_ = true;
    if (!game.name.empty() && start(game)) return;

    table_.page("");
    board_.serve(own_pages);
    // The table may have changed while the game ran, and the phones were told only the game's.
    count_down();
    navigator_.table_changed();
  }

  void arm() { board_.wake_at(std::min(game_wake_, empty_at_)); }

  // Starts the ten minutes after which the table empties, if nobody has a page open.
  void count_down() {
    if (table_.phones() > 0 || table_.seats() == 0) return;
    empty_at_ = board_.now() + empty_after_ms;
    arm();
  }

  void empty_table() {
    if (loaded_ || table_.seats() == 0) return;  // A game's end starts the time again.
    board_.log("The table is emptied: nobody has had a page open for ten minutes");
    table_.empty();
    scores_.forget_evening();
    navigator_.table_changed();
  }

  // The phones with a page open may have changed in number (table.h says which count). The
  // table's ten minutes stop while there is one and start when the last goes. Only the
  // navigator hears of phones: a game from the card is told of seats.
  void phones_changed() {
    const int phones = table_.phones();
    if (std::exchange(phones_, phones) == phones) return;
    empty_at_ = Board::never;
    count_down();
    arm();
    if (!loaded_) navigator_.table_changed();
  }

  static std::string trimmed(std::string text) {
    text.erase(text.find_last_not_of(" \r\n") + 1);
    return text;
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
      Choice game;
      game.name = name;
      if (open(pack_path(name), pack) && pack.find("game.wasm")) game.title = words(name, pack, "title", 60);
      game.title.resize(std::min(game.title.find('\n'), game.title.size()));
      if (game.title.empty()) {
        board_.log("games/" + file + " is not a game pack, and is left out");
        continue;
      }
      if (pack.find("hidden") && !show_hidden_) {
        board_.log("games/" + file + " is hidden, and is left out");
        continue;
      }

      game.description = words(name, pack, "description", 160);
      std::replace(game.description.begin(), game.description.end(), '\n', ' ');
      const std::string players = words(name, pack, "players", 12);
      const int read = std::sscanf(players.c_str(), "%d-%d", &game.fewest, &game.most);
      if (read == 1) game.most = game.fewest;
      if (read < 1 || game.fewest < 0 || game.most < game.fewest) {
        if (!players.empty()) board_.log("games/" + file + " says who it is for in a way the knob can't read: " + players);
        game.fewest = 0, game.most = -1;
      }
      games_.push_back(std::move(game));
    }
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
  Game &navigator_;
  const bool show_hidden_;
  Table table_;
  Scores scores_;
  std::vector<Choice> games_;

  std::unique_ptr<Game> loaded_;  // The game from the card, while one is running.
  Choice playing_;                // Which one it is.
  Pack pack_;                     // Its pack.
  Choice next_;                   // The game asked for with play(), until it is started.
  bool leaving_ = false;          // The running game asked to quit, or failed.
  int passing_ = Table::nobody;   // The seat the knob is being passed to, at the game's asking.
  std::string fault_;

  std::unique_ptr<Frame> frame_ = std::make_unique<Frame>();
  Canvas canvas_{*frame_};
  bool stale_ = false;

  uint64_t game_wake_ = Board::never;  // The wake the game asked for.
  uint64_t empty_at_ = Board::never;   // When the table empties, if no phone comes first.
  int phones_ = 0;                     // Table::phones() when it was last looked at.
};

}  // namespace engine
