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
//
// Two screens are the engine's own, over whatever game is running (marshal.h). While someone
// waits to be made the marshal (table.h), the knob asks: a tap agrees, and a twist or any
// other touch refuses. And the marshal may ask for the joining codes, which stay until a tap.
//
// A game that is waiting to move on asks for a go-ahead (Console::go_ahead(), table.h). The
// marshal gives it on their phone. With no marshal there, a tap on the knob gives it, and
// that tap is the engine's: if it comes before everyone is ready the knob says who is not,
// and a second tap goes anyway. With a marshal there, the tap does nothing.
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <limits>
#include <memory>
#include <utility>
#include "board.h"
#include "game.h"
#include "marshal.h"
#include "pack.h"
#include "pads.h"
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
    // ponytail: the table is only in memory, so after a restart nobody's selfie is anyone's.
    // Keep them once a knob that lost its power offers to carry on (BACKLOG.md).
    faces::clear(board_);
    look_for_games();
    board_.serve(own_pages);
    navigator_.start(*this);
    stale_ = true;
    settle();
  }

  // Events.
  void turned(int detents) override {
    if (asked()) answer(false);
    else if (codes_ != Codes::none) codes_ = detents > 0 && board_.network().own ? Codes::second : Codes::first, stale_ = true;
    else if (nudged_) nudged_ = false, stale_ = true;
    else if (waiting_) wait_on();
    else if (passing_ == Table::nobody) game().turned(detents);
    settle();
  }
  void touched(const Touch &touch) override {
    const bool tap = touch.gesture == Gesture::tap || touch.gesture == Gesture::double_tap;
    // The engine's own screens come first. A drag's movements are not an answer: the swipe
    // that ends it is.
    if (asked() || codes_ != Codes::none || waiting_ || nudged_) {
      if (touch.gesture == Gesture::moving) return;
      if (asked()) answer(tap);
      else if (nudged_) nudged_ = false, stale_ = true;
      else if (codes_ != Codes::none && tap) codes_ = Codes::none, stale_ = true, board_.click(Click::tap);
      else if (waiting_ && tap) give_go(true);
      else if (waiting_) wait_on();
      return settle();
    }
    // A tap while the game waits for a go-ahead is the knob giving it, if no marshal is there
    // to, and is nothing if one is. The game hears of neither.
    if (tap && table_.awaited() && passing_ == Table::nobody) {
      if (table_.marshalled()) board_.click(Click::tick), board_.log("The knob was tapped, and the go-ahead is the marshal's to give");
      else give_go(true);
      return settle();
    }
    // While the knob is changing hands, a tap says it has, and nothing else reaches the game
    // but a hold, which is how a game is left.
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
  // A controller the marshal gave to a seat plays as that seat in a game that takes
  // controllers, while the game's own screen is up. Otherwise it works the knob (pads.h).
  void pad(int controller, const Pad &now) override {
    table_.pad_seen(controller, now.connected);
    const int seat = table_.seat_with_pad(controller);
    const bool engine_screen = asked() || codes_ != Codes::none || waiting_ || nudged_ || passing_ != Table::nobody;
    if (seat != Table::nobody && !engine_screen && game().pad(seat, now)) {
      as_knob_.remember(controller, now);
      return settle();
    }
    as_knob_.changed(controller, now, *this);
  }
  void joined(int phone) override { table_.joined(phone); }
  void said(int phone, std::string_view message) override {
    const int marshal = table_.marshal(), asking = table_.asking();
    table_.said(phone, message, game());
    table_heard(marshal, asking);
    phones_changed();  // It may have said hello, which is when it starts to count.
    settle();
  }
  void gone(int phone) override {
    table_.gone(phone);
    if (table_.awaited()) stale_ = true;  // Whose go-ahead it is may have changed, which the game's screen says.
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

  // Whether the question of who is to be the marshal is on the screen. In a game that asks for
  // go-aheads it waits for the next of them, so that it never comes up in the middle of a race
  // or a turn: on 2026-12-14 a playtest's seven-year-old was asked mid-race and tapped it
  // away. A game that asks for none, such as Yule, has no such pauses, and is asked at once.
  bool asked() const { return table_.asking() != Table::nobody && (!loaded_ || !gated_ || table_.awaited()); }

  // The knob's answer to whoever waits to be made the marshal.
  void answer(bool agreed) {
    const int marshal = table_.marshal(), asking = table_.asking();
    board_.click(agreed ? Click::tap : Click::tick);
    table_.answer(agreed);
    table_heard(marshal, asking);
  }

  // The go-ahead the game waits for, from the knob or from the marshal's phone. Given before
  // everyone is ready, it is a warning the first time, and the knob's screen says who is not:
  // whoever holds it may be one of them, looking at the knob and not at their phone.
  void give_go(bool by_knob) {
    if (table_.warn()) {
      waiting_ = by_knob, nudged_ = !by_knob;
      stale_ = true;
      board_.click(Click::tick);
      return board_.log("\"" + table_.awaited_for() + "\" was asked for before everyone was ready, so they were nudged");
    }
    waiting_ = nudged_ = false;
    stale_ = true;
    board_.click(Click::tap);
    board_.log("\"" + table_.awaited_for() + "\": the go-ahead was given by " + (by_knob ? "a tap on the knob" : "the marshal"));
    game().go();
  }

  // The knob's warning is put away without the go-ahead.
  void wait_on() {
    waiting_ = false;
    stale_ = true;
    table_.relent();
    board_.click(Click::tick);
  }

  // The table has heard something that may be for the engine as well: the marshal's doings,
  // and who the marshal is, which were as given before it.
  void table_heard(int marshal, int asking) {
    const int unseated = table_.take_unseated();
    if (unseated != Table::nobody) scores_.unseated(unseated);
    const int renamed = table_.take_renamed();
    if (renamed != Table::nobody) scores_.renamed(renamed, table_.name(renamed));
    if (table_.take_go() && table_.awaited()) give_go(false);
    if (table_.take_back()) {
      const bool went = game().back();
      board_.log(went ? "The marshal took the game back a step" : "The marshal asked for a step back, and the game can't go back from here");
      stale_ = true;
    }
    if (table_.awaited()) stale_ = true;  // Whose go-ahead it is may have changed, which the game's screen says.
    if (waited_for().empty()) nudged_ = false;
    const bool codes = table_.take_codes();
    if (codes) {
      codes_ = Codes::first;
      board_.log("Showing the joining codes, because the marshal asked for them");
    }
    if (!codes && unseated == Table::nobody && marshal == table_.marshal() && asking == table_.asking()) return;

    stale_ = true;
    // The navigator tells the marshal what may be picked, and counts the seats.
    if (!loaded_) navigator_.table_changed();
  }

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
  int marshal() override { return table_.marshal(); }
  void go_ahead(std::string_view what, bool everyone, bool back) override {
    // A game arrives over the air, so what it asks the phones to show is checked.
    if (what.size() > 40 || !words::utf8(what)) return board_.log("A go-ahead was not asked for: the knob can't show what it is for");
    if (what != table_.awaited_for()) waiting_ = nudged_ = false;
    if (!what.empty()) gated_ = true;
    const bool was = asked();
    table_.go_ahead(what, everyone, back);
    if (asked() != was) stale_ = true;  // The marshal's question comes up at a go-ahead (asked()).
  }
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
    const bool made_up = who == Scores::spare && !name.empty() && words::utf8(name) && words::letters(name) <= Table::longest_name;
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
  int unnamed() override { return table_.unnamed(); }
  int big_screens() override { return table_.big_screens(); }
  std::vector<std::string> away() override {
    std::vector<std::string> names;
    for (int seat = 0; seat < table_.seats(); ++seat)
      if (table_.away(seat)) names.push_back(table_.name(seat));
    return names;
  }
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
    if (asked()) draw_asking(canvas_, table_.name(table_.asking()));
    else if (codes_ != Codes::none) {
      const bool second = codes_ == Codes::second || !board_.network().own;
      draw_joining(canvas_, board_.network(), second, second ? "Tap when they are in" : "Twist for the next code");
    }
    else if (waiting_ || nudged_) draw_waiting(canvas_, waited_for(), waiting_);
    else if (passing_ == Table::nobody) game().draw(canvas_);
    else draw_passing(canvas_, table_.name(passing_));
    board_.show(*frame_);
  }

  void change_game() {
    if (loaded_) {
      board_.log(playing_.title + " has ended");
      loaded_.reset();
      passing_ = Table::nobody;
      codes_ = Codes::none;
      waiting_ = nudged_ = false;
      gated_ = false;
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

  // The names of those a go-ahead waits for, with commas between.
  std::string waited_for() {
    std::string names;
    for (const int seat : table_.waiting()) names += (names.empty() ? "" : ", ") + table_.name(seat);
    return names;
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

  // The games on the card: every pack in games/ that has a game and a title in it, in the
  // order their `order` files give, lowest first. A pack with none comes after those with
  // one, and packs of the same order keep the card's alphabetical order of their files.
  void look_for_games() {
    games_.clear();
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

      const std::string order = words(name, pack, "order", 12);
      int place = std::numeric_limits<int>::max();
      if (!order.empty() && std::sscanf(order.c_str(), "%d", &place) != 1) {
        board_.log("games/" + file + " gives its place in an order the knob can't read: " + order);
        place = std::numeric_limits<int>::max();
      }
      found.emplace_back(place, std::move(game));
    }

    std::stable_sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    for (auto &[place, game] : found) games_.push_back(std::move(game));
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
  PadsAsKnob as_knob_;
  Scores scores_;
  std::vector<Choice> games_;

  std::unique_ptr<Game> loaded_;  // The game from the card, while one is running.
  Choice playing_;                // Which one it is.
  Pack pack_;                     // Its pack.
  Choice next_;                   // The game asked for with play(), until it is started.
  bool leaving_ = false;          // The running game asked to quit, or failed.
  int passing_ = Table::nobody;   // The seat the knob is being passed to, at the game's asking.
  bool gated_ = false;            // The game that is running has asked for a go-ahead (asked()).
  // The joining codes are showing, at the marshal's asking: the first, or the page's after the
  // Wi-Fi's on the knob's own Wi-Fi.
  enum class Codes { none, first, second };
  Codes codes_ = Codes::none;
  bool waiting_ = false;          // The knob gave a go-ahead too soon, and says who is not ready.
  bool nudged_ = false;           // The marshal did, and the knob says who until it is touched.
  std::string fault_;

  std::unique_ptr<Frame> frame_ = std::make_unique<Frame>();
  Canvas canvas_{*frame_};
  bool stale_ = false;

  uint64_t game_wake_ = Board::never;  // The wake the game asked for.
  uint64_t empty_at_ = Board::never;   // When the table empties, if no phone comes first.
  int phones_ = 0;                     // Table::phones() when it was last looked at.
};

}  // namespace engine
