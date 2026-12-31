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
#include "gestures.h"
#include "passing.h"
#include "picture.h"
#include "ready.h"
#include "records.h"
#include "power.h"
#include "back.h"
#include "practice.h"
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
    // A twist while a finger is down is not a hold: the ring goes and that finger's hold
    // is not acted on, so a hand that grips the screen to twist doesn't open the menu.
    if (press_at_ != Board::never) {
      if (hold_ring() > 0) stale_ = true;
      press_at_ = Board::never, hold_off_ = true;
    }
    if (steam_turn(detents)) return;
    if (stopping_) menu_turned(detents);
    else if (low_shown()) board_.click(Click::tick);  // Only a tap puts the warning away.
    else if (returned_) clear_ = detents > 0, stale_ = true, board_.click(Click::tick);
    else if (asked()) answer(false);
    else if (codes_ != Codes::none) codes_ = detents > 0 && board_.network().own ? Codes::second : Codes::first, stale_ = true;
    else if (nudged_) nudged_ = false, stale_ = true;
    else if (waiting_) wait_on();
    else if (practice_.screen()) practice_turned(detents);
    else if (passing_ == Table::nobody) game().turned(detents);
    else show_how_to_take();
    settle();
  }
  void touched(const Touch &touch) override;
  // A controller the marshal gave to a seat plays as that seat in a game that takes
  // controllers, while the game's own screen is up. Otherwise it works the knob (pads.h).
  void pad(int controller, const Pad &now) override {
    table_.pad_seen(controller, now.connected);
    const int seat = table_.seat_with_pad(controller);
    const bool engine_screen = low_shown() || returned_ || asked() || codes_ != Codes::none || waiting_ || nudged_ || practice_.screen() || passing_ != Table::nobody;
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
    if (practice_.stage != Practice::Stage::off) board_.send(phone, practice_.json());
    if (paused_) board_.send(phone, "{\"paused\":true}");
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
    installing_ = board_.update().installing;
    stale_ = true;
    arm();
    navigator_.update_changed();
    settle();
  }
  // A firmware is being written and the knob's own update page isn't what shows it. The
  // knob then says so and draws nothing else, and no game or page is woken, until it ends.
  // Why: drawing that reads the card while the firmware is written hung the engine until the
  // watchdog restarted the knob on its old firmware (twice on 2026-12-22, with a game's
  // credits rolling), and with nothing on the screen the owner took a knob for off and
  // switched it off part way.
  bool practising() const { return practice_.on(); }
  bool busy_installing() const { return installing_ && (loaded_ || !navigator_.shows_install()); }
  // The battery's last bar, and then its emptying, are each warned of once (power.h). Every
  // page is told the power, which the marshal's controls show.
  std::string doing() override {
    const auto counted = [](int count, const char *one) { return ", " + std::to_string(count) + " " + one + (count == 1 ? "" : "s"); };
    std::string words = loaded_ ? playing_.title + (practising() ? ", practising" : "") : "No game";
    words += counted(table_.phones(), "phone");
    if (table_.big_screens() > 0) words += counted(table_.big_screens(), "big screen");
    return words;
  }
  void power(const Power &now) override {
    const int bars = now.source == Power::Source::battery ? now.bars : 4;
    if (bars < std::min(bars_, 2)) {
      low_ = true;
      board_.click(Click::buzz);  // Felt by whoever holds the knob, who may not be looking at it.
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
    if (path == Card::own_pages) film_.forget(), help_.forget(), own_looked_ = false, own_ = Pack();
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
    // A name that begins "shared-" is kept where every game finds it, so that games which
    // deal from the same things, as three do from Trivia's questions, deal from one place
    // (owner, 2026-12-22, who was asked a question in one that he had had in another).
    return std::string(state_folder) + "/" + (name.substr(0, 7) == "shared-" ? "shared" : playing_.name) + "/" + std::string(name);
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
  void redraw() override { stale_ = stirred_ = true; }
  void click(Click click) override { stirred_ = true, board_.click(click); }
  void log(std::string_view sentence) override { board_.log(sentence); }
  void fault(std::string_view sentence) override { board_.fault(sentence); }
  // A game's times are its own clock's, which is the board's but in a practice (practice.h).
  uint64_t now() override { return practice_.clock.game(board_.now()); }
  void wake_at(uint64_t time) override;
  uint32_t random() override { return board_.random(); }
  int seats() override { return table_.seats(); }
  std::string seat_name(int seat) override { return table_.name(seat); }
  int seat_age(int seat) override { return table_.age(seat); }
  bool seat_present(int seat) override { return table_.present(seat); }
  int marshal() override { return table_.marshal(); }
  void go_ahead(std::string_view what, bool everyone, bool back) override;
  void pause() override { stirred_ = true, table_.pause(Table::nobody); }
  bool paused() override { return table_.paused(); }
  void pass(int seat, std::string_view words) override;
  void tell(int seat, std::string_view state) override { table_.tell(seat, state); }
  void nudge(int seat) override { table_.nudge(seat); }
  void countdown(uint64_t begins, uint64_t ends, bool ready) override;
  // The game's time, on the board's clock.
  void count(uint64_t begins, uint64_t ends, bool ready);
  void clock_felt(bool felt) override;
  // The time running down is felt on the knob, faster towards its end, which is a tap
  // (Countdown::next_pulse()).
  void pulse();
  // Every page is told the game's time, and the next second of it is waited for. Each second
  // of a Get Ready is felt, and so is its "Go".
  void tick();
  // The Get Ready's wheel is drawn as it turns (ready.h), and the game's screen after its "Go".
  void frame();
  std::string knob_name() override { return table_.knob_name(); }
  void score(int who, std::string_view name, int points) override;
  void score_pair(int one, int other, int points) override;
  void scored(bool final) override;
  const Scores &scores() override { return scores_; }
  bool read(std::string_view name, uint64_t offset, size_t size, std::vector<uint8_t> &into) override;
  bool save(std::string_view name, std::string_view bytes) override;
  bool load(std::string_view name, uint64_t offset, size_t size, std::vector<uint8_t> &into) override;
  void coach(std::string_view words, std::string_view film) override;
  void practised() override;
  void quit(std::string_view fault) override;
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
  std::vector<std::string> away() override;
  void play(const Choice &game) override { next_ = game; }
  const std::string &fault() override { return fault_; }

  // Finishes with whatever the game was just told: changes game if one was asked for, then
  // draws and shows the screen once, however many times a redraw was asked for.
  void settle();

  void change_game();

  // How full the ring of a hold being made is, in thousandths: none until a finger has been
  // down a moment, and full when the hold is.
  int hold_ring() const {
    const uint64_t now = board_.now(), from = press_at_ == Board::never ? Board::never : press_at_ + hold_dwell_ms;
    if (from == Board::never || now < from) return 0;
    return static_cast<int>(std::min<uint64_t>(1000, (now - from) * 1000 / std::max<uint64_t>(press_until_ - from, 1)));
  }
  // A finger went down. On the menu, a passed knob's screen and an install, a hold is not
  // what opens the menu, so there is no ring.
  void pressed() {
    if (stopping_ || passing_ != Table::nobody || busy_installing()) return;
    press_at_ = board_.now(), press_until_ = press_at_ + Gestures::hold_ms, hold_off_ = false;
    arm();
  }

  void arm() {
    const uint64_t pressing = press_at_ == Board::never ? Board::never : std::max(press_at_ + hold_dwell_ms, board_.now() + hold_frame_ms);
    const uint64_t ring = std::min(pressing, take_at_ == Board::never ? Board::never : std::min(take_at_, board_.now() + take_frame_ms));
    const uint64_t help = help_from_ == Board::never ? Board::never : board_.now() + 1000 / ReadyFilm::fps;
    const uint64_t coached = practice_.film_from == Board::never ? Board::never : board_.now() + 1000 / ReadyFilm::fps;
    board_.wake_at(std::min({busy_installing() ? Board::never : practice_.clock.real(game_wake_), empty_at_, tick_at_, frame_at_, pulse_at_, back_at_, table_.due(), ring, help, coached}));
  }

  // Someone tapped or twisted a knob that is being passed, which does nothing, so they don't
  // know that it is taken with a hold: the help film shows them, once for each such try
  // (owner, 2026-12-22, after "what's hold the glass mean?"). Nothing without the film.
  void show_how_to_take() {
    if (take_at_ != Board::never || help_from_ != Board::never || !help_.ms(board_, card_)) return;
    help_from_ = board_.now();
    board_.log("The knob shows how it is taken");
    stale_ = true;
    arm();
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

  // Every finished game is kept for posterity (records.h): when it ended, by a phone's
  // clock, or 0 if no phone has said; the game; and its scores and the day's medals.
  void record() {
    records::add(board_, "{\"at\":" + std::to_string(started_ ? started_ + board_.now() : 0) + ",\"zone\":" + std::to_string(zone_) +
                             ",\"game\":" + quoted(playing_.title) + ",\"scores\":" + scores_.json() + "}");
  }

  // The names of those a go-ahead waits for, with commas between.
  std::string waited_for() {
    std::string names;
    for (const int seat : table_.waiting()) names += (names.empty() ? "" : ", ") + table_.name(seat);
    return names;
  }


  // Loads a game from its pack and starts it. False, with fault() saying why, if it can't be.
  bool start(const Choice &game);

  // The practice round (practice.h). begin() starts the game that was loaded, or first asks
  // whether to practise it. time_practice() puts the game's countdown on the board's clock.
  void begin();
  void practise();
  void tell_practice();
  void time_practice();
  void pause(bool paused);
  void got_it();
  void practice_answer(std::string_view answer);
  void practice_turned(int detents);
  void practice_touched(const Touch &touch);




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
  bool paused_ = false;           // Whether the game stands still under the menu (pause()).
  bool stopping_ = false;         // Whether to stop the game is asked on the screen (stopping.h).
  // The menu a hold opens (engine/menu.cpp), which is what `stopping_` now says is showing:
  // which part of it, the line highlighted, and whether that line has turned to "Sure?".
  enum class Menu { action, system, help };
  Menu menu_ = Menu::action;
  int menu_at_ = 0;
  bool sure_ = false;
  std::vector<std::string> menu_lines() const;
  void open_menu();
  void menu_turned(int detents);
  void menu_touched(const Touch &touch, bool tap);
  void menu_chosen(const std::string &line);
  int passing_ = Table::nobody;   // The seat the knob is being passed to, at the game's asking.
  std::string passing_words_;     // The game's line for that screen.
  uint64_t take_at_ = Board::never;  // When the ring that takes a passed knob will be full, while a finger holds.
  uint64_t press_at_ = Board::never;     // When the finger that is down went down, while it may yet be a hold.
  uint64_t press_until_ = Board::never;  // And when its ring will be full.
  bool hold_off_ = false;                // A twist came while it was down, so its hold is not acted on.
  bool ring_due_ = false;                // The ring is to be drawn further round, over the screen as it is.
  bool took_ = false;             // The finger that took it is still down.
  bool stirred_ = false;          // The game did something with what it was last told: clicked, drew, paused or left.
  bool held_open_ = false;        // The finger whose hold asked whether to stop is still down.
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

  uint64_t game_wake_ = Board::never;  // The wake the game asked for, by its own clock.
  Practice practice_;                  // The practice round, while a game is asked about one or has one.
  Practice::Next practice_next_ = Practice::Next::ask;  // How the game that starts next is to start.
  ReadyFilm coach_film_;               // The help film that goes with what the knob is saying.
  Countdown countdown_;                // The game's time, if it is running one.
  uint64_t tick_at_ = Board::never;    // When the pages are next told it.
  uint64_t frame_at_ = Board::never;   // When its Get Ready is next drawn, while it has one.
  bool went_ = false;                  // Its "Go" has been felt.
  bool installing_ = false;  // A firmware is being written (busy_installing()).
  Pack own_;                 // console.pack's list of files, read when a game first asks for a help film.
  bool own_looked_ = false;
  ReadyFilm help_{"help-hold.bin", "pass"};  // How a passed knob is taken, if the card has that film.
  uint64_t help_from_ = Board::never;   // When it began to play, while it does.
  ReadyFilm film_;                     // The film shown for its Get Ready, if the card has one.
  uint64_t back_at_ = Board::never;    // When the "<" of a choice that can be undone next pulses (back.h).
  uint64_t pulse_at_ = Board::never;   // When its running down is next felt on the knob.
  bool felt_ = true;                   // The game has not said that its time isn't to be felt.
  uint64_t role_due_ = Board::never;   // The table's time that the wake was last set for.
  uint64_t empty_at_ = Board::never;   // When the table empties, if no phone comes first.
  int phones_ = 0;                     // Table::phones() when it was last looked at.
  int big_screens_ = 0;                // And Table::big_screens(), which the navigator's round follows.
};

}  // namespace engine
