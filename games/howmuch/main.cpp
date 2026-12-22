// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// How Much of a Knob? as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the
// rules in game.h. It is played on the knob alone, which goes from hand to hand: whoever has
// it reads a behaviour out and sets what it deserves in secret, the engine passes the knob to
// the next person (knob::pass()), and they set what the table thinks it was given. Taking the
// knob is all that moves the game on, so no go-ahead is asked for, as the owner ruled for
// Round the Houses on 2026-12-16. Who scores first is settled by spinning the knob
// (games/sdk/spinner.h), and they then hold it, so the first turn has no pass.
//
// The behaviours are the pack's `behaviours` file, one to a line, dealt in a shuffled order
// that is kept on the card, so none comes again until all have been out.
//
// Every phone and big screen is told the behaviour, who scored it and who guesses, and the
// table's points (web/). Nobody is told what was set until both are shown. The best a table
// of each size has scored is kept on the card.
//
// A hold leaves for the knob's menu only before a round, the spin included, and after one. During a round the
// knob is gripped by people who are arguing, and a hold must not end it: the engine's long
// hold stops any game (engine/stopping.h).
#include <cmath>
#include "deck.h"
#include "game.h"
#include "knob.h"
#include "practice.h"
#include "spinner.h"
#include "words.h"

using namespace knob;
using namespace howmuch;

namespace {

constexpr Colour ground = rgb(20, 24, 34), gold = rgb(255, 196, 64), faint = rgb(150, 160, 184);
constexpr int middle = screen_size / 2;
constexpr const char *phase_names[] = {"waiting", "handing", "reading", "rating", "guessing", "reveal", "summary"};
constexpr const char *end_words[] = {"Perfectly reasonable", "Absolute Knob"};

std::vector<std::string> behaviours;
Deck deck;
int showing = -1;  // Which behaviour is out, once one is.
Game game;
bool shared = false;  // Two turns on one dial, with no named seats.
Spinner spinner;  // Chooses who scores first, before a table's first round.
uint8_t best[13] = {};  // The most a table of each size has scored in a round, 2 to 12 people.
bool beaten = false;    // The round just finished is the best yet for a table its size.

// The colour of a place on the scale: green at the reasonable end, through gold, to red.
Colour shade(int at) {
  constexpr int stops[][3] = {{90, 200, 120}, {255, 196, 64}, {240, 80, 70}};
  const int leg = at < centre ? 0 : 1, part = at - leg * centre;
  const auto mix = [&](int which) { return stops[leg][which] + (stops[leg + 1][which] - stops[leg][which]) * part / centre; };
  return rgb(mix(0), mix(1), mix(2));
}

// Where a place on the scale is on the glass. The scale is an arc of 240 degrees, from the
// lower left, round the top, to the lower right.
constexpr int scale_radius = 152;
double angle(int at) { return (-120 + 24 * at) * 3.14159265358979 / 180; }
int across(int at) { return middle + static_cast<int>(std::lround(scale_radius * std::sin(angle(at)))); }
int down(int at) { return middle - static_cast<int>(std::lround(scale_radius * std::cos(angle(at)))); }

void scale() {
  for (int at = lowest; at <= highest; ++at) disc(across(at), down(at), 6, shade(at));
  text(Font::reading, "Reasonable", 92, 290, shade(lowest));
  text(Font::reading, "Knob", 284, 290, shade(highest));
}

// The words with someone's name in, or those without where the name is too long for the room.
std::string named(Font font, const std::string &with, const char *without, int room) {
  return text_width(font, with) <= room ? with : without;
}

// What the knob says of each step, while the game is practised (games/sdk/practice.h).
void coached() {
  if (spinner.on()) return coach("Put the knob flat in the middle of the table and spin it. Whoever it points at goes first.", "palm");
  switch (game.phase) {
    case Phase::reading: return coach("Read it out to the table, then tap.");
    case Phase::rating: return coach("Twist to what it deserves, from 0, perfectly reasonable, to 10, absolute knob, then tap. In a game it is your secret. This once the knob will tell.", "twist");
    case Phase::handing: return coach(shared ? "Pass the knob to the next person, who holds the screen to take it." : "The knob goes to the next person, who presses and holds the screen to take it.", "pass");
    case Phase::guessing: return coach("This once you are told: they gave it " + std::to_string(game.secret) + ". In a game, everyone but the scorer agrees a guess. Twist to it and tap.");
    case Phase::reveal: return coach("The gold dot is what they gave it. Spot on is 2 points for the whole table, and one out is 1.");
    default: return;
  }
}

// Tells every phone and big screen where the game is. What was set is told only once both
// are shown, and tools/monkey checks that.
void tell_all() {
  const bool out = showing >= 0 && game.phase != Phase::waiting && game.phase != Phase::summary && !(game.phase == Phase::handing && game.secret < 0);
  Json json;
  json.open('{').key("phase").value(spinner.on() ? "spin" : phase_names[static_cast<int>(game.phase)]);
  json.key("turn").value(game.turns).key("turns").value(game.players).key("score").value(game.score).key("most").value(game.most());
  if (shared) json.key("shared").value(true);
  else if (game.players > 0) json.key("rater").value(game.rater).key("guesser").value(game.guesser());
  if (out) json.key("behaviour").value(behaviours[showing]);
  if (game.phase == Phase::reveal) json.key("secret").value(game.secret).key("guess").value(game.guess).key("points").value(game.points());
  if (!shared && game.phase == Phase::summary) json.key("best").value(static_cast<int>(best[game.players])).key("beaten").value(beaten);
  tell_everyone(json.close('}').text);
  coached();
}

// The next behaviour, for whoever has the knob.
void deal() {
  showing = deck.deal();
  if (!deck.keep()) log("Which behaviours have been out couldn't be kept on the card, so some may come round again");
  if (!shared) log("\"" + behaviours[showing] + "\" is out, for " + seat_name(game.rater) + " to score");
}

// The table's first round begins, with whoever the spin chose holding the knob.
void begin(int first) {
  if (!game.begin(shared ? fewest : seats(), first)) return;
  if (!shared) log("A round begins with " + std::to_string(game.players) + " at the table, and " + seat_name(game.rater) + " scores first");
  game.taken();
  deal();
}

// The round is over, and its score is kept if no table this size has done better.
void sum_up() {
  uint8_t &record = best[game.players];
  beaten = game.score > record;
  if (beaten) {
    record = static_cast<uint8_t>(game.score);
    if (!save("best", {reinterpret_cast<const char *>(best), sizeof best})) log("The best score couldn't be kept on the card");
  }
  log("The round is over: " + std::to_string(game.score) + " out of " + std::to_string(game.most()) + (beaten ? ", the best yet for a table this size" : ""));
}

void notice(const char *words) {
  text(Font::body, words, middle, 150, white);
  text(Font::small, "Hold to leave", middle, 290, faint);
}

// The dial while a score is set: the scale with its pointer, the number, and the behaviour.
void setting(const std::string &asks, const char *hint) {
  scale();
  disc(across(game.pointer), down(game.pointer), 14, white);
  disc(across(game.pointer), down(game.pointer), 10, shade(game.pointer));

  text(Font::note, asks, middle, 64, faint);
  text(Font::giant, std::to_string(game.pointer), middle, 150, white);
  if (game.pointer == lowest || game.pointer == highest) text(Font::small, end_words[game.pointer == highest], middle, 180, shade(game.pointer));
  text_centred(block({Font::reading, Font::note, Font::small}, behaviours[showing], 196, 60), middle, 226, faint);
  text(Font::note, hint, middle, 322, gold);
}

}  // namespace

KNOB_EXPORT(start) void start() {
  // The behaviours, one to a line.
  std::string list;
  char part[1024];
  for (int got; (got = read("behaviours", list.size(), part, sizeof part)) > 0;) list.append(part, got);
  for (size_t at = 0; at < list.size();) {
    const size_t end = std::min(list.find('\n', at), list.size());
    if (end > at) behaviours.push_back(list.substr(at, end - at));
    at = end + 1;
  }

  if (behaviours.empty()) log("The pack has no behaviours in it, so there is nothing to play");
  else deck.open("deck", behaviours.size());
  load("best", 0, best, sizeof best);

  shared = !behaviours.empty() && seats() == 0;
  if (shared) begin(0);
  else if (!behaviours.empty() && seats() >= fewest) spinner.begin();
  tell_all();
  redraw();
}

// Someone who sits down is in the next round, and the second to sit down has the knob spun
// for the first.
KNOB_EXPORT(seated) int seated(int) {
  if (!behaviours.empty() && game.phase == Phase::waiting && !spinner.on() && seats() >= fewest) spinner.begin();
  tell_all();
  redraw();
  return 1;
}

KNOB_EXPORT(passed) void passed(int) {
  game.taken();
  if (game.phase == Phase::reading) deal();
  tell_all();
  redraw();
}

KNOB_EXPORT(woke) void woke() { spinner.woke(); }

KNOB_EXPORT(turned) void turned(int detents) {
  if (spinner.on()) return spinner.turned(detents);
  if (!game.turn(detents)) return;
  click(Click::tick);
  redraw();
}

KNOB_EXPORT(touched) void touched(int gesture, int, int, int, int) {
  const bool between = (shared && game.phase == Phase::reading) || behaviours.empty() || game.phase == Phase::waiting || game.phase == Phase::summary;
  if (between && left_on_hold(gesture)) return;
  if (spinner.on()) {
    if (!spinner.touched(gesture)) return;
    begin(spinner.seat());
    tell_all();
    return redraw();
  }
  if (shared && game.phase == Phase::handing) {
    if (gesture == static_cast<int>(Gesture::hold)) passed(0);
    return;
  }
  // A practice is one behaviour.
  if (is_tap(gesture) && practising() && game.phase == Phase::reveal) return practised();
  if (!is_tap(gesture) || behaviours.empty() || !game.tap(shared ? fewest : seats())) return;
  click(Click::tap);

  // What the tap led to.
  if (game.phase == Phase::reading) {
    deal();
  } else if (!shared && game.phase == Phase::handing) {
    log(seat_name(game.rater) + " has scored it");
    pass(game.guesser(), "Now guess their score");
  } else if (!shared && game.phase == Phase::reveal) {
    log(seat_name(game.rater) + " gave it " + std::to_string(game.secret) + " and the table said " + std::to_string(game.guess) + ", for " + std::to_string(game.points()));
  } else if (game.phase == Phase::summary) {
    if (!shared) sum_up();
  }
  tell_all();
  redraw();
}

KNOB_EXPORT(draw) void draw() {
  fill(ground);
  if (behaviours.empty()) return notice("This pack has no\nbehaviours in it");
  if (spinner.on()) return spinner.draw();

  switch (game.phase) {
    case Phase::waiting:
      return notice("This takes two or\nmore at the table");

    case Phase::handing:
      if (shared) {
        text(Font::body, "Pass the Knob", middle, 148, white);
        text(Font::small, "Next player", middle, 204, faint);
        text(Font::small, "Hold to guess", middle, 248, gold);
      }
      return;

    case Phase::reading:
      text(Font::note, shared ? "Read this out" : named(Font::note, seat_name(game.rater) + ", read this out", "Read this out", 200), middle, 60, faint);
      text_centred(block({Font::plain, Font::body, Font::large, Font::heading}, behaviours[showing], 264, 168), middle, 176, white);
      text(Font::small, "Tap when it's read", middle, 304, gold);
      return;

    case Phase::rating:
      return setting(shared ? "Twist in secret" : "Your score, in secret", "Tap to hide it");

    case Phase::guessing:
      return setting(shared ? "Twist to guess" : named(Font::note, "What did " + seat_name(game.rater) + " give it?", "What did they give it?", 200), "Tap to reveal");

    case Phase::reveal: {
      // The table's guess is a ring and the score it was given a gold disc that fits inside
      // it, so a bullseye looks like one.
      scale();
      disc(across(game.guess), down(game.guess), 15, white);
      disc(across(game.guess), down(game.guess), 11, ground);
      disc(across(game.secret), down(game.secret), 9, gold);

      const int out = std::abs(game.secret - game.guess);
      const std::string verdict = out == 0 ? "Bullseye! 2 points" : out == 1 ? "One out. 1 point" : std::to_string(out) + " out. No points";
      text(Font::note, shared ? "They gave it" : named(Font::note, seat_name(game.rater) + " gave it", "They gave it", 200), middle, 64, faint);
      text(Font::giant, std::to_string(game.secret), middle, 146, gold);
      text(Font::small, "The table said " + std::to_string(game.guess), middle, 182, white);
      text(Font::body, verdict, middle, 226, game.points() ? gold : faint);
      text(Font::note, game.turns >= game.players ? "Tap for the scores" : "Tap for the next", middle, 322, gold);
      return;
    }

    case Phase::summary: {
      const int record = shared ? 0 : best[game.players];
      const std::string size = std::to_string(game.players) + " of you";
      text(Font::body, "Round over", middle, 84, white);
      text(Font::giant, std::to_string(game.score), middle, 166, gold);
      text(Font::small, "out of " + std::to_string(game.most()), middle, 198, white);
      if (beaten) text(Font::note, "The best yet for " + size, middle, 238, gold);
      else if (record > 0) text(Font::note, "The best for " + size + " is " + std::to_string(record), middle, 238, faint);
      text(Font::small, "Tap to play on", middle, 284, gold);
      text(Font::note, "Hold to leave", middle, 312, faint);
      return;
    }
  }
}
