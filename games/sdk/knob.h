// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What a game is written against. A game is a WebAssembly module: tools/wasm compiles one
// source file that includes this into it. The functions under "What a game may ask" are the
// module's imports, which the engine answers (engine/wasm_game.cpp), and a game exports the
// functions under "What a game is told" that it wants to hear. This file and wasm_game.cpp are
// the two ends of one contract: change them together.
#pragma once
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#define KNOB_IMPORT(name) __attribute__((import_module("knob"), import_name(#name)))
// Put before a function to export it under this name: KNOB_EXPORT(start) void start() {...}
#define KNOB_EXPORT(name) extern "C" __attribute__((export_name(#name), used))

// What a game is told. Only start and draw must be there.
//   start()                     Once, before anything else. The table may have people at it.
//   turned(detents)             The knob moved this many detents, clockwise positive.
//   touched(gesture, down_x, down_y, up_x, up_y)
//                               A finger did one of the things in knob::Gesture.
//   seated(seat) -> int         Someone took a new seat, the last one. 0 refuses them.
//   said(seat, size)            A phone in this seat sent a message, which is knob::message(size).
//   woke()                      The time asked for with knob::wake_at() has come.
//   passed(seat)                Whoever is in the seat has the knob, after knob::pass().
//   go()                        The go-ahead asked for with knob::go_ahead() has been given.
//   back() -> int               The marshal wants the game taken back a step. 0 if it can't go.
//   pad(seat, buttons, hat, lx, ly, rx, ry, lt, rt) -> int
//                               From engine 0.10.0. A controller the marshal gave this seat
//                               changed, as engine/board.h's Pad says: its buttons' bits (A 1,
//                               B 2, X 8, Y 16, LB 64, RB 128...), the d-pad 0 for none and 1 to
//                               8 clockwise from up, the sticks -128 to 127, the triggers 0 to
//                               255. All zero when it has gone. 1 if the game used it; 0 leaves
//                               it working the knob, as it does in a game with no pad().
//   draw()                      Draw the whole screen. The drawing calls work only in here.

// What a game may ask, as the module imports it. The wrappers in `knob` below are easier.
extern "C" {
KNOB_IMPORT(redraw) void knob_redraw();
KNOB_IMPORT(click) void knob_click(int click);
KNOB_IMPORT(log) void knob_log(const char *sentence, uint32_t size);
KNOB_IMPORT(now) int64_t knob_now();
KNOB_IMPORT(wake_at) void knob_wake_at(int64_t time);
KNOB_IMPORT(random) uint32_t knob_random();
KNOB_IMPORT(seats) int knob_seats();
KNOB_IMPORT(seat_name) int knob_seat_name(int seat, char *into, uint32_t room);
KNOB_IMPORT(tell) void knob_tell(int seat, const char *state, uint32_t size);
KNOB_IMPORT(nudge) void knob_nudge(int seat);
KNOB_IMPORT(read) int knob_read(const char *name, uint32_t name_size, int64_t offset, void *into, uint32_t room);
KNOB_IMPORT(quit) void knob_quit();
KNOB_IMPORT(fill) void knob_fill(int colour);
KNOB_IMPORT(rect) void knob_rect(int left, int top, int width, int height, int colour);
KNOB_IMPORT(disc) void knob_disc(int x, int y, int radius, int colour);
KNOB_IMPORT(text) void knob_text(int font, const char *text, uint32_t size, int centre, int baseline, int colour);
// A chip and a list to choose from as a wheel of chips, which the engine draws (engine/wheel.h): choice.h is how a game asks.
// Their numbers go as one block: a chip's are centre, row, half, room, wide, colour, ink, outline and ground, and a wheel's chosen, row, pitch, room, round, ground, colour and ink.
KNOB_IMPORT(chip) void knob_chip(const char *words, uint32_t size, const int32_t *numbers, uint32_t numbers_size);
KNOB_IMPORT(wheel) void knob_wheel(const char *options, uint32_t size, const int32_t *numbers, uint32_t numbers_size);
KNOB_IMPORT(wheel_at) int knob_wheel_at(int y, int count, int chosen, int row, int pitch, int round);
KNOB_IMPORT(answers_begin) void knob_answers_begin(int count);
KNOB_IMPORT(answers_turned) int knob_answers_turned(int detents);
KNOB_IMPORT(answers_tapped) int knob_answers_tapped(int y, int row, int pitch);
KNOB_IMPORT(answers_given) int knob_answers_given();
KNOB_IMPORT(answers_unsettled) int knob_answers_unsettled();
KNOB_IMPORT(answers_draw) void knob_answers_draw(const char *options, uint32_t size, const int32_t *numbers, uint32_t numbers_size);
KNOB_IMPORT(text_width) int knob_text_width(int font, const char *text, uint32_t size);
KNOB_IMPORT(font_ascent) int knob_font_ascent(int font);
KNOB_IMPORT(font_line) int knob_font_line(int font);
KNOB_IMPORT(pixels) void knob_pixels(int left, int top, int width, int height, const void *data, uint32_t size);
// From engine 0.3.0.
KNOB_IMPORT(holder_name) int knob_holder_name(char *into, uint32_t room);
KNOB_IMPORT(score) void knob_score(int who, const char *name, uint32_t size, int points);
KNOB_IMPORT(scored) void knob_scored(int final);
KNOB_IMPORT(leaderboard) void knob_leaderboard(int top, int bottom, int colour, int leader);
// From engine 0.4.0.
KNOB_IMPORT(save) int knob_save(const char *name, uint32_t name_size, const void *data, uint32_t size);
KNOB_IMPORT(load) int knob_load(const char *name, uint32_t name_size, int64_t offset, void *into, uint32_t room);
// From engine 0.6.0.
KNOB_IMPORT(seat_age) int knob_seat_age(int seat);
KNOB_IMPORT(seat_present) int knob_seat_present(int seat);
KNOB_IMPORT(marshal) int knob_marshal();
KNOB_IMPORT(pass) void knob_pass(int seat);
KNOB_IMPORT(score_pair) void knob_score_pair(int one, int other, int points);
// From the engine of 2026.12.1-b5.
KNOB_IMPORT(pass_saying) void knob_pass_saying(int seat, const char *words, uint32_t size);
// From engine 0.8.0.
KNOB_IMPORT(go_ahead) void knob_go_ahead(const char *what, uint32_t size, int everyone, int back);
// From engine 0.12.0.
KNOB_IMPORT(countdown) void knob_countdown(int64_t begins, int64_t ends);
// From engine 0.15.0.
KNOB_IMPORT(pause) void knob_pause();
KNOB_IMPORT(paused) int knob_paused();
// From engine 0.17.0.
KNOB_IMPORT(get_ready) void knob_get_ready(int64_t begins, int64_t ends);
// From engine 2026.12.1.
KNOB_IMPORT(clock_felt) void knob_clock_felt(int felt);
// From engine 2026.12.7.
KNOB_IMPORT(film) int knob_film(const char *name, uint32_t name_size, int64_t ms);
}

namespace knob {

// The screen is round, 360 pixels across, with (0, 0) at the top left of the square around it.
inline constexpr int screen_size = 360;

// As engine/board.h, which says exactly what each is.
enum class Gesture { tap, double_tap, hold, hold_drag, north, east, south, west, moving };
// What the hand feels, from weakest: faint, tick, firm, tap, and buzz, which goes on for a
// moment. An engine before 2026.12.9 gives a tick for faint, firm and buzz.
enum class Click { tick, tap, faint, firm, buzz };

// The engine's fonts, all Roboto: 40 pixels bold, 26 and 20 medium, 30 and 20 regular, then
// 12, 14 and 16 medium, 48, 64 and 96 bold, and 36 medium. Those seven need engine 0.2.2: an
// older engine draws the ones it doesn't have as `small`. The scores need engine 0.3.0.
enum class Font { title, body, small, large, plain, fine, reading, note, banner, giant, poster, heading };

// A colour is RGB565, as the screen has it.
using Colour = uint16_t;
constexpr Colour rgb(int red, int green, int blue) {
  return static_cast<Colour>(((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3));
}
inline constexpr Colour black = rgb(0, 0, 0), white = rgb(255, 255, 255);

// Asks for draw() once the game has finished with what it is being told now.
inline void redraw() { knob_redraw(); }
// What the hand feels.
inline void click(Click click) { knob_click(static_cast<int>(click)); }
// A sentence for the knob's log: something the game did, and why.
inline void log(std::string_view sentence) { knob_log(sentence.data(), sentence.size()); }
// Milliseconds since the knob started.
inline int64_t now() { return knob_now(); }
// Asks for one woke() at this time. There is one wake: asking again replaces it, and a
// negative time cancels it.
inline void wake_at(int64_t time) { knob_wake_at(time); }
// The game's time: it begins and ends at these times, as now() counts, and the engine tells
// every page how long is left as each second goes (Countdown in the kit shows it). Say it
// again whenever it changes, and with two noughts when there is none. Never put a time in
// what a game tells: that is sent again to a page that loads later, when it is no longer
// true. Engine 0.12.0.
inline void countdown(int64_t begins, int64_t ends) { knob_countdown(begins, ends); }
// The same, with a Get Ready before it begins: the dial and every page count the last seconds
// down on a wheel, and say "Go" (engine/ready.h). Say it that many seconds before the time
// begins, 5 at most, and until then show nothing that gives the start away and take nothing
// as play. The dial is the engine's meanwhile. Use it wherever a time limit starts on people
// who are not all waiting for it. Engine 0.17.0.
inline void get_ready(int64_t begins, int64_t ends) { knob_get_ready(begins, ends); }
// The engine clicks the knob as a game's time runs down, faster towards its end, with a tap
// at the end (engine/countdown.h), so a game clicks nothing for its time. clock_felt(false)
// stops that, for a game whose knob is clicked for something else all the while. A game
// that uses it doesn't load on an engine before 2026.12.1.
inline void clock_felt(bool felt) { knob_clock_felt(felt); }
// A number nobody could guess.
inline uint32_t random() { return knob_random(); }

// The table. Seats are numbered from 0 in the order they were taken, and none is given up
// while a game from the card is running.
inline int seats() { return knob_seats(); }
inline std::string seat_name(int seat) {
  std::string name(64, '\0');
  name.resize(knob_seat_name(seat, name.data(), name.size()));
  return name;
}
// The marshal's seat, or -1 while nobody is: whoever keeps the session in order, whom the
// knob agreed to with a tap. They seat people who have no phone and put the table right, and
// a game leaves to them what one person must settle, such as starting it. It may change at
// any time, so ask when a phone says something. Give the marshal nothing that helps them
// win: no sight of an answer, and no say over a score. Engine 0.7.0.
inline int marshal() { return knob_marshal(); }
// Whether a marshal is there to give a go-ahead: there is one, with their page open.
inline bool seat_present(int seat);
inline bool marshalled() { return marshal() >= 0 && seat_present(marshal()); }
// Says what the game is waiting to do next, and that it will do it when it is told go(), and
// not on a tap. Every point where a game moves on for the whole table is one of these: its
// start, its next round. `what` is the words of the marshal's button, such as "Start the
// race", up to 40 letters. The marshal gives the go-ahead on their phone. With no marshal
// there, a tap on the knob gives it, and the game is told go() and not the tap. With
// `everyone`, each phone at the table is first asked to say it is ready, and a go-ahead given
// too soon names and nudges whoever is not, and goes when it is given again. `back` says the
// marshal may take the game back a step now, which the game is told as back(). Say it again
// whenever any of this changes, and with no words when no go-ahead is awaited: it costs
// nothing when nothing has changed. Why: on 2026-12-14 whoever held the knob tapped games on
// before the table was ready. Engine 0.8.0.
inline void go_ahead(std::string_view what, bool everyone = false, bool back = false) {
  knob_go_ahead(what.data(), static_cast<uint32_t>(what.size()), everyone, back);
}

// A break. Anyone may ask for one on their phone (Pause in the kit), and pause() asks for
// whoever holds the knob. A game with breaks asks paused() wherever stopping gives nothing
// away, between questions and not during one, and if so waits there for
// go_ahead("Carry on", true), which waits for everyone and so for whoever went. The asking
// ends when the go-ahead is given. Engine 0.15.0.
inline void pause() { knob_pause(); }
inline bool paused() { return knob_paused() != 0; }

// How old whoever is in a seat is, in years, or 0 if nobody has said. Engine 0.6.0, as the
// next two are.
inline int seat_age(int seat) { return knob_seat_age(seat); }
// Whether a phone with its page open is in the seat now. Someone the marshal seated
// has no phone, so a game must not wait for them to press something on one.
inline bool seat_present(int seat) { return knob_seat_present(seat) != 0; }
// Asks for the knob to be passed to whoever is in a seat. The engine's own screen says who it
// is for until they tap to say they have it, and then the game is told passed(seat). Until
// then the game hears nothing from the knob but a hold. A negative seat takes the asking back.
// pass(on) asks for it to be passed on, to whoever is next, for a game that knows no names:
// the screen says "Pass the knob to the next player" and the game is told passed(on). Engine 2026.12.7: an
// older one takes it for an asking taken back.
inline constexpr int on = -2;
inline void pass(int seat) { knob_pass(seat); }
// And with a line of the game's for the top of that screen, such as what a turn scored.
inline void pass(int seat, std::string_view words) { knob_pass_saying(seat, words.data(), static_cast<uint32_t>(words.size())); }
// A film in the game's pack, as tools/countdown makes one, 24 frames a second and 30 seconds
// at most: how long it is in milliseconds, or 0 if the pack has none the knob can play.
// Inside draw() the frame for `ms` into it becomes the whole screen, and nothing is drawn
// once it is over. The game keeps its time, with now() and wake_at(). A game that uses it
// doesn't load on an engine before 2026.12.7.
// The console's help films can be played too, each showing one way the knob is worked:
// help-hold.bin, help-twist.bin, help-tap.bin, help-swipe.bin, help-pass.bin and help-palm.bin.
inline int film(std::string_view name, int64_t ms) { return knob_film(name.data(), static_cast<uint32_t>(name.size()), ms); }
// What the phones in a seat are to show: a JSON object, which the game's page is given as it
// is. Seat -1 is every phone with no seat, and seat -2 every big screen: a television or an
// iPad for the room to watch, which has no seat. The big screens are shown what seat -1 is
// until they are told something of their own. Telling a seat the same thing again sends nothing.
inline void tell(int seat, std::string_view state) { knob_tell(seat, state.data(), state.size()); }
// A nudge from whoever holds the knob, to a seat that is keeping the table waiting.
inline void nudge(int seat) { knob_nudge(seat); }

// Whoever holds the knob has a place in a game though they have no phone. This is their name:
// the one the marshal gave them on the console's page, or "The Knob".
inline std::string holder_name() {
  std::string name(64, '\0');
  name.resize(knob_holder_name(name.data(), name.size()));
  return name;
}

// Scores, which the engine keeps for every game (engine/scores.h). A game reports the points
// of everyone in it, and then says scored(): what it reported since the last time is its
// leaderboard, best first, which the engine draws on the dial with leaderboard() and tells
// the phones, whose pages are given it as `leaderboard`. Report everyone each time, so nobody
// who has left stays on it. finished() is scored() for a game that is over: the first three
// people get the evening's medals. An entrant the game made up, such as a spare horse, is
// scored by name: it is on the game's leaderboard and wins no medal.
inline constexpr int holder = -1;  // Whoever holds the knob, where a seat is asked for.
inline void score(int who, int points) { knob_score(who, "", 0, points); }
inline void score(std::string_view made_up, int points) { knob_score(-2, made_up.data(), made_up.size(), points); }
// Two seats that played as a pair: one row on the leaderboard, and a medal each (engine 0.6.0).
inline void score_pair(int one, int other, int points) { knob_score_pair(one, other, points); }
inline void scored() { knob_scored(0); }
inline void finished() { knob_scored(1); }

// Reads up to `room` bytes of a file in the game's pack, from `offset` bytes in. How many were
// read, or -1 if the file can't be read.
inline int read(std::string_view name, int64_t offset, void *into, uint32_t room) {
  return knob_read(name.data(), name.size(), offset, into, room);
}
// What the game keeps on the knob's card from one time it is played to the next, which needs
// engine 0.4.0. save() writes the whole of a file, in place of the last of that name, and
// removes it when given nothing. If the knob goes off part-way through, the last one saved is
// still there whole. False if it couldn't be kept. load() reads one back as read() reads from
// the pack, and gives -1 for one that was never saved. A name is up to 40 letters, digits, -
// and _. A factory reset removes everything kept.
inline bool save(std::string_view name, std::string_view data) {
  return knob_save(name.data(), name.size(), data.data(), data.size()) != 0;
}
inline int load(std::string_view name, int64_t offset, void *into, uint32_t room) {
  return knob_load(name.data(), name.size(), offset, into, room);
}
// Ends the game, and the navigator takes over.
inline void quit() { knob_quit(); }

// Drawing, as engine/canvas.h. Text is split into lines at '\n', each centred on the column
// `centre`, with the first line's baseline on the row `baseline`.
inline void fill(Colour colour) { knob_fill(colour); }
inline void rect(int left, int top, int width, int height, Colour colour) { knob_rect(left, top, width, height, colour); }
inline void disc(int x, int y, int radius, Colour colour) { knob_disc(x, y, radius, colour); }
inline void text(Font font, std::string_view text, int centre, int baseline, Colour colour) {
  knob_text(static_cast<int>(font), text.data(), text.size(), centre, baseline, colour);
}
inline int text_width(Font font, std::string_view line) { return knob_text_width(static_cast<int>(font), line.data(), line.size()); }
inline int font_ascent(Font font) { return knob_font_ascent(static_cast<int>(font)); }  // From the baseline to the line's top.
inline int font_line(Font font) { return knob_font_line(static_cast<int>(font)); }      // From one baseline to the next.
// The game's leaderboard, in draw(): a row for each name and its points between the rows
// `top` and `bottom` of the screen, as many as fit, with whoever leads in the `leader` colour.
// The game draws its own title and hint around it.
inline void leaderboard(int top, int bottom, Colour colour, Colour leader) { knob_leaderboard(top, bottom, colour, leader); }
// A block of pixels, each two bytes of RGB565 with the low byte first, row by row.
inline void pixels(int left, int top, int width, int height, const uint16_t *data) {
  knob_pixels(left, top, width, height, data, static_cast<uint32_t>(width) * height * 2);
}

// What most games do the same way. These are compiled into each game, so the engine knows
// nothing of them.

// A tap. The second of two quick taps is told as a double tap, and a game with no use for
// that takes it as a tap too.
inline bool is_tap(int gesture) { return gesture == static_cast<int>(Gesture::tap) || gesture == static_cast<int>(Gesture::double_tap); }

// A hold used to leave a game before and after play. Every hold is now the engine's, which
// opens its menu on one a game does nothing with, and "Abandon game" there leaves (owner,
// 2026-12-23, docs/style/knob.md, "Hold"). So this does nothing, and says whether the
// screen was held, for the games that still call it to be gone through.
inline bool left_on_hold(int gesture) { return gesture == static_cast<int>(Gesture::hold); }

// The names of everyone at the table, in seat order: who a game gives a place to in start().
inline std::vector<std::string> table() {
  std::vector<std::string> names;
  for (int seat = 0; seat < seats(); ++seat) names.push_back(seat_name(seat));
  return names;
}

// Tells every seat, every phone with no seat and every big screen the same thing.
inline void tell_everyone(std::string_view state) {
  for (int seat = -2; seat < seats(); ++seat) tell(seat, state);
}

// Text no wider than `room`, cut short if it must be.
inline std::string fit(Font font, std::string words, int room) {
  while (!words.empty() && (text_width(font, words) > room || words.back() == ' ')) words.pop_back();
  return words;
}

// The dial's words where a go-ahead is awaited, in Font::body: the game's own for a tap, such
// as "Tap to start", or who is waited for when it is the marshal's to give. It was "Ask the
// marshal", which told whoever held the knob neither who nor for what (playtest, 2026-12-15).
inline std::string go_words(std::string_view tap) { return marshalled() ? fit(Font::body, "Waiting for " + seat_name(marshal()), 300) : std::string(tap); }

// The largest of these fonts, given smallest first, that the words fit `room` in.
inline Font largest(std::initializer_list<Font> fonts, std::string_view words, int room) {
  Font best = *fonts.begin();
  for (const Font font : fonts)
    if (text_width(font, words) <= room) best = font;
  return best;
}

// A shape with round ends, `half` above and below its middle row: what a chip is drawn as.
// Things to be read out and not chosen from, a line each with a bullet before it and the
// bullets in a column (owner, 2026-12-24, of Christmas Cracker's answers, which ran on from
// the question as more lines of it). They are never chips: a chip is what can be tapped.
// `baseline` is the first line's, and `pitch` is from one line to the next.
inline void bulleted(Font font, const std::vector<std::string> &lines, int baseline, int pitch, Colour colour, int room = 270) {
  std::vector<std::string> shown;
  int widest = 0;
  for (const std::string &line : lines) {
    shown.push_back(fit(font, "\xE2\x80\xA2 " + line, room));
    widest = std::max(widest, text_width(font, shown.back()));
  }
  for (const std::string &line : shown) {
    text(font, line, screen_size / 2 - widest / 2 + text_width(font, line) / 2, baseline, colour);
    baseline += pitch;
  }
}

// Gold is what can be acted on now (docs/style/knob.md, "Colour").
constexpr Colour acting = rgb(255, 196, 64);

// The way on, where a go-ahead is awaited: a gold chip that says what comes next, such as
// "Next question", with its words' baseline where the line it replaces had its own. Where
// the go-ahead is the marshal's to give, a tap on the knob gives nothing, so there is no
// chip and the words say who is waited for (docs/style/knob.md, "What can be tapped").
// way_on() is the chip alone, for a tap that is the knob's own to take.
inline void way_on(std::string_view next, int baseline) {
  // Low on the round screen there is less room, so the words are in a smaller font there.
  const int row = baseline - 9, down = std::max(row + 20 - screen_size / 2, 0), glass = screen_size / 2 - 6;
  const int room = std::min(254, 2 * static_cast<int>(std::sqrt(static_cast<double>(std::max(glass * glass - down * down, 0)))));
  // The chip is the engine's, as every chip is (engine/wheel.h).
  const int32_t numbers[] = {screen_size / 2, row, 20, room, 0, acting, rgb(0, 0, 0), false, 0};
  knob_chip(next.data(), static_cast<uint32_t>(next.size()), numbers, sizeof numbers);
}
inline void go_on(std::string_view next, int baseline) {
  if (marshalled()) text(Font::body, go_words(next), screen_size / 2, baseline, rgb(255, 255, 255));
  else way_on(next, baseline);
}

// A clock as a ring of dots round the edge of the glass, in draw(). The last `lit` of `dots`
// are on, so as `lit` falls they go out one by one clockwise from the top.
inline void ring(int lit, int dots, Colour on, Colour off) {
  constexpr int radius = 171;
  for (int dot = 0; dot < dots; ++dot) {
    const double angle = (dot + 0.5) * 2 * 3.14159265358979 / dots;
    const bool is_on = dot >= dots - lit;
    disc(screen_size / 2 + static_cast<int>(std::lround(radius * std::sin(angle))), screen_size / 2 - static_cast<int>(std::lround(radius * std::cos(angle))),
         is_on ? 4 : 2, is_on ? on : off);
  }
}

// The game as it was when the last go-ahead was given, for back() to return to. A game whose
// rules are one value keeps one of these, and in go() says keep(game) before it moves on. In
// back(), where a step back is still fair, it says restore(game). forget() is for when it no
// longer is: once what the step led to has been shown or scored.
template <typename Rules> class Before {
 public:
  void keep(const Rules &rules) { kept_ = {rules}; }
  void forget() { kept_.clear(); }
  bool kept() const { return !kept_.empty(); }
  bool restore(Rules &rules) {
    if (kept_.empty()) return false;
    rules = std::move(kept_.back());
    kept_.clear();
    return true;
  }

 private:
  std::vector<Rules> kept_;  // One or none. A vector so that Rules needn't be made from nothing.
};

// Asks for draw() only when what the screen shows has changed. A game keeps one, and gives it
// every number its screen depends on each time something happens:
//   static Shown shown;  shown(phase, pick, count);
class Shown {
 public:
  template <typename... Parts> void operator()(Parts... parts) {
    std::vector<int> now{static_cast<int>(parts)...};
    if (now == last_) return;
    last_ = std::move(now);
    redraw();
  }

 private:
  std::vector<int> last_;  // Empty until the first time, which therefore always draws.
};

// Where the engine puts a phone's message before it calls said().
inline std::string inbox;
inline std::string_view message(int size) { return std::string_view(inbox).substr(0, size); }

// Builds the JSON a seat is told. Json().open('{').key("phase").value("lobby").close('}').text
struct Json {
  std::string text;

  Json &open(char bracket) {
    separate();
    text += bracket;
    comma_ = false;
    return *this;
  }
  Json &close(char bracket) {
    text += bracket;
    comma_ = true;
    return *this;
  }
  Json &key(std::string_view name) {
    value(name);
    text += ':';
    comma_ = false;
    return *this;
  }
  Json &value(std::string_view words) {
    separate();
    text += '"';
    for (const char character : words) {
      if (character == '"' || character == '\\') {
        text += '\\';
        text += character;
      } else if (static_cast<unsigned char>(character) < 0x20) {
        static constexpr char hex[] = "0123456789abcdef";
        text += "\\u00";
        text += hex[character >> 4];
        text += hex[character & 15];
      } else {
        text += character;
      }
    }
    text += '"';
    comma_ = true;
    return *this;
  }
  Json &value(const char *words) { return value(std::string_view(words)); }
  Json &value(const std::string &words) { return value(std::string_view(words)); }
  Json &value(int number) {
    separate();
    text += std::to_string(number);
    comma_ = true;
    return *this;
  }
  Json &value(bool flag) {
    separate();
    text += flag ? "true" : "false";
    comma_ = true;
    return *this;
  }

 private:
  void separate() {
    if (comma_) text += ',';
  }
  bool comma_ = false;
};

}  // namespace knob

// The engine asks where a message of this size can go.
KNOB_EXPORT(inbox) inline char *knob_inbox(int size) {
  knob::inbox.resize(size);
  return knob::inbox.data();
}
