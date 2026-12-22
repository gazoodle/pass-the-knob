// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Hot Potato as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the rules in
// game.h. It is played on the knob alone, which goes from hand to hand against a fuse nobody
// can see. Who has it first is settled by spinning the knob (games/sdk/spinner.h).
//
// The knob changes hands to a count, "Hand it to Hazel, 3, 2, 1", and not by the engine's
// pass with its hold of the glass (owner, 2026-12-17): the count is part of the game. While
// it runs nothing done to the knob counts, so a twist or a touch on the way does no harm,
// and the fuse waits. The next task is up when it ends, whether the knob has arrived or not.
//
// The fuse is felt: a tick, faster as it burns. A bang is a rumble.
//
// A twist is asked for exactly: a click too many starts it again, and some are so many one
// way and then so many back (owner, 2026-12-17, who found any number of clicks one way too
// easy).
//
// Every phone and big screen is told who has the knob, what they were asked to do and
// everyone's lives (web/). Nobody is told the fuse.
//
// A hold leaves for the knob's menu only when no game is on. During one the knob is gripped
// and snatched, and a hold must not end it: the engine's long hold stops any game
// (engine/stopping.h).
#include "game.h"
#include "knob.h"
#include "practice.h"
#include "spinner.h"

using namespace knob;
using namespace hotpotato;

namespace {

constexpr Colour ground = rgb(30, 20, 18), blast = rgb(168, 30, 22), hot = rgb(255, 128, 40), gold = rgb(255, 196, 64);
constexpr Colour faint = rgb(190, 172, 162), dim = rgb(96, 78, 72), good = rgb(90, 200, 120), heart = rgb(244, 80, 80);
constexpr int middle = screen_size / 2;
constexpr int64_t rumble_ms = 150;  // Between the taps of a bang.
constexpr int64_t frame_ms = 100;   // How often the dial is drawn while it waits to be left alone.
constexpr const char *phase_names[] = {"ready", "task", "swap", "bang", "over"};

Spinner spinner;
Game game;
int64_t next_tick = 0;  // When the fuse next ticks.
uint16_t best = 0;      // The most tasks one person alone has done.
bool beaten = false;    // The go just finished is the best yet.

uint32_t dice() { return knob::random(); }

// A task in words, as the dial heads it and the pages say it.
std::string asks(const Task &task) {
  switch (task.kind) {
    case Kind::dial: return "Twist to " + std::to_string(task.to);
    case Kind::taps: return "Tap " + std::to_string(task.need) + " times";
    case Kind::swipes: return "Swipe";
    case Kind::spots: return "Tap the spots";
    case Kind::wind: return std::string(task.way > 0 ? "Twist right" : "Twist left") + (task.then == 0 ? "" : task.way > 0 ? ", then left" : ", then right");
    case Kind::hands_off: return "Hands off!";
  }
  return "";
}

// The practice round (games/sdk/practice.h): three tasks with no fuse, and then one short
// fuse that everyone can see, on the dial's edge and on every page as the game's time.
constexpr int practice_tasks = 3;
constexpr int64_t no_fuse_ms = 60 * 60 * 1000, shown_fuse_ms = 10000;
bool fuse_shown() { return practising() && !game.solo() && game.done >= practice_tasks && game.phase == Phase::task; }

// What the knob says of each step, while the game is practised.
void coached() {
  if (!practising()) return;
  if (spinner.on()) return coach("Put the knob flat in the middle of the table and spin it. Whoever it points at goes first.", "palm");
  switch (game.phase) {
    case Phase::ready:
      if (game.lives.empty()) return coach("Twist to choose: pass it round the table, or solo against the clock. Then tap.", "twist");
      return coach("Tap to light the fuse. In a game nobody can see how long it is. In this practice the first three tasks have no fuse.");
    case Phase::task:
      if (fuse_shown()) return coach("Now a fuse of 10 seconds, shown round the edge. Whoever has a task in front of them when it goes off loses a life.");
      return coach(game.solo() ? "Do each task as fast as you can. How many can you do before the time runs out?" : "Do what the knob says, as fast as you can. When it's done, the knob goes to the next person.");
    case Phase::swap: return coach("Hand the knob on while it counts 3, 2, 1. Nothing done to it counts until then, and the fuse waits.");
    case Phase::bang: return coach("Bang! In a game that is a life lost, and it is over when someone has none left. Tap to go on.");
    default: return;
  }
}

// Tells every phone and big screen where the game is. The fuse is never in it, and
// tools/monkey checks that.
void tell_all() {
  // While the knob is spun for who goes first, no game has begun, and it is one for the table.
  const bool solo = game.solo() && !spinner.on();
  Json json;
  json.open('{').key("phase").value(spinner.on() ? "spin" : phase_names[static_cast<int>(game.phase)]).key("solo").value(solo);
  if (game.passing && !spinner.on()) {
    json.key("passing").value(true).key("done").value(game.done);
  } else if (!game.solo() && !spinner.on()) {
    json.key("holder").value(game.holder).key("lives").open('[');
    for (const int lives : game.lives) json.value(lives);
    json.close(']');
  }
  if (!solo && game.phase == Phase::task) json.key("task").value(asks(game.task));
  if (solo && game.phase == Phase::over) json.key("done").value(game.done).key("best").value(static_cast<int>(best)).key("beaten").value(beaten);
  tell_everyone(json.close('}').text);
  coached();
}

// Asks to be woken when the dial next has news: a tick of the fuse or its end, a beat of the
// count, a second of one person's time, or the next tap of a bang's rumble.
void wake() {
  const int64_t time = now();
  int64_t at = -1;
  const auto by = [&at](int64_t when) { at = at < 0 ? when : std::min(at, when); };

  if (game.phase == Phase::task) {
    by(game.bang_at);
    by(game.solo() ? game.bang_at - (game.bang_at - time - 1) / 1000 * 1000 : next_tick);
    // A task finished by waiting: the lights of "Hands off!" come on meanwhile.
    if (game.task.due() >= 0) by(game.task.kind == Kind::hands_off ? std::min(time + frame_ms, game.task.due()) : game.task.due());
  } else if (game.phase == Phase::swap) {
    by(game.until - (game.beat(time) - 1) * beat_ms);
  } else if (game.phase == Phase::bang && time < game.until) {
    by(std::min(time + rumble_ms, game.until));
  }
  wake_at(at);
}

// Everyone's lives are their scores, and the last of them gives the medals.
void report(bool final) {
  for (int seat = 0; seat < game.players(); ++seat) score(seat, game.lives[seat]);
  final ? finished() : scored();
}

// The game is over: someone has no lives left, or one person's time is up.
void ended() {
  if (!game.solo()) {
    log(seat_name(game.holder) + " has no lives left, so the game is over");
    return report(true);
  }

  countdown(0, 0);
  beaten = game.done > best;
  if (beaten) {
    best = static_cast<uint16_t>(game.done);
    if (!save("best", {reinterpret_cast<const char *>(&best), sizeof best})) log("The best couldn't be kept on the card");
  }
  log("Time is up with " + std::to_string(game.done) + " done" + (beaten ? ", the best yet" : ""));
}

// What follows from something done to the knob, or from time passing: what the hand feels,
// the log, and what everyone is told.
void follow(Did did, Phase before) {
  if (did == Did::nothing) return;
  const int64_t time = now();
  const Phase phase = game.phase;
  // A task done, a bang and the knob's arriving are felt more than a step on the way.
  const bool arrived = before == Phase::swap && phase == Phase::task;
  click(did == Did::done || did == Did::bang || arrived ? Click::tap : Click::tick);

  if (practising() && !game.solo()) {
    // No fuse to speak of, until three tasks are done and the knob is on its way to the fourth.
    if (before == Phase::ready && phase == Phase::task) game.fuse = no_fuse_ms, game.bang_at = time + no_fuse_ms;
    if (did == Did::done && game.done == practice_tasks) game.fuse = game.left = shown_fuse_ms;
    if (before == Phase::bang && phase != Phase::bang) return practised();
    countdown(fuse_shown() ? game.bang_at - game.fuse : 0, fuse_shown() ? game.bang_at : 0);
  }
  if (before == Phase::ready && phase == Phase::task) {
    if (game.solo()) countdown(time, game.bang_at);
    if (game.passing) log("Pass the potato");
    else log(game.solo() ? "One person's time begins" : seat_name(game.holder) + " lit a fuse of " + std::to_string(game.fuse / 1000) + " seconds");
  }
  if (phase == Phase::task && before != Phase::task) next_tick = time + game.tick_ms(time);
  if (phase == Phase::swap && before == Phase::task) log(game.passing ? "Pass it on" : "The knob goes to " + seat_name(game.holder));
  if (phase == Phase::bang && game.passing) log("Bang after " + std::to_string(game.done) + " passes");
  else if (phase == Phase::bang && before == Phase::task) {
    const int lives = game.lives[game.holder];
    log("The fuse went off on " + seat_name(game.holder) + ", who has " + (lives == 1 ? "1 life" : std::to_string(lives) + " lives") + " left");
    report(false);
  }
  if (phase == Phase::over && before != Phase::over) ended();

  tell_all();
  wake();
  redraw();
}

// A game begins with the knob in this seat's hands.
void begin(int first) {
  game.begin(seats(), first);
  log(game.solo() ? "One person plays alone" : "A game begins with " + std::to_string(game.players()) + " at the table, and " + seat_name(game.holder) + " has the knob");
  tell_all();
  wake();
  redraw();
}

// A table spins for who has the knob first. One person alone has it already.
void set_up() {
  if (seats() < 2) return begin(0);
  spinner.begin();
  tell_all();
}

// An arrow with its middle at (x, y): 0 up, 1 right, 2 down, 3 left. The engine draws
// rectangles and discs, so its head is rows that widen from the tip.
void arrow(int x, int y, int towards, int size, Colour colour) {
  constexpr int across[] = {0, 1, 0, -1}, down[] = {-1, 0, 1, 0};
  const int ax = across[towards], ay = down[towards], thick = size / 3;

  for (int back = 0; back <= size; ++back) {
    const int row_x = x + ax * (size - back), row_y = y + ay * (size - back);
    if (ax == 0) rect(row_x - back, row_y, 2 * back + 1, 1, colour);
    else rect(row_x, row_y - back, 1, 2 * back + 1, colour);
  }
  if (ax == 0) rect(x - thick, std::min(y, y - ay * size), 2 * thick + 1, size + 1, colour);
  else rect(std::min(x, x - ax * size), y - thick, size + 1, 2 * thick + 1, colour);
}

// A name in the largest of these fonts that it fits `room` in, cut short if it fits in none.
void name(std::initializer_list<Font> fonts, int seat, int row, int room, Colour colour) {
  const std::string who = seat_name(seat);
  const Font font = largest(fonts, who, room);
  text(font, fit(font, who, room), middle, row, colour);
}

void hearts(int lives, int row) {
  std::string all;
  for (int life = 0; life < lives; ++life) all += life ? " ❤" : "❤";
  if (lives > 0) text(Font::large, all, middle, row, heart);
  else text(Font::body, "No lives left", middle, row, white);
}

void task() {
  const Task &task = game.task;
  const std::string left = std::to_string(task.need - task.done);

  // One person alone sees their time, a dot a second, and how many they have done. They are
  // drawn first, so that a spot at the foot of the glass lies over the count.
  if (game.solo()) {
    ring(static_cast<int>((game.bang_at - now() + 999) / 1000), static_cast<int>(solo_ms / 1000), hot, dim);
    text(Font::note, std::to_string(game.done) + " done", middle, 326, faint);
  }
  if (fuse_shown()) ring(static_cast<int>((game.bang_at - now() + 999) / 1000), static_cast<int>(shown_fuse_ms / 1000), hot, dim);
  const char *const twist = task.heading() > 0 ? "Twist right" : "Twist left";
  if (task.kind != Kind::spots) text(Font::title, task.kind == Kind::wind ? twist : asks(task), middle, 100, task.kind == Kind::hands_off ? hot : white);

  switch (task.kind) {
    case Kind::dial: {
      const bool there = task.at == task.to;
      text(Font::poster, std::to_string(task.at), middle, 224, there ? good : white);
      text(Font::body, there ? "Now tap!" : "then tap", middle, 286, there ? gold : faint);
      break;
    }
    case Kind::taps:
      text(Font::poster, left, middle, 224, hot);
      text(Font::body, "to go", middle, 286, faint);
      break;
    case Kind::wind: {
      // The clicks left this way. On the last of them it must rest, or be turned back, and
      // one more starts it all again.
      const bool there = task.done == task.goal();
      const std::string back = std::string(task.way > 0 ? "left " : "right ") + std::to_string(task.then);
      for (const int x : {62, 298}) arrow(x, 190, task.heading() > 0 ? 1 : 3, 22, gold);
      text(Font::poster, std::to_string(task.goal() - task.done), middle, 224, there ? good : hot);
      if (task.far) text(Font::body, "Too far! Start again", middle, 286, hot);
      else if (!task.last()) text(Font::body, (there ? "Now " : "then ") + back, middle, 286, there ? gold : faint);
      else text(Font::body, there ? "Hold it there" : "clicks to go", middle, 286, there ? gold : faint);
      break;
    }
    case Kind::swipes:
      for (int swipe = 0; swipe < steps; ++swipe) arrow(84 + 96 * swipe, 204, task.step[swipe], 34, swipe < task.done ? good : swipe == task.done ? gold : dim);
      break;
    case Kind::spots: {
      const int x = middle + spot_across[task.step[task.done]], y = middle + spot_down[task.step[task.done]];
      disc(x, y, 38, white);
      disc(x, y, 32, hot);
      text(Font::small, "Tap the\nspot", middle, 172, white);
      break;
    }
    case Kind::hands_off: {
      // A row of ten lights, which come on as the knob is left alone.
      const int lit = static_cast<int>((now() - task.since) * 10 / hands_off_ms);
      text(Font::body, "Don't touch me", middle, 160, white);
      for (int light = 0; light < 10; ++light) disc(72 + 24 * light, 222, 8, light < lit ? good : dim);
      break;
    }
  }
}

}  // namespace

KNOB_EXPORT(start) void start() {
  load("best", 0, &best, sizeof best);
  set_up();
  redraw();
}

// Someone who sits down is in the next game. A second person sitting down while one waits to
// play alone makes it a game for the table.
KNOB_EXPORT(seated) int seated(int) {
  if (!spinner.on() && ((game.solo() && game.phase != Phase::task) ||
      (game.passing && game.phase == Phase::ready && seats() >= 2))) set_up();
  tell_all();
  redraw();
  return 1;
}

KNOB_EXPORT(turned) void turned(int detents) {
  if (spinner.on()) return spinner.turned(detents);
  if (game.phase == Phase::ready && game.lives.empty()) {
    game.passing = !game.passing;
    click(Click::tick);
    tell_all();
    return redraw();
  }
  const Phase before = game.phase;
  follow(game.turned(detents, now(), dice), before);
}

KNOB_EXPORT(touched) void touched(int gesture, int x, int y, int, int) {
  if (spinner.on()) {
    if (!left_on_hold(gesture) && spinner.touched(gesture)) begin(spinner.seat());
    return;
  }
  const Phase before = game.phase;
  if ((before == Phase::over || (before == Phase::ready && game.lives.empty()) ||
       (before == Phase::bang && game.passing)) && left_on_hold(gesture)) return;
  // A practice ends with its bang, or with one person's time.
  if (practising() && is_tap(gesture) && (before == Phase::over || (before == Phase::bang && now() >= game.until))) return practised();
  if (before == Phase::bang && game.passing && seats() >= 2 && is_tap(gesture) && now() >= game.until) return set_up();
  // While the knob is counted across it is gripped, and a grip must not ask whether to stop
  // the game, as a hold the game has no use for does (the engine's). Drawing again is the use.
  if (before == Phase::swap && gesture == static_cast<int>(Gesture::hold)) return redraw();

  // After a game, a tap plays another: whoever went out lights the first fuse.
  if (before == Phase::over) {
    if (!is_tap(gesture)) return;
    click(Click::tap);
    return game.solo() ? set_up() : begin(game.holder);
  }

  const int64_t time = now();
  const int swipe = gesture - static_cast<int>(Gesture::north);
  follow(is_tap(gesture) ? game.tapped(x, y, time, dice) : swipe >= 0 && swipe < 4 ? game.swiped(swipe, time, dice) : game.fumbled(time, dice), before);
}

// The clock: the fuse ticks and goes off, the count goes down, the knob has been left alone.
KNOB_EXPORT(woke) void woke() {
  if (spinner.on()) return spinner.woke();
  const int64_t time = now();
  const Phase before = game.phase;
  const Did did = game.tick(time, dice);
  if (did != Did::nothing) return follow(did, before);

  if (game.phase == Phase::task && !game.solo() && time >= next_tick) {
    click(Click::tick);
    next_tick = time + game.tick_ms(time);
  } else if (game.phase == Phase::swap) {
    click(Click::tick);
  } else if (game.phase == Phase::bang && time < game.until) {
    click(Click::tap);
  }
  wake();
  redraw();
}

KNOB_EXPORT(draw) void draw() {
  fill(game.phase == Phase::bang && !spinner.on() ? blast : ground);
  if (spinner.on()) return spinner.draw();

  switch (game.phase) {
    case Phase::ready:
      if (game.lives.empty()) {
        text(Font::title, game.passing ? "Pass it on" : "Solo", middle, 96, hot);
        text(Font::small, game.passing ? "Do the task, then pass.\nHolding it at the bang?\nYou lose!" :
             "How many can you do\nin 30 seconds?", middle, 134, white);
        if (!game.passing && best > 0) text(Font::note, "Best: " + std::to_string(best), middle, 192, faint);
        text(Font::body, "Tap to start", middle, 236, gold);
        text(Font::small, game.passing ? "Twist for solo" : "Twist to pass it on", middle, 273, white);
        text(Font::note, "Hold to leave", middle, 308, faint);
      } else {
        text(Font::note, "Hot Potato", middle, 62, faint);
        name({Font::small, Font::body, Font::large, Font::heading, Font::title}, game.holder, 132, 290, gold);
        hearts(game.lives[game.holder], 180);
        text(Font::body, "Tap to light\nthe fuse", middle, 236, white);
      }
      return;

    case Phase::task:
      return task();

    case Phase::swap:
      if (game.passing) text(Font::title, "Pass it on!", middle, 128, gold);
      else {
        text(Font::body, "Hand it to", middle, 92, faint);
        name({Font::small, Font::body, Font::large, Font::heading, Font::title}, game.holder, 150, 300, gold);
      }
      text(Font::poster, std::to_string(game.beat(now())), middle, 264, white);
      return;

    case Phase::bang:
      text(Font::giant, "BANG!", middle, 132, white);
      if (game.passing) {
        text(Font::body, "You lose!", middle, 180, white);
        text(Font::small, std::to_string(game.done) + (game.done == 1 ? " pass" : " passes"), middle, 215, white);
        if (now() >= game.until) text(Font::small, "Tap to play again", middle, 270, gold);
        text(Font::note, "Hold to leave", middle, 304, white);
        return;
      }
      name({Font::small, Font::body, Font::large}, game.holder, 182, 290, white);
      hearts(game.lives[game.holder], 230);
      if (now() >= game.until) text(Font::small, game.out() ? "Tap for the scores" : "Tap to go on", middle, 290, gold);
      return;

    case Phase::over:
      if (game.solo()) {
        text(Font::body, "Time's up", middle, 84, white);
        text(Font::giant, std::to_string(game.done), middle, 166, gold);
        text(Font::small, "done", middle, 198, white);
        if (beaten) text(Font::note, "Your best yet", middle, 238, gold);
        else if (best > 0) text(Font::note, "The best is " + std::to_string(best), middle, 238, faint);
        text(Font::small, "Tap to go again", middle, 284, gold);
        text(Font::note, "Hold to leave", middle, 312, faint);
      } else {
        // Who went out, because the scores below have room only for those who did best.
        const std::string out = seat_name(game.holder) + " is out";
        text(largest({Font::note, Font::small}, out, 230), fit(Font::note, out, 230), middle, 62, hot);
        leaderboard(82, 258, white, gold);
        text(Font::small, "Tap to play again", middle, 288, gold);
        text(Font::note, "Hold to leave", middle, 314, faint);
      }
      return;
  }
}
