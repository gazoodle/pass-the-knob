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
#include "film.h"
#include "game.h"
#include "marshal.h"
#include "pack.h"
#include "pads.h"
#include "passing.h"
#include "picture.h"
#include "ready.h"
#include "power.h"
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
    returned_ = table_.seats() > 0;
    if (returned_) board_.log("Asking whether the table that came back is still here");
    games_ = card_.games(show_hidden_);
    board_.serve(Card::own_pages);
    navigator_.start(*this);
    stale_ = true;
    settle();
    count_down();  // A table that came back and that nobody returns to empties in its ten minutes.
  }

  // Events.
  void intro_finished() override {
    navigator_.intro_finished();
    settle();
  }

  void turned(int detents) override {
    if (steam_turn(detents)) return;
    if (stopping_) stop_ = detents > 0, stale_ = true, board_.click(Click::tick);
    else if (low_shown()) board_.click(Click::tick);  // Only a tap puts the warning away.
    else if (returned_) clear_ = detents > 0, stale_ = true, board_.click(Click::tick);
    else if (asked()) answer(false);
    else if (codes_ != Codes::none) codes_ = detents > 0 && board_.network().own ? Codes::second : Codes::first, stale_ = true;
    else if (nudged_) nudged_ = false, stale_ = true;
    else if (waiting_) wait_on();
    else if (passing_ == Table::nobody) game().turned(detents);
    settle();
  }
  void touched(const Touch &touch) override;
  // A controller the marshal gave to a seat plays as that seat in a game that takes
  // controllers, while the game's own screen is up. Otherwise it works the knob (pads.h).
  void pad(int controller, const Pad &now) override {
    table_.pad_seen(controller, now.connected);
    const int seat = table_.seat_with_pad(controller);
    const bool engine_screen = low_shown() || returned_ || asked() || codes_ != Codes::none || waiting_ || nudged_ || passing_ != Table::nobody;
    if (seat != Table::nobody && !engine_screen && game().pad(seat, now)) {
      as_knob_.remember(controller, now);
      return settle();
    }
    as_knob_.changed(controller, now, *this);
  }
  void joined(int phone) override {
    table_.joined(phone);
    if (countdown_.running()) board_.send(phone, countdown_.json(board_.now()));
    if (power_.source != Power::Source::unknown) board_.send(phone, power_json(power_));
  }
  void said(int phone, std::string_view message) override {
    if (message.substr(0, 5) == "time ") return clock(message.substr(5));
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
  // The battery's last bar, and then its emptying, are each warned of once (power.h). Every
  // page is told the power, which the marshal's controls show.
  void power(const Power &now) override {
    const int bars = now.source == Power::Source::battery ? now.bars : 4;
    if (bars < std::min(bars_, 2)) {
      low_ = true;
      board_.log("The knob warns that its battery is low: " + power_words(now));
      // A game with breaks takes one at its next fair place, and the warning is shown there
      // (low_shown()): Trivia has no go-ahead between its questions (owner, 2026-12-20).
      if (loaded_) table_.pause(Table::nobody);
    }
    else if (bars >= 2) low_ = false;
    bars_ = bars, power_ = now, stale_ = true;
    table_.everyone(power_json(now));
    settle();
  }
  // The board has one wake, which the engine shares between the game and the table.
  void woke() override;
  void card_changed(std::string_view path) override {
    board_.log("The card has a new " + std::string(path));
    games_ = card_.games(show_hidden_);
    if (path == Card::own_pages) film_.forget();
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

  // Whether the battery's warning is on the screen. In a game it waits for the next go-ahead,
  // so that it never comes up in the middle of a race or a question (owner, 2026-12-20). An
  // empty battery doesn't wait. A game that asks for no go-ahead and takes no break, as Yule
  // is, is not interrupted until then: the marshal's phone says it meanwhile.
  bool low_shown() const { return low_ && (power_.bars <= 0 || !loaded_ || table_.awaited()); }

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
  void give_go(bool by_knob);

  // The knob's warning is put away without the go-ahead.
  void wait_on() {
    waiting_ = false;
    stale_ = true;
    table_.relent();
    board_.click(Click::tick);
  }

  // The table has heard something that may be for the engine as well: the marshal's doings,
  // and who the marshal is, which were as given before it.
  void table_heard(int marshal, int asking);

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
    // The seconds grow in the hand, from a tick to a tap, and "Go" is a buzz.
    if (const int count = countdown_.count(now)) board_.click(count > 3 ? Click::tick : count > 1 ? Click::firm : Click::tap), went_ = false;
    else if (countdown_.go(now) && !std::exchange(went_, true)) {
      board_.click(Click::buzz);
      if (const int shown = film_.take_shown()) board_.log("The countdown's film showed " + std::to_string(shown) + " frames");
    }
    arm();
  }
  // The Get Ready's wheel is drawn as it turns (ready.h), and the game's screen after its "Go".
  void frame() {
    const uint64_t next = countdown_.next_frame(board_.now(), film_.have(board_, card_));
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
    if (!final) return;
    board_.log(playing_.title + " is over, and its medals are given");
    record();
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
  bool picture(std::string_view game, std::vector<uint8_t> &into, std::string_view file) override { return card_.picture(game, into, file); }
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
  void settle();

  void change_game();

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
    returned_ = false;
    table_.empty();
    scores_.forget_evening();
    navigator_.table_changed();
  }

  // The phones with a page open may have changed in number (table.h says which count). The
  // table's ten minutes stop while there is one and start when the last goes. Only the
  // navigator hears of phones: a game from the card is told of seats. It hears of big screens
  // too, because its round leaves out the joining codes while one shows them.
  void phones_changed();

  // The knob has no clock that keeps the time while it is off, so a phone tells it the time
  // as it connects (web/table.js): its clock's milliseconds since 1970 and how many minutes
  // ahead of UTC it is. The first to say something believable is taken, for this run.
  void clock(std::string_view said) {
    unsigned long long ms = 0;
    int zone = 0;
    if (started_ || std::sscanf(std::string(said).c_str(), "%llu %d", &ms, &zone) != 2) return;
    if (ms < 1700000000000ull || ms > 4100000000000ull || zone < -14 * 60 || zone > 14 * 60) return;
    started_ = ms - board_.now(), zone_ = zone;
    board_.log("The knob has the time, from a phone");
  }

  // Every finished game is kept for posterity (owner, 2026-12-20), a line of JSON each in a
  // file a factory reset clears with the rest of what the knob has learnt: when it ended, by
  // a phone's clock, or 0 if no phone has said; the game; and its scores and the day's medals.
  // ponytail: the file is read and written whole, and only its newest 64 KB are kept, about
  // two hundred games. A board that can add to a file would lift that.
  void record() {
    static constexpr size_t most = 64 * 1024;
    const std::string path = std::string(state_folder) + "/records";
    std::vector<uint8_t> before;
    board_.read(path, 0, most * 2, before);
    std::string all(before.begin(), before.end());
    all += "{\"at\":" + std::to_string(started_ ? started_ + board_.now() : 0) + ",\"zone\":" + std::to_string(zone_) +
           ",\"game\":" + quoted(playing_.title) + ",\"scores\":" + scores_.json() + "}\n";
    if (all.size() > most) all.erase(0, all.find('\n', all.size() - most) + 1);
    if (!board_.write(path, all)) board_.log("The game's scores couldn't be kept on the card");
  }

  // The names of those a go-ahead waits for, with commas between.
  std::string waited_for() {
    std::string names;
    for (const int seat : table_.waiting()) names += (names.empty() ? "" : ", ") + table_.name(seat);
    return names;
  }


  // Loads a game from its pack and starts it. False, with fault() saying why, if it can't be.
  bool start(const Choice &game);




  static constexpr int emit_held = 11;
  // -1 idle, 0 held, 1..9 completed detents, 10 failed until release.
  int combination_ = -1;
  bool steam_allowed();
  bool steam_turn(int detents);
  bool steam_touch(const Touch &touch);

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
  bool returned_ = false;         // The table came back from the card, and whether it is still here is asked (stopping.h).
  bool clear_ = false;            // And "Clear the table" is the choice a tap would make.
  Power power_;                   // The knob's power, as its board last told it.
  int bars_ = 4;                  // The bars it had then, with 4 for a knob that is plugged in.
  bool low_ = false;              // Its battery's warning has yet to be tapped away (low_shown()).
  uint64_t started_ = 0;          // The time when the board's clock was 0, in milliseconds since 1970, once a phone has said (clock()).
  int zone_ = 0;                  // And how many minutes ahead of UTC that phone is.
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
  ReadyFilm film_;                     // The film shown for its Get Ready, if the card has one.
  uint64_t pulse_at_ = Board::never;   // When its running down is next felt on the knob.
  bool felt_ = true;                   // The game has not said that its time isn't to be felt.
  uint64_t role_due_ = Board::never;   // The table's time that the wake was last set for.
  uint64_t empty_at_ = Board::never;   // When the table empties, if no phone comes first.
  int phones_ = 0;                     // Table::phones() when it was last looked at.
  int big_screens_ = 0;                // And Table::big_screens(), which the navigator's round follows.
};

}  // namespace engine
