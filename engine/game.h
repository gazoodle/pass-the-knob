// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The interface between the engine and a game. Console is everything a game can ask of the
// engine, and Game is what the engine tells a game. For a game that is a WebAssembly module,
// Console is its imports and Game its exports: wasm_game.cpp is where the two meet, and
// games/sdk/knob.h is the same list as a module sees it.
//
// A game is given seats, never connections. The table (table.h) knows which phone is in which
// seat, so a phone that loads its page again is the same player to the game.
#pragma once
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>
#include "board.h"
#include "canvas.h"
#include "quoted.h"
#include "scores.h"

namespace engine {

// A game on the card: its pack's name without ".pack", and what its `title` file calls it.
struct Choice {
  std::string name, title;
  std::string description;  // Its `description` file, as one line. Empty if it has none.
  std::string how;          // Its `how` file, a line for each thing to know, as its page has it (web/how.txt).
  // Its `players` file: the fewest and the most seats at the table it is for. A game played
  // on the knob alone has 0 and 0, and suits any table: the rest watch, or take turns (owner,
  // 2026-12-14, after it objected to a table that only wanted noughts and crosses). `most` is
  // negative where the game sets no limit.
  int fewest = 0, most = -1;

  bool suits(int seats) const { return seats >= fewest && (most <= 0 || seats <= most); }
};

class Console {
 public:
  virtual ~Console() = default;

  // Asks for Game::draw() once the game has finished with what it is being told now.
  virtual void redraw() = 0;
  virtual void click(Click click) = 0;
  // A sentence for the knob's log: something the game did, and why.
  virtual void log(std::string_view sentence) = 0;
  virtual void fault(std::string_view sentence) { log(sentence); }  // Board::fault().

  virtual uint64_t now() = 0;               // As Board::now().
  virtual void wake_at(uint64_t time) = 0;  // As Board::wake_at(), for one Game::woke().
  virtual uint32_t random() = 0;            // As Board::random().

  // The table. Seats are numbered from 0 in the order they were taken. None is given up while
  // a game says it can't be (Game::unseated()).
  virtual int seats() = 0;
  virtual std::string seat_name(int seat) = 0;  // Empty if there is no such seat.
  virtual int seat_age(int seat) = 0;           // In years, or 0 if nobody has said (table.h).
  // Whether a phone with its page open is in the seat now. Someone the marshal seated
  // has no phone, and a game must not wait for one of them to press something.
  virtual bool seat_present(int seat) = 0;
  // The marshal's seat, or -1 while nobody is: whoever keeps the session in order (table.h),
  // who is the one a game lets start it, or settle who is with whom. It may change at any
  // time, so a game asks when it needs to know. A game gives the marshal nothing that helps
  // them win.
  virtual int marshal() = 0;
  // Says what the game is waiting to do next, such as "Start the race", and that it will do
  // it when it is told Game::go(). The engine gets the go-ahead from the marshal, on their
  // phone, or from a tap on the knob if no marshal has a page open, and that tap is not told
  // to the game. With `everyone`, each phone at the table is first asked to say it is ready,
  // and a go-ahead given too soon names those who are not and takes giving again. `back`
  // says the marshal may take the game back a step now, with Game::back(). An empty `what`
  // is no go-ahead awaited. A game says this again whenever any of it changes.
  virtual void go_ahead(std::string_view what, bool everyone, bool back) = 0;
  // A break (owner, 2026-12-15: "If you need a bathroom break, everyone has to pause until
  // you're back"). Anyone at the table may ask for one on their phone, and pause() asks for
  // whoever holds the knob. paused() says one is asked for. A game that has breaks looks at
  // each point where stopping gives nothing away, and waits there for a go-ahead with
  // everyone ready, so it waits for whoever went. The asking ends when a go-ahead is given.
  virtual void pause() = 0;
  virtual bool paused() = 0;
  // Asks for the knob to be passed to whoever is in a seat. The engine shows who it is for
  // until they tap to say they have it, and then tells the game with Game::passed(). Until
  // then the game hears nothing from the knob but a hold. A negative seat takes the asking back,
  // but for `on`: the knob is passed on to whoever is next, in a game that knows no names, and
  // the game is told passed(on).
  static constexpr int on = -2;
  virtual void pass(int seat, std::string_view words = {}) = 0;
  // What the phones in a seat are to show: a JSON object, which the game's page is given as
  // it is. Seat -1 is every phone that has no seat, and seat -2 every big screen (table.h),
  // which are shown what seat -1 is until they are told something of their own. The table
  // keeps the last one for each, so a phone that connects later is told, and a phone is not
  // told the same thing twice.
  virtual void tell(int seat, std::string_view state) = 0;
  // The game's time: it begins and ends at these times, as now() counts. The engine tells every
  // page how long is left as each second goes, and a page as it loads (countdown.h), so a game
  // puts no time in what it tells. An end that is not after the beginning is no countdown.
  // With `ready`, the dial and every page count the last seconds before it begins, as a Get
  // Ready (ready.h), so the game says it that long before, and at most 5 seconds.
  virtual void countdown(uint64_t begins, uint64_t ends, bool ready) = 0;
  // Whether the game's time is felt on the knob as it runs down (countdown.h). It is, unless a
  // game says not, as one does whose knob is busy with something else. Until the game is left.
  virtual void clock_felt(bool) {}
  // A nudge from whoever holds the knob, to a seat that is keeping the table waiting.
  virtual void nudge(int seat) = 0;

  // Whoever holds the knob has a place at the table though they have no phone, and this is
  // their name: the one the marshal gave them, or "The Knob".
  virtual std::string knob_name() = 0;
  // Scores (scores.h). A game reports the points of everyone in it, each a seat, Scores::knob
  // for whoever holds the knob, or Scores::spare with a name for an entrant it made up, and
  // then says scored(): what was reported since the last time is the game's leaderboard, on
  // the phones as well. `final` says the game is over, and gives the evening's medals.
  virtual void score(int who, std::string_view name, int points) = 0;
  // Two seats that played as a pair: one row on the board, and a medal each.
  virtual void score_pair(int one, int other, int points) = 0;
  virtual void scored(bool final) = 0;
  virtual const Scores &scores() = 0;

  // Reads a file from the game's own pack, as Board::read() reads one from the card. A help
  // film (`help-<name>.bin`) the game's pack hasn't is read from console.pack.
  virtual bool read(std::string_view name, uint64_t offset, size_t size, std::vector<uint8_t> &into) = 0;

  // What the game keeps on the card, in a folder of its own under state/ (board.h), which a
  // factory reset empties. save() writes a whole file in place of the last of that name, as
  // Board::write() does, and load() reads one as read() does. A name is plain: up to 40 letters,
  // digits, - and _. Both are false for any other name.
  virtual bool save(std::string_view name, std::string_view bytes) = 0;
  virtual bool load(std::string_view name, uint64_t offset, size_t size, std::vector<uint8_t> &into) = 0;

  // The practice round (practice.h). While the game practises, coach() says what the step
  // it has come to is, which the dial and every page show until "Got it", with the game's
  // clock standing still meanwhile. `film` may name one of the console's help films to show
  // with it: hold, twist, tap, swipe, pass or palm. practised() says the practice is over.
  // Neither does anything in a game that is not practising.
  virtual void coach(std::string_view /*words*/, std::string_view /*film*/) {}
  virtual void practised() {}

  // Ends the game. The navigator is running again once the game has finished with what it is
  // being told now. `fault` is empty when the game ends as it meant to, and otherwise says
  // what went wrong, for the navigator to show.
  virtual void quit(std::string_view fault) = 0;

  // The rest is for the navigator. A game from the card is not offered it.
  virtual Network network() = 0;
  virtual std::string config_link() = 0;  // As Board::config_link(): each call ends the last link.
  virtual void factory_reset() = 0;       // As Board::factory_reset().
  virtual Update update() = 0;            // As Board::update(), and the two that follow.
  virtual void look_for_update() = 0;
  virtual void install_update() = 0;
  // Whether the knob's first instructions have been accepted, which is kept on the card until
  // a factory reset (board.h). accept() is false if it couldn't be kept.
  virtual bool accepted() = 0;
  virtual bool accept() = 0;
  virtual About about() = 0;              // As Board::about().
  virtual const std::vector<Choice> &games() = 0;  // The games on the card, in order.
  // A picture in a game's pack (normally `art`), or in the console's own pack for the name
  // "": the whole screen, as Canvas::pixels() takes it. False, with nothing, if it has none.
  virtual bool picture(std::string_view game, std::vector<uint8_t> &into, std::string_view file = "art") = 0;
  // The welcome the knob was given, in welcome/ on the card, which a factory reset keeps: its
  // words, empty if it has none, and its picture, as picture() gives one.
  virtual std::string welcome_words() = 0;
  virtual bool welcome_bare() = 0;  // The knob's own words are left off it (board.h).
  virtual bool welcome_picture(std::vector<uint8_t> &into) = 0;
  // The pictures in the card's dev folder (board.h), by name and in order, and one of them.
  virtual std::vector<std::string> dev_pictures() = 0;
  virtual bool dev_picture(const std::string &name, std::vector<uint8_t> &into) = 0;
  // Phones with one of the knob's pages open now, whether or not they have a seat. A big
  // screen is not one of them (table.h).
  virtual int phones() = 0;
  // How many of those have no seat: the page is open and no name has been given.
  virtual int unnamed() = 0;
  virtual int big_screens() = 0;
  // The names of those at the table whose phone has no page open now (table.h).
  virtual std::vector<std::string> away() = 0;
  // Runs a game from the card, once the navigator has finished with what it is being told now.
  virtual void play(const Choice &game) = 0;
  // Why the last game from the card stopped by itself or couldn't start. Empty if it didn't.
  virtual const std::string &fault() = 0;
};

class Game {
 public:
  // Only ordinary navigator pages can opt into the Steam Room.
  virtual bool emit_at(Point) const { return false; }
  virtual bool allows_steam() const { return false; }
  virtual void intro_finished() {}
  virtual ~Game() = default;

  // Called once, before anything else. The console outlasts the game. The table may have
  // people at it already: Console::seats() says how many.
  virtual void start(Console &console) = 0;

  virtual void turned(int detents) = 0;          // As Events::turned().
  virtual void touched(const Touch &touch) = 0;  // As Events::touched().

  // Someone has taken a new seat, the last one. False refuses them: the seat is taken away
  // again and their phone is told it didn't work.
  virtual bool seated(int seat) = 0;
  // A phone in this seat sent the game a message, through its page.
  virtual void said(int seat, std::string_view message) = 0;
  // The time asked for with Console::wake_at() has come.
  virtual void woke() = 0;
  // A controller the marshal gave to this seat connected, went, or changed (board.h's Pad).
  // False leaves the change to work the knob, as a controller does that is no one's.
  virtual bool pad(int, const Pad &) { return false; }
  // Whoever is in this seat has said they have the knob, after Console::pass().
  virtual void passed(int) {}
  // The go-ahead the game asked for with Console::go_ahead() has been given.
  virtual void go() {}
  // The marshal wants the game taken back a step. False if it can't go back from here.
  virtual bool back() { return false; }
  // The marshal wants this seat taken away, which moves every seat after it down by one.
  // False keeps it, which is the answer of a game that holds seats by their numbers.
  virtual bool unseated(int) { return false; }

  // Whether the game has a practice round, and practise() tells it, before start(), that
  // this is one (practice.h).
  virtual bool practises() { return false; }
  virtual void practise() {}
  // Whether what was just chosen can be undone, and undo() undoes it (back.h).
  virtual bool undoable() { return false; }
  virtual void undo() {}

  // Draws the whole screen. Called after start(), and after any call above in which the game
  // asked to be redrawn.
  virtual void draw(Canvas &canvas) = 0;

  // For the navigator. Something in Console::network() has changed; something on the card
  // has (a game, the console's pack or the welcome); or the table has (a phone came or went,
  // the table was emptied, or a game from the card has ended and the navigator is back).
  virtual void network_changed() {}
  virtual void games_changed() {}
  virtual void update_changed() {}
  // Where the menu a hold opens sends the knob's own pages (engine/menu.cpp): home, up from
  // the games, or to one of System's pages. Only the navigator goes anywhere.
  enum class Place { home, up, settings, about, reset };
  virtual void go(Place) {}
  // Whether what it is showing is an install's own page, with how far it has got.
  virtual bool shows_install() const { return false; }
  virtual void table_changed() {}
};

}  // namespace engine
