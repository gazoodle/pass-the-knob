// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The horse race as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the rules
// in game.h. Whoever holds the knob rides its horse by rocking it left and right, and the dial
// shows only that horse: which way to go next, and its place, and a tap jumps a hurdle. A
// controller the marshal gave to a seat rides that seat's horse with its triggers, LT left and
// RT right, and its A jumps. A solo cup goes straight to the countdown. Every
// phone and every big screen is told the same thing, the whole field, and the page (web/)
// picks out its own horse. The knob's rider goes by the name the table has for whoever holds
// the knob, and the cup's points are the engine's leaderboard. A hold leaves for the knob's menu, except during a race, when a
// small hand gripping the glass must not end it. Between races the marshal can end the cup from
// their phone as well.
#include <utility>
#include "game.h"
#include "knob.h"
#include "practice.h"

using namespace knob;
using namespace horserace;

namespace {

constexpr Colour turf = rgb(14, 70, 38), rail = rgb(8, 44, 24), gold = rgb(255, 196, 64), faint = rgb(160, 200, 170);
constexpr int middle = screen_size / 2;
// How often the phones are told where the horses are during a race. Their pages glide each
// horse from one place to the next, so this needn't be fast.
constexpr int64_t tick_ms = 200;
// How far a controller's trigger, out of 255, is pressed, and how far back it must come before
// it presses again, so a trigger resting half down doesn't stride.
constexpr int trigger_pressed = 128, trigger_released = 64;

Game game;
// The game as it was before the race that is on, and how many were at the table then, for the
// marshal to call the race back to.
Before<Game> before;
int seats_before = 0;

bool timed() { return game.phase() == Phase::countdown || game.phase() == Phase::racing; }
int seconds_to_go() { return game.phase() == Phase::countdown ? static_cast<int>((game.go_at() - now() + 999) / 1000) : 0; }

// What every phone and big screen is told: the whole field. web/table.js gives the page this
// and the phone's place at the table as one object, so no name here may be one of the table's
// (page, count, you, name, table).
std::string state() {
  static const char *const phases[] = {"lineup", "countdown", "racing", "result", "finished"};
  Json root;
  root.open('{').key("phase").value(phases[static_cast<int>(game.phase())]);
  root.key("race").value(game.race()).key("races").value(races);
  root.key("riders").open('[');
  for (int rider = 0; rider < game.count(); ++rider) {
    const Rider &horse = game.riders()[rider];
    root.open('{').key("name").value(horse.name);
    root.key("at").value(horse.distance / (track / 1000));  // Thousandths of the track.
    root.key("place").value(game.position(rider)).key("points").value(horse.points);
    root.key("waiting").value(game.waiting(rider)).close('}');
  }
  root.close(']').key("hurdles").open('[');
  for (int hurdle = 0; hurdle < game.hurdles_now(); ++hurdle) root.value(horserace::hurdle(hurdle) / (track / 1000));
  return root.close(']').close('}').text;
}

// The cup's points, for the engine's leaderboards: the knob's rider, a horse for each seat in
// order, and then the knob's spare horses, which are on the cup's and win no medal.
void report() {
  for (int rider = 0; rider < game.count(); ++rider) {
    const Rider &horse = game.riders()[rider];
    if (rider == knob_rider) score(holder, horse.points);
    else if (rider <= seats()) score(rider - 1, horse.points);
    else score(horse.name, horse.points);
  }
  if (game.phase() == Phase::finished) finished(); else scored();
}

// Moves the game on to now, and shows the dial and the phones whatever has changed.
void update() {
  static Phase was = Phase::lineup;
  game.tick(now(), knob::random());

  if (std::exchange(was, game.phase()) != game.phase()) {
    const std::string race = "Race " + std::to_string(game.race());
    if (game.phase() == Phase::countdown) log(race + " is about to start");
    if (game.phase() == Phase::racing) log(race + " is off");
    if (game.phase() == Phase::result || game.phase() == Phase::finished) log(race + " went to " + game.riders()[game.winner()].name);
    if (game.phase() == Phase::finished) log("The cup went to " + game.riders()[game.leader()].name);
    if (game.phase() == Phase::result || game.phase() == Phase::finished) report();
    // The end of a race. The off is felt as the engine's "Go".
    if (game.phase() != Phase::countdown && game.phase() != Phase::racing) click(Click::tap);
  }

  // The dial is drawn again only when it has something new to show.
  const Rider &mine = game.riders()[knob_rider];
  static Shown shown;
  shown(game.phase(), seconds_to_go(), mine.last, game.position(knob_rider), mine.distance, game.count(), std::hash<std::string>{}(mine.name), game.waiting(knob_rider), game.race());

  // The table passes on only what has changed. The seconds to the off are the engine's to
  // count, as a Get Ready on the dial and every page (knob.h): the time begins at the off,
  // and a race may run this long.
  tell_everyone(state());
  const bool counting = game.phase() == Phase::countdown;
  get_ready(counting ? game.go_at() : 0, counting ? game.go_at() + longest_ms : 0);

  // What the table gives its go-ahead for (knob.h). A race that is off can be called back,
  // until it has a result.
  if (!timed()) before.forget();
  static const char *const awaited[] = {"Start the race", "", "", "Next race", "New cup"};
  go_ahead(awaited[static_cast<int>(game.phase())], game.phase() != Phase::finished, before.kept());

  if (timed()) wake_at(now() + tick_ms);

  // What the knob says of each step, while the game is practised (games/sdk/practice.h).
  switch (game.phase()) {
    case Phase::lineup: return coach("Everyone has a horse. This practice is two short races, and the second has hurdles.");
    case Phase::countdown:
      if (game.race() > 1) return;
      return coach("On your phone, tap Left and Right in turn to gallop. The same side twice does nothing. Whoever holds the knob rocks it one way, then the other.", "twist");
    case Phase::result: return coach("Places win points for the cup. Next come hurdles: your horse stops at each until you press Jump on your phone, or tap the knob.", "tap");
    default: return;
  }
}

// "1 rider", "5 riders".
std::string riders() { return std::to_string(game.count()) + (game.count() == 1 ? " rider" : " riders"); }

void new_cup() {
  log("A new cup, with " + riders());
  if (seats() == 0) game.next(now(), knob::random());
}

const char *ordinal(int place) {
  static const char *const names[] = {"", "1st", "2nd", "3rd", "4th", "5th", "6th", "7th", "8th", "9th", "10th", "11th", "12th", "13th"};
  return names[place];
}

// A broad arrow across the upper half of the glass: the way to twist next.
void arrow(bool right) {
  constexpr int shaft = 110, thick = 36, head = 60, spread = 45, row = 138;
  const int join = right ? middle + 25 : middle - 25;  // Where the shaft meets the head.
  rect(right ? join - shaft : join, row - thick / 2, shaft, thick, gold);
  for (int line = -spread; line <= spread; ++line) {
    const int length = head - std::abs(line) * head / spread;
    if (length > 0) rect(right ? join : join - length, row + line, length, 1, gold);
  }
}

}  // namespace

KNOB_EXPORT(start) void start() {
  // Whoever holds the knob rides its horse, under the name the table has for them, and
  // whoever is at the table already has a horse.
  game.name_knob(holder_name());
  for (const std::string &name : table()) game.join(name);
  new_cup();
  update();
}

// Someone who sits down late gets a horse too, at the start of whatever race is on.
KNOB_EXPORT(seated) int seated(int seat) {
  game.join(seat_name(seat));
  update();
  return 1;
}

// Strides are felt and seen on the dial at once. The phones hear of them at the next tick.
KNOB_EXPORT(turned) void turned(int detents) {
  if (!game.twist(detents, now())) return;
  click(Click::tick);
  redraw();
}

// A hold leaves, except during a race, when a tap jumps a hurdle. The tap that moved the game
// on is now the table's go-ahead, which the engine takes.
KNOB_EXPORT(touched) void touched(int gesture, int, int, int, int) {
  if (!timed()) left_on_hold(gesture);
  // In a race the knob is gripped and rocked, and a grip must not ask whether to stop the
  // game, as a hold the game has no use for does (the engine's). Drawing again is the use.
  else if (gesture == static_cast<int>(Gesture::hold)) redraw();
  else if (gesture == static_cast<int>(Gesture::tap) && game.jump(knob_rider)) click(Click::tap), redraw();
}

// A controller of a seat's: a trigger pressed is a stride on its side, and its A jumps, as a
// tap on the knob does. Both triggers together were the jump until 2026-12-15: fingers that
// gallop overlap, so every horse jumped each hurdle as it arrived and nobody saw one stop.
// While a race is on or counting down the game takes all the controller does, so that its A
// can't jump the knob's horse; otherwise it works the knob.
KNOB_EXPORT(pad) int pad(int seat, int buttons, int, int, int, int, int, int lt, int rt) {
  struct Held {
    bool left = false, right = false, a = false;
  };
  static Held held[12];  // The table seats twelve.
  if (seat < 0 || seat >= 12) return 0;

  Held &was = held[seat];
  const auto down = [](bool before, int value) { return before ? value > trigger_released : value >= trigger_pressed; };
  const Held is{down(was.left, lt), down(was.right, rt), (buttons & 1) != 0};
  const bool left = is.left && !was.left, right = is.right && !was.right, jumps = is.a && !was.a;
  was = is;

  if (left) game.stride(seat + 1, Side::left, now());
  if (right) game.stride(seat + 1, Side::right, now());
  if (jumps) game.jump(seat + 1);
  return timed();
}

// The go-ahead: the first race or the next, or after the last a new cup's line-up.
KNOB_EXPORT(go) void go() {
  Game was = game;
  // A practice is a race without hurdles and one with.
  if (practising() && game.race() >= 2 && (game.phase() == Phase::result || game.phase() == Phase::finished)) return practised();
  if (!game.next(now(), knob::random())) return;
  if (timed()) before.keep(was), seats_before = seats();
  if (game.phase() == Phase::lineup) new_cup();
  update();
}

// The marshal calls back a race that is counting down or running: it was started too soon.
// Whoever sat down since still has their horse.
KNOB_EXPORT(back) int back() {
  if (!timed() || !before.restore(game)) return 0;
  for (int seat = seats_before; seat < seats(); ++seat) game.join(seat_name(seat));
  log("The race was called back");
  update();
  return 1;
}

// What a phone's page sends: "go" and its strides in order, as "go lrlr", a few times a second
// while its buttons are being pressed, with a "j" where its Jump button was. And "end"
// from the marshal between races, which leaves the cup as a hold on the knob does: in a
// playtest on 2026-12-14 the phones had only "I'm ready" after a race, and nobody could say no.
KNOB_EXPORT(said) void said(int seat, int size) {
  const std::string_view words = message(size);
  if (words == "end" && seat == marshal() && !timed()) {
    log("Leaving, because the marshal ended the cup");
    return quit();
  }
  if (words.substr(0, 3) != "go ") return;
  for (const char side : words.substr(3)) {
    if (side == 'j') game.jump(seat + 1);
    else game.stride(seat + 1, side == 'l' ? Side::left : side == 'r' ? Side::right : Side::none, now());
  }
}

KNOB_EXPORT(woke) void woke() { update(); }

KNOB_EXPORT(draw) void draw() {
  const Rider &mine = game.riders()[knob_rider];
  const std::string of = std::string(ordinal(game.position(knob_rider))) + " of " + std::to_string(game.count());
  fill(turf);

  switch (game.phase()) {
    case Phase::lineup:
      text(Font::plain, "Hold to leave", middle, 42, faint);
      text(Font::title, "Horse Race", middle, 112, gold);
      text(Font::plain, "Riding the knob", middle, 162, faint);
      text(Font::body, mine.name, middle, 196, white);
      text(Font::small, riders(), middle, 240, faint);
      text(Font::body, go_words("Tap to start"), middle, 296, white);
      break;

    case Phase::countdown:  // The engine draws this one: its Get Ready.
      break;

    case Phase::racing: {
      if (mine.place != 0) {
        text(Font::giant, ordinal(mine.place), middle, 170, gold);
      } else if (game.waiting(knob_rider)) {
        text(Font::title, "Tap to jump", middle, 150, gold);
      } else {
        const bool right = mine.last != Side::right;
        text(Font::body, right ? "Twist right" : "Twist left", middle, 68, white);
        arrow(right);
      }
      text(Font::large, of, middle, 236, white);
      // How far along the track.
      constexpr int length = 220, thick = 14;
      rect(middle - length / 2, 262, length, thick, rail);
      rect(middle - length / 2, 262, length * (mine.distance / 100) / (track / 100), thick, gold);
      for (int hurdle = 0; hurdle < game.hurdles_now(); ++hurdle)
        rect(middle - length / 2 + length * (horserace::hurdle(hurdle) / 100) / (track / 100) - 2, 256, 4, thick + 12, white);
      break;
    }

    case Phase::result:
      text(Font::plain, "Race " + std::to_string(game.race()) + " of " + std::to_string(races), middle, 46, faint);
      text(Font::giant, ordinal(mine.place), middle, 128, gold);
      text(Font::body, game.riders()[game.winner()].name, middle, 182, white);
      text(Font::small, "won the race", middle, 210, faint);
      text(Font::small, std::to_string(mine.points) + (mine.points == 1 ? " point" : " points") + " so far", middle, 248, faint);
      text(Font::body, go_words("Tap for the next race"), middle, 296, white);
      text(Font::plain, "Hold to leave", middle, 326, faint);
      break;

    // The cup is the engine's leaderboard, as every game's is: everyone's points, best first.
    case Phase::finished:
      text(Font::plain, "The cup", middle, 46, faint);
      leaderboard(66, 266, white, gold);
      text(Font::body, go_words("Tap for a new cup"), middle, 296, white);
      text(Font::plain, "Hold to leave", middle, 326, faint);
      break;
  }
}
