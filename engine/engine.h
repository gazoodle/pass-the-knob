// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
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
#include "card.h"
#include "countdown.h"
#include "game.h"
#include "marshal.h"
#include "pack.h"
#include "pads.h"
#include "passing.h"
#include "picture.h"
#include "ready.h"
#include "stopping.h"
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
    // The table comes back from the card (table.h), with its selfies. With nobody at it, the
    // selfies are nobody's.
    if (table_.seats() == 0) faces::clear(board_);
    games_ = card_.games(show_hidden_);
    board_.serve(Card::own_pages);
    navigator_.start(*this);
    stale_ = true;
    settle();
    count_down();  // A table that came back and that nobody returns to empties in its ten minutes.
  }

  // Events.
  void turned(int detents) override {
    if (stopping_) stop_ = detents > 0, stale_ = true, board_.click(Click::tick);
    else if (asked()) answer(false);
    else if (codes_ != Codes::none) codes_ = detents > 0 && board_.network().own ? Codes::second : Codes::first, stale_ = true;
    else if (nudged_) nudged_ = false, stale_ = true;
    else if (waiting_) wait_on();
    else if (passing_ == Table::nobody) game().turned(detents);
    settle();
  }
  void touched(const Touch &touch) override {
    const bool tap = touch.gesture == Gesture::tap || touch.gesture == Gesture::double_tap;
    // A finger that lets go, or is dragged off, before a passed knob's ring has filled has not
    // taken it (passing.h). No game is told of a finger letting go. One still held after
    // taking the knob is not a long hold, which would ask whether to stop the game.
    if ((touch.gesture == Gesture::released || touch.gesture == Gesture::hold_drag) && take_at_ != Board::never) take_at_ = Board::never, stale_ = true, arm();
    if (touch.gesture == Gesture::released) return took_ = false, settle();
    if (touch.gesture == Gesture::long_hold && std::exchange(took_, false)) return;
    if (touch.gesture != Gesture::moving) took_ = false;
    // Stopping the game comes before everything (stopping.h): a long hold asks, on any screen
    // of a game from the card, and then only a tap on "Stop the game" stops it. No game is
    // told a long hold.
    if (stopping_ || touch.gesture == Gesture::long_hold) {
      if (touch.gesture == Gesture::moving) return;
      const bool asks = !stopping_ && loaded_ != nullptr;
      if (stopping_ && tap && stop_) {
        board_.log(playing_.title + " was stopped from the knob");
        quit("");
      }
      stopping_ = asks, stop_ = false, stale_ = true;
      board_.click(tap ? Click::tap : Click::tick);
      return settle();
    }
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
    // While the knob is changing hands it is locked: nothing reaches the game, and only a
    // hold does anything, which starts the ring that takes it (passing.h, woke()).
    if (passing_ == Table::nobody) {
      game().touched(touch);
    } else if (touch.gesture == Gesture::hold && take_at_ == Board::never) {
      take_at_ = board_.now() + take_ms;
      board_.click(Click::tick);
      stale_ = true;
      arm();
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
  void joined(int phone) override {
    table_.joined(phone);
    if (countdown_.running()) board_.send(phone, countdown_.json(board_.now()));
  }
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
  void update_changed() override {
    navigator_.update_changed();
    settle();
  }
  // The board has one wake, which the engine shares between the game and the table.
  void woke() override {
    const uint64_t now = board_.now();
    if (empty_at_ <= now) {
      empty_at_ = Board::never;
      empty_table();
    }
    if (tick_at_ <= now) tick();
    if (pulse_at_ <= now) pulse();
    if (frame_at_ <= now) frame();
    // By the time it was set for, not by due(), which has moved on once that time has come.
    if (role_due_ <= now) table_.time_passed(), stale_ = true;
    if (game_wake_ <= now) {
      game_wake_ = Board::never;
      game().woke();
    }
    // A passed knob's ring is drawn as it fills, and the knob is taken when it is full.
    if (take_at_ != Board::never) {
      stale_ = true;
      if (take_at_ <= now) {
        take_at_ = Board::never;
        took_ = true;
        const int seat = std::exchange(passing_, Table::nobody);
        board_.click(Click::tap);
        board_.log(table_.name(seat) + " has the knob");
        game().passed(seat);
      }
    }
    arm();
    settle();
  }
  void card_changed(std::string_view path) override {
    board_.log("The card has a new " + std::string(path));
    games_ = card_.games(show_hidden_);
    // A game that is running is started again from its new pack, which is what whoever sent
    // it wants to see. The table keeps its seats.
    if (loaded_ && path == Card::pack_path(playing_.name)) next_ = playing_, leaving_ = true;
    navigator_.games_changed();
    if (path == Card::own_pages && !loaded_) board_.serve(Card::own_pages);  // The board looks at it afresh.
    settle();
  }

 private:
  static constexpr uint64_t empty_after_ms = 10 * 60 * 1000;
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
  bool asked() const { return table_.knob_decides() && (!loaded_ || !gated_ || table_.awaited()); }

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
    table_.resume();  // A break that was asked for is over.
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
    // The marshal abandons the game from their phone (owner, 2026-12-15), as a long hold on
    // the knob stops it. Why: a game the table has had enough of must not need the knob.
    if (table_.take_abandon() && loaded_ != nullptr) {
      board_.log(playing_.title + " was abandoned by the marshal");
      stopping_ = false;
      quit("");
    }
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
  void pause() override { table_.pause(Table::nobody); }
  bool paused() override { return table_.paused(); }
  void pass(int seat, std::string_view words) override {
    if (seat >= table_.seats()) return board_.log("The knob was not passed: the game named a seat nobody is in");
    passing_ = std::max(seat, Table::nobody);
    passing_words_ = words;
    take_at_ = Board::never;
    stale_ = true;
    if (seat >= 0) board_.log("The knob is to go to " + table_.name(seat));
  }
  void tell(int seat, std::string_view state) override { table_.tell(seat, state); }
  void nudge(int seat) override { table_.nudge(seat); }
  void countdown(uint64_t begins, uint64_t ends, bool ready) override {
    if (!countdown_.set(begins, ends, ready, board_.now())) return;
    pulse_at_ = felt_ ? countdown_.next_pulse(board_.now()) : Board::never;
    tick(), frame();
  }
  void clock_felt(bool felt) override {
    felt_ = felt;
    pulse_at_ = felt_ ? countdown_.next_pulse(board_.now()) : Board::never;
    arm();
  }
  // The time running down is felt on the knob, faster towards its end, which is a tap
  // (Countdown::next_pulse()).
  void pulse() {
    board_.click(pulse_at_ >= countdown_.ends() ? Click::tap : Click::tick);
    pulse_at_ = felt_ ? countdown_.next_pulse(board_.now()) : Board::never;
    arm();
  }
  // Every page is told the game's time, and the next second of it is waited for. Each second
  // of a Get Ready is felt, and so is its "Go".
  void tick() {
    const uint64_t now = board_.now();
    table_.everyone(countdown_.json(now));
    tick_at_ = countdown_.next(now);
    if (countdown_.count(now)) board_.click(Click::tick), went_ = false;
    else if (countdown_.go(now) && !std::exchange(went_, true)) board_.click(Click::tap);
    arm();
  }
  // The Get Ready's wheel is drawn as it turns (ready.h), and the game's screen after its "Go".
  void frame() {
    const uint64_t next = countdown_.next_frame(board_.now());
    if (frame_at_ != Board::never || next != Board::never) stale_ = true;
    frame_at_ = next;
    arm();
  }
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
    return board_.read(Card::pack_path(playing_.name), file->offset + offset, std::min<uint64_t>(size, file->size - offset), into);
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
  bool picture(std::string_view game, std::vector<uint8_t> &into) override { return card_.picture(game, into); }
  std::string welcome_words() override { return card_.welcome_words(); }
  bool accepted() override { return card_.accepted(); }
  bool accept() override { return card_.accept(); }
  bool welcome_bare() override { return card_.welcome_bare(); }
  std::vector<std::string> dev_pictures() override { return card_.dev_pictures(); }
  std::string config_link() override { return board_.config_link(); }
  About about() override { return board_.about(); }
  void factory_reset() override { board_.factory_reset(); }
  Update update() override { return board_.update(); }
  void look_for_update() override { board_.look_for_update(); }
  void install_update() override { board_.install_update(); }
  const std::vector<Choice> &games() override { return games_; }
  bool welcome_picture(std::vector<uint8_t> &into) override { return card_.screen_at(welcome_art_path, into); }
  bool dev_picture(const std::string &name, std::vector<uint8_t> &into) override { return card_.screen_at(std::string(dev_folder) + "/" + name, into); }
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
    // An asking for the marshal's role has times of its own to be woken at (role.h).
    if (std::exchange(role_due_, table_.due()) != table_.due()) arm();
    if (!stale_) return;
    stale_ = false;
    if (stopping_) draw_stopping(canvas_, playing_.title, stop_);
    else if (asked()) draw_asking(canvas_, table_.name(table_.asking()));
    else if (codes_ != Codes::none) {
      const bool second = codes_ == Codes::second || !board_.network().own;
      draw_joining(canvas_, board_.network(), second, second ? "Tap when they are in" : "Twist for the next code");
    }
    else if (waiting_ || nudged_) draw_waiting(canvas_, waited_for(), waiting_);
    else if (const uint64_t now = board_.now(); countdown_.count(now) || countdown_.go(now)) {
      // The number is at its largest for the first fifth of each of its seconds.
      const bool pulse = countdown_.count(now) && countdown_.next(now) - now > 800;
      draw_ready(canvas_, countdown_.count(now), countdown_.left(now), pulse);
    }
    else if (passing_ == Table::nobody) game().draw(canvas_);
    else draw_passing(canvas_, table_.name(passing_), passing_words_, take_at_ == Board::never ? 0 : 1000 - static_cast<int>(std::min<uint64_t>(take_at_ - std::min(take_at_, board_.now()), take_ms) * 1000 / take_ms));
    board_.show(*frame_);
  }

  void change_game() {
    if (loaded_) {
      board_.log(playing_.title + " has ended");
      loaded_.reset();
      passing_ = Table::nobody;
      take_at_ = Board::never;
      codes_ = Codes::none;
      waiting_ = nudged_ = stopping_ = false;
      gated_ = false;
      scores_.forget_game();
      game_wake_ = Board::never;  // Its wake is not the navigator's.
      felt_ = true;  // The next game's time is felt unless it says not.
      countdown(0, 0, false);
      arm();
    }
    leaving_ = false;
    const Choice game = std::move(next_);
    next_ = {};
    stale_ = true;
    if (!game.name.empty() && start(game)) return;

    table_.page("");
    board_.serve(Card::own_pages);
    // The table may have changed while the game ran, and the phones were told only the game's.
    count_down();
    navigator_.table_changed();
  }

  void arm() {
    const uint64_t ring = take_at_ == Board::never ? Board::never : std::min(take_at_, board_.now() + take_frame_ms);
    board_.wake_at(std::min({game_wake_, empty_at_, tick_at_, frame_at_, pulse_at_, table_.due(), ring}));
  }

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
  // navigator hears of phones: a game from the card is told of seats. It hears of big screens
  // too, because its round leaves out the joining codes while one shows them.
  void phones_changed() {
    const int phones = table_.phones(), big_screens = table_.big_screens();
    const bool screens = std::exchange(big_screens_, big_screens) != big_screens;
    if (std::exchange(phones_, phones) != phones) {
      empty_at_ = Board::never;
      count_down();
      arm();
    } else if (!screens) {
      return;
    }
    if (!loaded_) navigator_.table_changed();
  }

  // The names of those a go-ahead waits for, with commas between.
  std::string waited_for() {
    std::string names;
    for (const int seat : table_.waiting()) names += (names.empty() ? "" : ", ") + table_.name(seat);
    return names;
  }


  // Loads a game from its pack and starts it. False, with fault() saying why, if it can't be.
  bool start(const Choice &game) {
    const std::string path = Card::pack_path(game.name);
    std::vector<uint8_t> module;
    std::string detail;  // More for the log than the knob's screen has room for.
    const Pack::File *file = card_.open(path, pack_) ? pack_.find("game.wasm") : nullptr;
    if (!file || !board_.read(path, file->offset, file->size, module) || module.size() != file->size) {
      fault_ = "its pack has no game in it";
    } else {
      fault_.clear();
      const auto sum = [](const std::vector<uint8_t> &bytes) { return static_cast<unsigned>(faces::sum({reinterpret_cast<const char *>(bytes.data()), bytes.size()})); };
      const unsigned size = module.size(), first = sum(module);
      loaded_ = load_game(std::move(module), fault_);
      // A module that won't load is read again, only for the log to say whether the card gave
      // the same bytes twice. On 2026-12-16 a game was refused twice as malformed and started
      // at the third tap, with nothing to say whether the card or the memory was at fault.
      std::vector<uint8_t> again;
      if (!loaded_ && board_.read(path, file->offset, file->size, again)) {
        char sums[112];
        std::snprintf(sums, sizeof sums, ". Its %u bytes summed to %08x, and read again %u summed to %08x", size, first, static_cast<unsigned>(again.size()), sum(again));
        detail = sums;
      }
    }
    if (!loaded_) {
      board_.log(game.title + " couldn't be started: " + fault_ + detail);
      return false;
    }

    playing_ = game;
    board_.log(game.title + " is starting");
    table_.page(game.name);
    board_.serve(path);
    loaded_->start(*this);
    return true;
  }




  Board &board_;
  Game &navigator_;
  const bool show_hidden_;
  Card card_{board_};
  Table table_;
  PadsAsKnob as_knob_;
  Scores scores_;
  std::vector<Choice> games_;

  std::unique_ptr<Game> loaded_;  // The game from the card, while one is running.
  Choice playing_;                // Which one it is.
  Pack pack_;                     // Its pack.
  Choice next_;                   // The game asked for with play(), until it is started.
  bool leaving_ = false;          // The running game asked to quit, or failed.
  bool stopping_ = false;         // Whether to stop the game is asked on the screen (stopping.h).
  bool stop_ = false;             // And "Stop the game" is the choice a tap would make.
  int passing_ = Table::nobody;   // The seat the knob is being passed to, at the game's asking.
  std::string passing_words_;     // The game's line for that screen.
  uint64_t take_at_ = Board::never;  // When the ring that takes a passed knob will be full, while a finger holds.
  bool took_ = false;             // The finger that took it is still down.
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
  Countdown countdown_;                // The game's time, if it is running one.
  uint64_t tick_at_ = Board::never;    // When the pages are next told it.
  uint64_t frame_at_ = Board::never;   // When its Get Ready is next drawn, while it has one.
  bool went_ = false;                  // Its "Go" has been felt.
  uint64_t pulse_at_ = Board::never;   // When its running down is next felt on the knob.
  bool felt_ = true;                   // The game has not said that its time isn't to be felt.
  uint64_t role_due_ = Board::never;   // The table's time that the wake was last set for.
  uint64_t empty_at_ = Board::never;   // When the table empties, if no phone comes first.
  int phones_ = 0;                     // Table::phones() when it was last looked at.
  int big_screens_ = 0;                // And Table::big_screens(), which the navigator's round follows.
};

}  // namespace engine
