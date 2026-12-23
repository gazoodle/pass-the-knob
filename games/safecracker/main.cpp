// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Safecracker as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the rules in
// game.h, which say what the game is. It is played on the knob alone. Who has it first is
// settled by spinning the knob (games/sdk/spinner.h), and from then on it changes hands by the
// engine's pass, which locks the knob until the next person holds the screen: a twist on the
// way must not turn the dial.
//
// What only whoever holds the knob may know is on the dial and nowhere else: the number at
// the top, the choice to share or to pocket, and "Locked". Every phone and big screen is told
// who has the knob and how the game stands (web/), and never the combination, the safe's
// kind, or that the loot has gone, until the table has named someone. safecracker_test.cpp
// checks that.
//
// The knob's clicks are the safe's, so the engine's clicks for the time are off.
//
// A hold leaves for the knob's menu only before a game and after one. During one the knob is
// gripped, and the engine's long hold stops any game (engine/stopping.h).
#include "game.h"
#include "choice.h"
#include "knob.h"
#include "spinner.h"

using namespace knob;
using namespace safecracker;

namespace {

constexpr Colour ground = rgb(14, 16, 22), siren = rgb(150, 24, 20), steel = rgb(96, 104, 120), gold = rgb(255, 196, 64);
constexpr Colour faint = rgb(170, 176, 196), green = rgb(90, 220, 120), red = rgb(240, 80, 70);
constexpr int middle = screen_size / 2;
constexpr int64_t settle_ms = 700;  // After the safe opens, before a tap can choose: the tap that tried the handle is often two.
// The clicks at each of the rules' levels, weakest first.
constexpr Click strengths[levels] = {Click::tick, Click::firm, Click::tap};
// The phases as the pages are told them. Choosing is told as cracking: nobody is to know.
constexpr const char *phase_names[] = {"ready", "cracking", "cracking", "passing", "opened", "alarm", "accusing", "verdict", "over"};
constexpr Choice loot{214}, suspects{206, true};

Spinner spinner;
Game game;
bool playing = false;       // A game has begun. Until then the knob is being spun for who goes first.
int choice = -1;            // In choosing: 0 to share, 1 to pocket, and neither until the knob is twisted.
int64_t choose_from = 0;    // When a tap may first choose.
int suspect = 0;            // In accusing: whose name is showing.
bool sure = false;          // And whether it has been tapped once, so that the next tap names them.
const char *aside = nullptr;  // A word for whoever is at the dial, until they next turn it.

uint32_t dice() { return knob::random(); }

// Someone's name. A knob with nobody at its table is played by whoever holds it.
std::string who(int seat) { return seats() > 0 ? seat_name(seat) : holder_name(); }

std::string of_safes() { return "Safe " + std::to_string(game.safe + 1) + " of " + std::to_string(safes); }

// Tells every phone and big screen how the game stands. Nothing in it changes when the loot
// is pocketed: the turns are the ones planned, and the thief is named only in the verdict.
void tell_all() {
  Json json;
  json.open('{').key("phase").value(playing ? phase_names[static_cast<int>(game.phase)] : "spin");
  if (playing) {
    json.key("solo").value(game.solo()).key("safe").value(game.safe + 1).key("safes").value(safes);
    json.key("holder").value(game.holder).key("turn").value(std::min(game.turn + 1, game.planned)).key("turns").value(game.planned);
    if (game.phase == Phase::opened) json.key("opener").value(game.opener);
    if (game.phase == Phase::accusing) json.key("found").value(game.found_empty);
    if (game.phase == Phase::verdict) json.key("thief").value(game.thief).key("accused").value(game.accused).key("caught").value(game.caught());
  }
  tell_everyone(json.close('}').text);
}

// Asks to be woken as each second of a turn goes, and at its end.
void wake() {
  if (game.phase != Phase::cracking && game.phase != Phase::choosing) return wake_at(-1);
  const int64_t left = game.ends - now();
  wake_at(left <= 0 ? game.ends : game.ends - (left - 1) / 1000 * 1000);
}

// Everyone's points, to the engine's leaderboard.
void report(bool final) {
  for (int seat = 0; seat < game.players; ++seat) score(seats() > 0 ? seat : holder, game.points[seat]);
  final ? finished() : scored();
}

// What follows from a change of phase: the pass, the go-ahead, the time, the log and the pages.
void follow(Phase before) {
  const Phase phase = game.phase;
  if (phase == before && phase != Phase::cracking) return;

  countdown(phase == Phase::cracking ? game.ends - turn_ms : 0, phase == Phase::cracking ? game.ends : 0);
  if (phase == Phase::passing) pass(game.holder, before == Phase::cracking ? "Say what you found" : of_safes());
  go_ahead(phase == Phase::opened || phase == Phase::alarm || phase == Phase::verdict ? (game.safe + 1 < safes ? "Next safe" : "The scores") : phase == Phase::over ? "Play again" : "");

  if (phase == Phase::cracking && before == Phase::ready) log(who(game.holder) + " is at the dial, on turn " + std::to_string(game.turn + 1) + " of safe " + std::to_string(game.safe + 1));
  if (phase == Phase::choosing) choice = -1, choose_from = now() + settle_ms, log(who(game.holder) + " opened the safe");
  if (phase == Phase::opened) log(who(game.opener) + " shared the loot"), report(false);
  if (phase == Phase::alarm) log("The alarm went with the loot still inside"), click(Click::buzz);
  if (phase == Phase::accusing) {
    suspect = 0, sure = false;
    log(game.found_empty ? who(game.holder) + " opened the safe and found it empty" : "The alarm went, and the loot has gone");
    click(Click::buzz);
  }
  if (phase == Phase::verdict) {
    log("The table named " + who(game.accused) + (game.caught() ? ", who had the loot" : ". " + who(game.thief) + " had it"));
    report(false);
  }
  if (phase == Phase::over) log("Every safe has been played"), report(true);

  tell_all();
  wake();
  redraw();
}

// A game begins with the knob in this seat's hands.
void begin(int first) {
  game.begin(seats(), first, dice);
  playing = true;
  aside = nullptr;
  log(game.solo() ? "One person plays alone" : "A game begins with " + std::to_string(game.players) + " at the table, and " + who(game.holder) + " has the knob");
  tell_all();
  redraw();
}

// A table spins for who has the knob first. One person alone has it already.
void set_up() {
  playing = false;
  go_ahead("");
  if (seats() < 2) return begin(0);
  spinner.begin();
  tell_all();
}

// A name in the largest of these fonts that it fits `room` in, cut short if it fits in none.
void name(std::initializer_list<Font> fonts, int seat, int row, int room, Colour colour) {
  const std::string said = who(seat);
  const Font font = largest(fonts, said, room);
  text(font, fit(font, said, room), middle, row, colour);
}

// The dial: its numbers as a ring of dots, turned so that the one chosen is at the top under
// a mark, and the seconds left at the foot.
void dial() {
  for (int number = 0; number < numbers; ++number) {
    const double angle = (number - game.dial.position) * 2 * 3.14159265358979 / numbers;
    disc(middle + static_cast<int>(std::lround(160 * std::sin(angle))), middle - static_cast<int>(std::lround(160 * std::cos(angle))), number % 5 == 0 ? 4 : 2, number == game.dial.position ? white : steel);
  }
  disc(middle, 38, 5, gold);
  const int left = static_cast<int>((game.ends - now() + 999) / 1000);
  text(Font::body, std::to_string(std::max(left, 0)), middle, 326, left <= 5 ? red : gold);
}

// Who goes on from a safe that is done with, in the words of the dial's foot.
void onward() { text(Font::body, go_words(game.safe + 1 < safes ? "Tap for the next safe" : "Tap for the scores"), middle, 300, gold); }

}  // namespace

KNOB_EXPORT(start) void start() {
  clock_felt(false);
  set_up();
}

// People may sit down while it is played. They are in the next game.
KNOB_EXPORT(seated) int seated(int) {
  tell_all();
  return 1;
}

KNOB_EXPORT(turned) void turned(int detents) {
  if (spinner.on()) return spinner.turned(detents);
  if (!playing) return;

  if (game.phase == Phase::cracking) {
    aside = nullptr;
    if (game.turned(detents)) click(strengths[game.level()]);
  } else if (game.phase == Phase::choosing) {
    // Silently: a click here would tell the table that the safe is open.
    choice = choice < 0 ? (detents > 0) : !choice;
  } else if (game.phase == Phase::accusing) {
    suspect = ((suspect + detents) % game.players + game.players) % game.players;
    sure = false;
    click(Click::tick);
  } else {
    return;
  }
  redraw();
}

KNOB_EXPORT(touched) void touched(int gesture, int x, int y, int, int) {
  if (spinner.on()) {
    if (left_on_hold(gesture)) return;
    if (spinner.touched(gesture)) begin(spinner.seat());
    return;
  }
  if (game.phase == Phase::over && left_on_hold(gesture)) return;
  if (!playing || !is_tap(gesture)) return;

  const Phase before = game.phase;
  if (before == Phase::ready) {
    click(Click::tap);
    game.start(now());
  } else if (before == Phase::cracking) {
    click(Click::tap);
    const Handle did = game.handle();
    if (did == Handle::locked) aside = "Locked";
    if (did == Handle::locked) log(who(game.holder) + " tried the handle, and the safe stayed locked");
  } else if (before == Phase::choosing) {
    if (now() < choose_from) return;
    const int chip = loot.pair_tapped(x, y);
    if (chip < 0 && choice < 0) return;
    const bool pocket = chip >= 0 ? chip : choice;
    game.choose(pocket);
    if (pocket) aside = "It's yours. Act natural", log(who(game.holder) + " pocketed the loot");
  } else if (before == Phase::accusing) {
    click(Click::tap);
    if (!sure) sure = true;
    else game.accuse(suspect);
  }
  follow(before);
  redraw();
}

// The knob has reached whoever it was passed to.
KNOB_EXPORT(passed) void passed(int) {
  const Phase before = game.phase;
  game.taken();
  aside = nullptr;
  follow(before);
}

// The go-ahead: on to the next safe, or another game.
KNOB_EXPORT(go) void go() {
  if (game.phase == Phase::over) return set_up();
  const Phase before = game.phase;
  game.next(dice);
  follow(before);
}

KNOB_EXPORT(woke) void woke() {
  if (spinner.on()) return spinner.woke();
  const Phase before = game.phase;
  if (game.tick(now())) return follow(before);
  wake();
  redraw();
}

KNOB_EXPORT(draw) void draw() {
  fill(playing && game.phase == Phase::alarm ? siren : ground);
  if (spinner.on()) return spinner.draw();
  if (!playing) return;

  switch (game.phase) {
    case Phase::ready:
      text(Font::note, of_safes() + ", turn " + std::to_string(game.turn + 1) + " of " + std::to_string(game.planned), middle, 62, faint);
      name({Font::small, Font::body, Font::large, Font::heading, Font::title}, game.holder, 128, 290, gold);
      text(Font::small, "You have " + std::to_string(turn_ms / 1000) + " seconds\nat the dial. Keep it\nwhere only you can see", middle, 172, white);
      text(Font::body, "Tap to start", middle, 278, gold);
      return;

    case Phase::cracking: {
      dial();
      text(Font::small, Dial::way(game.dial.wheel) > 0 ? "Twist right" : "Twist left", middle, 86, faint);
      text(Font::poster, std::to_string(game.dial.position), middle, 208, white);

      std::string so_far;
      for (int which = 0; which < wheels; ++which) so_far += (which ? "   " : "") + (which < game.dial.wheel ? std::to_string(game.dial.set[which]) : std::string("–"));
      text(Font::body, so_far, middle, 250, gold);
      text(Font::small, aside ? aside : "Tap to try the handle", middle, 282, aside ? red : faint);
      return;
    }

    case Phase::choosing:
      // The dial stays as it was round the edge, so that a glance across the table sees nothing new.
      dial();
      text(Font::body, "It's open!", middle, 104, white);
      text(Font::small, "Share the loot with\neveryone, or pocket it\nand say nothing", middle, 134, faint);
      loot.pair("Share", "Pocket", choice, green, gold);
      text(Font::note, "Twist, then tap", middle, 268, faint);
      return;

    case Phase::passing:
      return;  // The engine's own screen.

    case Phase::opened:
      text(Font::note, of_safes(), middle, 62, faint);
      text(Font::title, "Open!", middle, 118, green);
      name({Font::small, Font::body, Font::large}, game.opener, 164, 290, gold);
      text(Font::small, game.solo() ? "cracked it" : "cracked it and shared\nthe loot with everyone", middle, 198, white);
      return onward();

    case Phase::alarm:
      text(Font::note, of_safes(), middle, 62, white);
      text(Font::giant, "ALARM!", middle, 150, white);
      text(Font::small, "Nobody got in, so there's\nnothing for anyone", middle, 196, white);
      return onward();

    case Phase::accusing: {
      text(Font::body, game.found_empty ? "It's empty!" : "The alarm!", middle, 70, red);
      text(Font::small, "Someone has the loot.\nAgree who it was", middle, 100, white);
      std::vector<std::string> names;
      for (int seat = 0; seat < game.players; ++seat) names.push_back(who(seat));
      suspects.draw(names, suspect, sure ? red : gold);
      text(Font::small, sure ? "Tap again to name them" : "Twist to them, and tap", middle, 300, sure ? red : faint);
      return;
    }

    case Phase::verdict:
      text(Font::note, of_safes(), middle, 62, faint);
      if (game.caught()) {
        text(Font::title, "Caught!", middle, 118, green);
        name({Font::small, Font::body, Font::large}, game.thief, 164, 290, gold);
        text(Font::small, "had the loot, and loses\nit to everyone else", middle, 198, white);
      } else {
        name({Font::note, Font::small, Font::body}, game.accused, 100, 280, white);
        text(Font::small, "didn't take it. It was", middle, 132, faint);
        name({Font::small, Font::body, Font::large}, game.thief, 176, 290, gold);
        text(Font::small, "who keeps the lot", middle, 212, white);
      }
      return onward();

    case Phase::over:
      text(Font::note, "Safecracker", middle, 62, faint);
      leaderboard(82, 258, white, gold);
      text(Font::small, go_words("Tap to play again"), middle, 288, gold);
      text(Font::note, "Hold to leave", middle, 314, faint);
      return;
  }
}
