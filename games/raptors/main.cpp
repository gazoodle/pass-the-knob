// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Ravenous Raptors as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the
// rules in game.h. The holder looks into the pen from the bottom of the dial.
#include <cmath>
#include <utility>
#include "game.h"
#include "knob.h"
#include "practice.h"

using namespace knob;
using namespace raptors;

namespace {

constexpr Colour swamp = rgb(20, 60, 44), dim = rgb(10, 36, 26), gold = rgb(255, 196, 64), faint = rgb(160, 200, 170), red = rgb(230, 70, 50);
constexpr int middle = screen_size / 2;
constexpr int knob_raptor = 0;
// How often the phones are told where the food is during a round. Their pages carry each piece
// on at its speed between times, so this needn't be fast.
constexpr int64_t tick_ms = 200;

Game game;
int bite = 0;
// The game as it was before the round that is on, and how many were at the table then, for
// the marshal to call the round back to.
Before<Game> before;
int seats_before = 0;

bool timed() { return game.phase() == Phase::countdown || game.phase() == Phase::playing; }
int seconds(int64_t until) { return static_cast<int>(std::max<int64_t>(0, until - now() + 999) / 1000); }

// What every phone and big screen is told: the whole pen. web/table.js gives the page this and
// the phone's place at the table as one object, so no name here may be one of the table's
// (page, count, you, name, table).
std::string state() {
  static const char *const phases[] = {"lineup", "countdown", "playing", "result"};
  Json root;
  root.open('{').key("phase").value(phases[static_cast<int>(game.phase())]);
  root.key("step").value(game.step()).key("best").value(game.best());
  root.key("raptors").open('[');
  for (const Raptor &raptor : game.raptors()) {
    root.open('{').key("name").value(raptor.name).key("stash").value(raptor.stash).key("aim").value(raptor.aim);
    root.key("munches").value(raptor.munches).key("broken").value(raptor.broken_until > now()).close('}');
  }
  root.close(']').key("food").open('[');
  for (const Food &piece : game.food()) root.open('[').value(piece.id).value(piece.angle).value(piece.speed).close(']');
  return root.close(']').close('}').text;
}

// A round's stashes, for the engine's leaderboards: the knob's raptor, one for each seat in
// the pen, and then the knob's own raptors, which are on the round's and win no medal. Each
// round is a game of its own for the evening's medals.
void report() {
  for (int raptor = 0; raptor < game.count(); ++raptor) {
    const Raptor &one = game.raptors()[raptor];
    if (raptor == knob_raptor) score(holder, one.stash);
    else if (raptor < game.players()) score(raptor - 1, one.stash);
    else score(one.name, one.stash);
  }
  finished();
}

constexpr int64_t practice_ms = 15000;

// Moves the game on to now, and shows the dial and the phones whatever has changed.
void update() {
  static Phase was = Phase::lineup;
  game.tick(now());
  // A practice is half a minute, which is 15 seconds of a clock that goes at half speed while
  // a round's time runs (games/sdk/practice.h), so the food goes slowly.
  const int64_t ends_at = practising() ? game.go_at() + practice_ms : game.ends_at();
  if (practising() && game.phase() == Phase::playing && now() >= ends_at) return practised();

  if (std::exchange(was, game.phase()) != game.phase()) {
    if (game.phase() == Phase::playing) log("A round is off, with " + std::to_string(game.count()) + " raptors");
    if (game.phase() == Phase::result) log("The round ended, and the biggest stash was " + std::to_string(game.best()));
    if (game.phase() == Phase::result) report();
    // The end. The off is felt as the engine's "Go".
    if (game.phase() != Phase::countdown && game.phase() != Phase::playing) click(Click::tap);
  }

  // The dial is drawn again only when it has something new to show.
  const Raptor &mine = game.raptors()[knob_raptor];
  static Shown shown;
  if (game.phase() == Phase::playing) redraw();
  else shown(game.phase(), seconds(game.go_at()), seconds(game.ends_at()), mine.aim, mine.stash, game.count());

  // The table passes on only what has changed. The seconds to the off are the engine's to
  // count, as a Get Ready on the dial and every page, and the round's time its to tell (knob.h).
  tell_everyone(state());
  get_ready(timed() ? game.go_at() : 0, timed() ? ends_at : 0);

  // What the table gives its go-ahead for (knob.h). A round that is on can be called back,
  // until it has ended.
  if (!timed()) before.forget();
  go_ahead(game.phase() == Phase::lineup ? "Start the round" : game.phase() == Phase::result ? "Go again" : "", true, before.kept());

  if (timed()) wake_at(now() + tick_ms);

  // What the knob says of each step, while the game is practised.
  if (game.phase() == Phase::lineup) coach("Each of you is a raptor at the edge of a pen, with food going round the middle. This practice is half a minute, with the food going slowly.");
  if (game.phase() == Phase::countdown) coach("Turn your head left, ahead or right, and munch what is in front of you. On the knob, twist and tap. Munch at a neighbour's fence to break it.", "twist");
}

}  // namespace

KNOB_EXPORT(start) void start() {
  // The knob is twisted and tapped all through a round, and each of those is felt, so the
  // round's time is not (owner, 2026-12-15).
  clock_felt(false);
  // Whoever holds the knob has the first raptor, under the name the table has for them, and
  // whoever is at the table already has one, up to the most a pen takes.
  game.name_knob(holder_name());
  for (const std::string &name : table()) game.join(name);
  log("A new pen, with " + std::to_string(game.count()) + " raptors");
  update();
}

// Someone who sits down late gets a raptor at the next round.
KNOB_EXPORT(seated) int seated(int seat) {
  game.join(seat_name(seat));
  update();
  return 1;
}

// A click of the knob is a step of the head.
KNOB_EXPORT(turned) void turned(int detents) {
  if (!game.turn(knob_raptor, detents, now())) return;
  click(Click::tick);
  update();
}

// A tap munches, in a round. Between rounds the tap that started one is now the table's
// go-ahead, which the engine takes.
KNOB_EXPORT(touched) void touched(int gesture, int, int, int, int) {
  // In a round the knob is gripped, and a grip must not ask whether to stop the game, as a
  // hold the game has no use for does (the engine's). Drawing again is the use.
  if (timed() && gesture == static_cast<int>(Gesture::hold)) return redraw();
  if ((!timed() && left_on_hold(gesture)) || !is_tap(gesture) || game.phase() != Phase::playing) return;
  if (now() < game.raptors()[knob_raptor].munch_at) return;
  bite = game.munch(knob_raptor, now());
  if (bite) click(Click::tap);
  update();
}

// The go-ahead: a round's countdown starts.
KNOB_EXPORT(go) void go() {
  Game was = game;
  if (practising() && game.phase() == Phase::result) return practised();  // The food ran out first.
  if (!game.next(now(), knob::random())) return;
  before.keep(was), seats_before = seats();
  update();
}

// The marshal calls back a round that is counting down or on: it was started too soon.
// Whoever sat down since still has their raptor.
KNOB_EXPORT(back) int back() {
  if (!timed() || !before.restore(game)) return 0;
  for (int seat = seats_before; seat < seats(); ++seat) game.join(seat_name(seat));
  log("The round was called back");
  update();
  return 1;
}

// What a phone's page sends: "l" or "r" for a step of its raptor's head, and "m" for a munch.
KNOB_EXPORT(said) void said(int seat, int size) {
  const std::string_view words = message(size);
  if (words == "m") {
    if (game.munch(seat + 1, now()) == 0) return;
  } else if ((words != "l" && words != "r") || !game.turn(seat + 1, words == "r" ? 1 : -1, now())) {
    return;
  }
  update();
}

KNOB_EXPORT(woke) void woke() { update(); }

KNOB_EXPORT(draw) void draw() {
  const Raptor &mine = game.raptors()[knob_raptor];
  fill(swamp);

  switch (game.phase()) {
    case Phase::lineup:
      text(Font::plain, "Hold to leave", middle, 42, faint);
      text(Font::heading, "Ravenous\nRaptors", middle, 104, gold);
      text(Font::small, "Twist to turn your head\nTap to munch", middle, 200, faint);
      text(Font::small, std::to_string(game.count()) + " raptors", middle, 258, faint);
      text(Font::body, go_words("Tap to start"), middle, 300, white);
      break;

    case Phase::countdown:  // The engine draws this one: its Get Ready.
      break;

    case Phase::playing: {
      constexpr int centre = 164;
      const auto spot = [](int angle, int radius, int size, Colour colour) {
        const double radians = angle * (2 * 3.14159265358979 / circle);
        disc(middle - static_cast<int>(std::lround(radius * std::sin(radians))),
             centre + static_cast<int>(std::lround(radius * std::cos(radians))), size, colour);
      };
      disc(middle, centre, 111, faint);
      disc(middle, centre, 109, dim);
      for (int i = 1; i < game.count(); ++i) spot(game.home(i), 111, 10, red);
      const bool lean = std::abs(mine.aim) == 2;
      const int head = -mine.aim * game.step();
      const int target = game.target();
      for (int i = -4; i <= 4; ++i) spot(head + i * game.step() / 8, 111, 4, lean ? red : gold);
      for (const Food &piece : game.food()) spot(piece.angle, 89, 5, faint);
      if (target >= 0) {
        const int angle = game.food()[target].angle;
        spot(angle, 89, 11, white);
        spot(angle, 89, 8, gold);
      }
      spot(0, 119, 13, gold);
      spot(0, 119, 6, dim);
      text(Font::note, std::to_string(seconds(game.ends_at())) + "s", middle, 39, faint);
      text(Font::giant, std::to_string(mine.stash), middle, 180, gold);
      text(Font::reading, "Your stash", middle, 210, faint);
      const char *hint = lean ? "Tap to raid" : target >= 0 ? "Tap to munch" : "Twist to aim";
      if (now() < mine.munch_at) hint = bite == 1 ? "Got it!" : bite == 2 ? "Fence down!" : "Missed!";
      text(Font::small, hint, middle, 323, white);
      break;
    }

    // The round is the engine's leaderboard, as every game's is: everyone's stash, best first.
    case Phase::result:
      text(Font::plain, "The round", middle, 46, faint);
      leaderboard(66, 266, white, gold);
      text(Font::body, go_words("Tap to go again"), middle, 296, white);
      text(Font::plain, "Hold to leave", middle, 326, faint);
      break;
  }
}
