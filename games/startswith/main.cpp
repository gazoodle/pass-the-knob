// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Starts With… as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the rules in
// game.h. The knob is passed to whoever spins next (knob::pass()), and a twist spins it for
// the round's letter. While everyone writes on their phones the dial shows the letter, with a
// ring that empties as the time goes. Then the round is marked a question at a time, with
// everyone's answers to it on the phones and the big screen at once. A tap on the knob goes
// on to the next question. Only what a phone disputes comes to the knob, where whoever holds
// it enters the table's decision: a twist changes it and a tap enters it. A hold opens a
// short menu, to end the round or the game or to leave, so that a hand on the glass ends
// nothing by accident.
//
// The questions are the pack's `questions` file: twelve sets of eighteen, a line each, with a
// blank line between sets. Which set the next game starts on is kept on the card.
//
// The scores are told to the engine only when the game is over, so that nobody sees the
// leaderboard part way and gives up. A phone is told its own points as they are won.
//
// What a phone says:
//   answer <question> <words>   What is in one of its boxes now.
//   challenge <question> <seat> Doubts that the seat's answer to the question will do.
//   same <question> <seat>      Says its own answer to it is the same as that seat's.
// Both name the question, and are not taken once the knob has gone on from it: a press made
// as the holder tapped landed on the next question's answer (playtest, 2026-12-15).
//   side <seat> <side>          Puts its own seat in a side, or with 0 in none.
// and what only the marshal (engine/table.h) may say:
//   side <seat> <side>          Puts anyone in a side.
//   length <0 or 1>             A long game, or with 1 a short one.
#include <charconv>
#include <iterator>
#include <utility>
#include "game.h"
#include "knob.h"

using namespace knob;
using namespace startswith;

namespace {

constexpr Colour ground = rgb(8, 44, 66), gold = rgb(255, 196, 64), faint = rgb(160, 198, 216), urgent = rgb(255, 110, 90),
                 dim = rgb(34, 82, 108), good = rgb(120, 224, 146),
                 ivory = rgb(243, 234, 211), ivory_edge = rgb(176, 160, 124), ink = rgb(8, 8, 10), ink_faint = rgb(170, 158, 132), ivory_lit = rgb(255, 252, 240);
constexpr int middle = screen_size / 2;
// The countdown is the letters whirling, a new one this often, and then the last three seconds
// with the letter standing still.
constexpr int64_t whirl_ms = 90, settled_ms = 3000;
const char *const title = "Starts With...";

std::vector<std::string> asks;  // Every question, set by set. Empty if the pack's are missing.
int first_set = 0;              // The set of questions this game's first round uses.
Game game;
bool passing = false;  // The knob is on its way to whoever spins, and the engine has the screen.
bool flipped = false;  // A twist has changed the decision the dial is offering to enter.
int menu = -1;         // Which line of the menu is chosen, or -1 while it is shut.
// The game as it was at the last go-ahead, for the marshal to take back a round that was
// started too soon.
Before<Game> before;

void read_questions() {
  std::string text;
  char part[1024];
  for (int got; (got = read("questions", text.size(), part, sizeof part)) > 0;) text.append(part, got);
  for (size_t at = 0; at < text.size();) {
    const size_t end = std::min(text.find('\n', at), text.size());
    if (end > at) asks.push_back(text.substr(at, end - at));
    at = end + 1;
  }
  if (asks.size() == static_cast<size_t>(sets * most_questions)) return;
  log("The pack has " + std::to_string(asks.size()) + " questions and the game needs " + std::to_string(sets * most_questions) + ", so it can't be played");
  asks.clear();
}

const std::string &ask(int question) { return asks[game.set() * most_questions + question]; }
bool marking() { return game.phase() == Phase::marking; }
// The letter the whirl shows at one of its steps: in no order, and never the same twice
// running. It was the letters in order, which the owner saw as A to Z (2026-12-16).
char whirled(int64_t step) {
  const auto at = [](int64_t of) {
    uint32_t mixed = static_cast<uint32_t>(of) * 2654435761u;
    mixed ^= mixed >> 15;
    return (mixed * 2246822519u >> 16) % letters.size();
  };
  const size_t here = at(step);
  return letters[here == at(step - 1) ? (here + 1) % letters.size() : here];
}

// The round's letter on an ivory tile, as in a word game, so that an "O" inside the ring of
// the time is not taken for a clock (owner, 2026-12-15). The whirl's letters are fainter.
// ponytail: the paint is flat black, because text is drawn in one colour. A sheen across it,
// as the pages have, needs the letter handed over as pixels.
void tile(char letter, bool settled) {
  constexpr int size = 124, left = middle - size / 2, top = 96, corner = 14;
  const auto rounded = [&](int down, Colour colour) {
    rect(left + corner, top + down, size - 2 * corner, size, colour);
    rect(left, top + down + corner, size, size - 2 * corner, colour);
    for (const int x : {left + corner, left + size - corner - 1})
      for (const int y : {top + down + corner, top + down + size - corner - 1}) disc(x, y, corner, colour);
  };
  rounded(5, ivory_edge);  // The tile's thickness, below it.
  rounded(0, ivory);
  // The letter is cut into the tile and painted: the cut's upper edge is in shadow and its
  // lower edge catches the light, with the paint between them (owner, 2026-12-16).
  const std::string cut(1, letter);
  constexpr int baseline = top + size / 2 + 34;
  text(Font::poster, cut, middle - 1, baseline - 2, ivory_edge);
  text(Font::poster, cut, middle + 1, baseline + 2, ivory_lit);
  text(Font::poster, cut, middle, baseline, settled ? ink : ink_faint);
}

// During the countdown, whether the letters have stopped whirling.
bool settled() { return game.phase() != Phase::countdown || now() >= game.go_at() - settled_ms; }
Mark mark(int seat) { return game.mark(seat); }
// The decision the dial offers on what is disputed. Untwisted, it leaves things as they are:
// a doubted answer stands and two answers are not the same, so a tap meant for "next"
// changes nothing (one such tap made Brazil the same as Belgium, playtest, 2026-12-15).
bool allow() { return game.dispute() && game.dispute()->same ? flipped : !flipped; }
const std::string &answer(int seat) { return game.players()[seat].answers[game.question()]; }

// What a seat's phones are told. web/table.js gives the page this and the phone's place at the
// table as one object, so no name here may be one of the table's (page, count, you, name,
// table, knob, ages, display, leaderboard). A phone is told its own answers and nobody else's
// until their question is marked, and a big screen is never told an answer before then.
std::string state(int seat) {
  static const char *const phases[] = {"sides", "spin", "countdown", "writing", "marking", "marked", "finished"};
  static constexpr char marks[] = "nvis";  // As Mark, a letter each. "w" is for a question not marked yet.
  const Phase phase = game.phase();
  const bool player = seat >= 0 && seat < game.count();
  const int boxes = game.length().questions;

  Json root;
  root.open('{').key("phase").value(phases[static_cast<int>(phase)]).key("passing").value(passing).key("missing").value(asks.empty());
  root.key("can_start").value(game.can_start()).key("rounds").value(game.length().rounds).key("boxes").value(boxes);
  root.key("round").value(game.round()).key("spinner").value(game.spinner());
  root.key("sides").open('[');
  for (const Player &who : game.players()) root.value(who.side);
  root.close(']');
  if (player) root.key("points").value(game.points(seat));

  // The round: its letter once it has stopped whirling, and its questions.
  if (phase >= Phase::countdown && phase <= Phase::marked && !asks.empty()) {
    if (settled()) root.key("letter").value(std::string(1, game.letter()));
    root.key("asks").open('[');
    for (int question = 0; question < boxes; ++question) root.value(ask(question));
    root.close(']');
  }

  // A player's own sheet, and how each answer was marked.
  if (player && phase >= Phase::writing && phase <= Phase::marked) {
    const Player &who = game.players()[seat];
    root.key("mine").open('[');
    for (int question = 0; question < boxes; ++question) root.value(who.answers[question]);
    root.close(']').key("off").open('[');
    for (int question = 0; question < boxes; ++question)
      if (game.off_letter(seat, question)) root.value(question);
    std::string marked;
    for (int question = 0; question < boxes; ++question)
      marked += phase == Phase::marked || question < game.marked() ? marks[static_cast<int>(who.marks[question])] : 'w';
    root.close(']').key("marks").value(marked);
  }

  if (game.all_done()) root.key("done").value(true);  // The round is ending early.

  // The big screen's table while everyone writes: who has put anything against each question.
  if (seat == -2 && phase == Phase::writing) {
    root.key("who").open('[');
    for (int question = 0; question < boxes; ++question) {
      root.open('[');
      for (int other = 0; other < game.count(); ++other)
        if (!game.players()[other].answers[question].empty()) root.value(other);
      root.close(']');
    }
    root.close(']');
  }

  // The marking: the question, everyone's answer to it with what it is worth as things stand
  // and which others it is the same as, and what the table is deciding now.
  if (marking()) {
    const std::vector<int> group = game.groups();
    root.key("question").value(game.question()).key("shown").open('[');
    for (int other = 0; other < game.count(); ++other) {
      if (mark(other) == Mark::nothing) continue;
      root.open('{').key("who").value(other).key("answer").value(answer(other));
      root.key("mark").value(std::string(1, marks[static_cast<int>(mark(other))])).key("group").value(group[other]).close('}');
    }
    root.close(']');
    if (const Dispute *asked = game.dispute()) root.key("dispute").open('{').key("same").value(asked->same).key("by").value(asked->by).key("about").value(asked->about).close('}');
  }

  // The end: everyone's points, and each side's average in tenths of a point.
  if (phase == Phase::finished) {
    root.key("scores").open('[');
    for (int other = 0; other < game.count(); ++other) root.value(game.points(other));
    root.close(']').key("side_scores").open('[');
    for (int side = 1; side <= game.count(); ++side) {
      if (std::none_of(game.players().begin(), game.players().end(), [&](const Player &who) { return who.side == side; })) continue;
      root.open('{').key("side").value(side).key("tenths").value(game.side_tenths(side)).close('}');
    }
    root.close(']');
  }
  return root.close('}').text;
}

// Says what the game's time is, for the pages, and asks to be woken when the dial next has news: the next letter of the whirl, or the next
// second of the countdown or of the writing.
void clock() {
  const bool timed = game.phase() == Phase::countdown || game.phase() == Phase::writing;
  countdown(timed ? game.go_at() : 0, timed ? game.ends_at() : 0);

  const int64_t time = now(), settles = game.go_at() - settled_ms;
  const auto next_second = [&](int64_t until) { return time + (until > time ? (until - time - 1) % 1000 + 1 : 0); };
  if (game.phase() == Phase::countdown) wake_at(time < settles ? std::min(time + whirl_ms, settles) : next_second(game.go_at()));
  else if (game.phase() == Phase::writing) wake_at(next_second(game.ends_at()));
}

// What the table gives its go-ahead for (knob.h): the start and each next round, with
// everyone ready, and playing again. None while the menu is open, whose taps are its own. A
// round can be taken back until its writing is over.
void await() {
  const Phase phase = game.phase();
  const bool last = game.round() >= game.length().rounds;
  if (phase != Phase::spin && phase != Phase::countdown && phase != Phase::writing) before.forget();
  const char *const what = menu >= 0 ? ""
                           : phase == Phase::sides ? (game.can_start() && !asks.empty() ? "Start the game" : "")
                           : phase == Phase::marked ? (last ? "The final scores" : "Next round")
                           : phase == Phase::finished ? "Play again" : "";
  go_ahead(what, phase == Phase::sides || (phase == Phase::marked && !last), before.kept());
}

// Shows the dial and the phones whatever has changed.
void update() {
  for (int seat = -2; seat < seats(); ++seat) tell(seat, state(seat));
  redraw();
  clock();
  await();
}

// The knob goes to whoever spins next.
void pass_on() {
  passing = true;
  pass(game.spinner());
}

// The scores go to the engine, for its leaderboard and the evening's medals, and the card is
// told which set of questions the next game starts on.
void report() {
  for (int seat = 0; seat < game.count(); ++seat) score(seat, game.points(seat));
  finished();
  first_set = (first_set + std::max(game.round(), 1)) % sets;
  const char kept = static_cast<char>(first_set);
  if (!save("set", {&kept, 1})) log("Where the questions had got to couldn't be kept on the card, so the next game starts on the same ones");
}

// A new game for the table as it is, with the sides and the length the last one had.
void new_game() {
  Game fresh(first_set);
  fresh.choose(game.length());
  for (int seat = 0; seat < seats(); ++seat) fresh.side(fresh.join(), seat < game.count() ? game.players()[seat].side : 0);
  game = fresh;
  passing = false, flipped = false, menu = -1;
}

// What the dial and a phone both do.
bool begin() {
  if (asks.empty() || !game.start()) return false;
  log(std::string("A new ") + (game.length().rounds == long_game.rounds ? "long" : "short") + " game for " + std::to_string(game.count()) + ", starting on set " + std::to_string(game.set() + 1));
  scored();  // An empty leaderboard, in place of the last game's.
  pass_on();
  return true;
}
bool end_game() {
  if (!game.finish()) return false;
  log("The game was ended in round " + std::to_string(game.round()));
  report();
  return true;
}

// The dial's menu, which a hold opens: what may be done now, and what each line does.
using Item = std::pair<const char *, void (*)()>;
std::vector<Item> items() {
  std::vector<Item> lines{{"Carry on", [] {}}};
  if (game.phase() == Phase::writing) lines.push_back({"End this round", [] { log("The round was ended early, from the menu"); game.stop(); }});
  lines.push_back({"End the game", [] { end_game(); }});
  lines.push_back({"Leave", [] { log("Leaving, because the menu said so"); quit(); }});
  return lines;
}

// What a phone may say, and what is done about it. `rest` is what followed the first number.
// False if it was not for them to say, or couldn't be done now.
using Act = bool (*)(int seat, int first, int second, std::string_view rest);
const std::pair<std::string_view, Act> acts[] = {
    {"answer", [](int seat, int question, int, std::string_view words) {
       const bool was = game.all_done();
       if (!game.answer(seat, question, words)) return false;
       game.settle(now());
       clock();
       if (game.all_done() != was) {
         log(was ? "A box was emptied, so the round has its time back" : "Every box is filled, so the round ends early");
         update();  // Everyone is told that the round is ending, or that it isn't after all.
       }
       return true;
     }},
    {"challenge", [](int seat, int question, int about, std::string_view) { return question == game.question() && game.challenge(seat, about); }},
    {"same", [](int seat, int question, int about, std::string_view) { return question == game.question() && game.claim(seat, about); }},
    {"side", [](int seat, int who, int side, std::string_view) { return (seat == who || seat == marshal()) && game.phase() != Phase::finished && game.side(who, side); }},
    {"length", [](int seat, int brief, int, std::string_view) { return seat == marshal() && game.choose(brief == 1 ? short_game : long_game); }},
};

// The names of those whose mark for the question being marked is this, as many as fit.
std::string named(Mark wanted, Font font, int room) {
  std::string names;
  for (int seat = 0; seat < game.count(); ++seat)
    if (mark(seat) == wanted) names += (names.empty() ? "" : ", ") + seat_name(seat);
  return fit(font, names, room);
}

void draw_menu() {
  const std::vector<Item> lines = items();
  int row = middle - static_cast<int>(lines.size() - 1) * 23 + 9;
  for (int line = 0; line < static_cast<int>(lines.size()); ++line, row += 46)
    text(line == menu ? Font::large : Font::plain, lines[line].first, middle, row, line == menu ? gold : faint);
  text(Font::fine, "Twist to choose, tap to do it", middle, 330, faint);
}

// The question being marked, and where the marking has got to.
void draw_question() {
  text(Font::fine, "Round " + std::to_string(game.round()) + ", question " + std::to_string(game.question() + 1) + " of " + std::to_string(game.length().questions), middle, 40, faint);
  const std::string words = ask(game.question()) + ": " + game.letter();
  const Font font = largest({Font::reading, Font::note, Font::small}, words, 250);
  text(font, fit(font, words, 250), middle, 72, faint);
}

}  // namespace

KNOB_EXPORT(start) void start() {
  read_questions();
  char kept = 0;
  if (load("set", 0, &kept, 1) == 1 && kept >= 0 && kept < sets) first_set = kept;
  // A short game unless the marshal says otherwise (owner, 2026-12-15): twelve rounds of
  // eighteen is a long evening, and the paper game people know is three of twelve.
  game.choose(short_game);
  new_game();
  update();
}

// Someone who sits down part way plays from where the game is.
KNOB_EXPORT(seated) int seated(int) {
  game.join();
  update();
  return 1;
}

KNOB_EXPORT(passed) void passed(int) {
  passing = false;
  update();
}

// The go-ahead: the game starts, the next round's spin comes or the final scores, or it is
// played again.
KNOB_EXPORT(go) void go() {
  const Game was = game;
  if (game.phase() == Phase::sides) {
    if (begin()) before.keep(was);
  } else if (game.phase() == Phase::marked && game.next()) {
    if (game.phase() == Phase::finished) log("The game is over after " + std::to_string(game.round()) + " rounds"), report();
    else pass_on(), before.keep(was);
  } else if (game.phase() == Phase::finished) {
    new_game();
  }
  flipped = false;
  update();
}

// The marshal takes back a round that was started too soon, up to the end of its writing:
// to the sides before the first, or to the marks of the round before. What was written in it
// is lost. Whoever sat down since is still in the game.
KNOB_EXPORT(back) int back() {
  if (!before.restore(game)) return 0;
  while (game.count() < seats()) game.join();
  passing = false, flipped = false, menu = -1;
  pass(-1);
  log("The round was taken back");
  update();
  return 1;
}

KNOB_EXPORT(turned) void turned(int detents) {
  if (menu >= 0) {
    const int chosen = std::clamp(menu + (detents > 0 ? 1 : -1), 0, static_cast<int>(items().size()) - 1);
    if (chosen == menu) return;
    menu = chosen;
    click(Click::tick);
    redraw();
  } else if (game.phase() == Phase::spin && !passing) {
    if (!game.spin(now(), knob::random())) return;
    click(Click::tap);
    log("Round " + std::to_string(game.round()) + " starts with " + game.letter() + ", spun by " + seat_name(game.spinner()));
    update();
  } else if (marking() && game.dispute()) {
    flipped = !flipped;  // Either way round: a twist the wrong way did nothing (playtest, 2026-12-15).
    click(Click::tick);
    redraw();
  }
}

KNOB_EXPORT(touched) void touched(int gesture, int, int, int, int) {
  const bool hold = gesture == static_cast<int>(Gesture::hold);

  if (menu >= 0) {
    // A tap does the chosen line, and another hold shuts the menu with nothing done.
    if (!is_tap(gesture) && !hold) return;
    const Item chosen = items()[hold ? 0 : menu];
    menu = -1;
    click(Click::tap);
    chosen.second();
    update();
    return;
  }
  // Before a game and after one, and while the knob is being passed, a hold leaves. During a
  // game it opens the menu.
  if (game.phase() == Phase::sides || game.phase() == Phase::finished || passing) {
    if (left_on_hold(gesture)) return;
  } else if (hold) {
    menu = 0;
    click(Click::tick);
    redraw();
    await();
    return;
  }
  if (passing) return;  // The engine has the screen, and a tap there is its own.

  // The taps that started the game, went on to the next round and played again are now the
  // table's go-ahead, which the engine takes (go()).
  if (!marking() || !is_tap(gesture)) return;  // The spin is a twist, and the countdown and the writing are the clock's.
  if (const Dispute *asked = game.dispute()) {
    const std::string whose = seat_name(asked->about) + "'s \"" + answer(asked->about) + "\"";
    log(asked->same ? seat_name(asked->by) + "'s \"" + answer(asked->by) + "\" is " + (allow() ? "" : "not ") + "the same as " + whose + ", the table says"
                    : whose + " is " + (allow() ? "" : "not ") + "allowed, the table says");
  }
  const bool done = game.dispute() ? game.rule(allow()) : game.next();
  if (!done) return;
  flipped = false;
  click(Click::tap);
  update();
}

KNOB_EXPORT(said) void said(int seat, int size) {
  const std::string_view words = message(size);
  const size_t space = std::min(words.find(' '), words.size());
  int numbers[2] = {nobody, nobody};
  const char *at = words.data() + std::min(space + 1, words.size()), *const end = words.data() + words.size();
  std::string_view rest;
  for (int &number : numbers) {
    const auto [after, error] = std::from_chars(at, end, number);
    if (error != std::errc()) break;
    at = std::min(after + 1, end);
    if (&number == numbers) rest = std::string_view(at, end - at);
  }

  for (const auto &[name, act] : acts) {
    if (name != words.substr(0, space) || !act(seat, numbers[0], numbers[1], rest)) continue;
    // An answer is news only to whoever wrote it and to the big screen. Everyone else is
    // writing, and is not to be told something on every letter another person types.
    if (name == "answer") tell(seat, state(seat)), tell(-2, state(-2)), redraw();
    else update();
  }
}

// The clock: the letters whirl and stop, the writing starts, a second passes, the time is up.
KNOB_EXPORT(woke) void woke() {
  const Phase before = game.phase();
  // A wake of the whirl, the last of which is the moment the letter stands still and is told.
  const bool whirling = before == Phase::countdown && now() <= game.go_at() - settled_ms;
  game.tick(now());

  if (game.phase() != before || whirling) {
    // Each letter of the whirl is felt, and so are the start and the end of the writing.
    click(game.phase() != before ? Click::tap : Click::tick);
    if (marking()) log("Round " + std::to_string(game.round()) + " was written, with " + std::to_string(game.filled()) + " boxes filled");
    update();
    return;
  }
  redraw();
  clock();
}

KNOB_EXPORT(draw) void draw() {
  fill(ground);
  if (menu >= 0) return draw_menu();

  switch (game.phase()) {
    case Phase::sides: {
      text(Font::heading, title, middle, 84, gold);
      if (asks.empty()) {
        text(Font::small, "This game's questions\nare missing from its pack", middle, 160, white);
        text(Font::plain, "Hold to leave", middle, 300, faint);
        break;
      }
      const Length &length = game.length();
      text(Font::body, std::to_string(game.count()) + " at the table", middle, 140, white);
      text(Font::note, std::string(length.rounds == long_game.rounds ? "A long game: " : "A short game: ") + std::to_string(length.rounds) + " rounds of " + std::to_string(length.questions), middle, 178, faint);
      text(Font::reading, "Sides and the length are\nchosen by the marshal", middle, 214, faint);
      if (game.can_start()) text(Font::body, go_words("Tap to start"), middle, 288, white);
      else text(Font::small, "It takes two to play", middle, 286, faint);
      text(Font::fine, "Hold to leave", middle, 322, faint);
      break;
    }

    case Phase::spin: {
      if (passing) break;  // The engine draws this one.
      const std::string spinner = seat_name(game.spinner());
      const Font font = largest({Font::reading, Font::note, Font::small, Font::body, Font::large, Font::title}, spinner, 290);
      text(Font::small, "Round " + std::to_string(game.round() + 1) + " of " + std::to_string(game.length().rounds), middle, 70, faint);
      text(font, fit(font, spinner, 290), middle, 150, gold);
      text(Font::heading, "Spin the knob", middle, 226, white);
      text(Font::fine, "Hold for the menu", middle, 322, faint);
      break;
    }

    case Phase::countdown: {
      // The letters whirl past, and then the round's own stands for the last three seconds.
      const bool still = settled();
      text(Font::small, "Starts with", middle, 74, faint);
      tile(still ? game.letter() : whirled(now() / whirl_ms), still);
      if (still) text(Font::heading, std::to_string((game.go_at() - now() + 999) / 1000), middle, 292, white);
      break;
    }

    case Phase::writing: {
      constexpr int dots = 60;
      const int left = static_cast<int>((game.ends_at() - now() + 999) / 1000);
      ring(static_cast<int>((game.ends_at() - now()) * dots / writing_ms), dots, left <= 10 ? urgent : gold, dim);
      text(Font::small, "Starts with", middle, 74, faint);
      tile(game.letter(), true);
      text(Font::body, std::to_string(left / 60) + ":" + (left % 60 < 10 ? "0" : "") + std::to_string(left % 60), middle, 268, left <= 10 ? urgent : white);
      if (game.all_done()) text(Font::note, "Everyone has finished", middle, 300, left % 2 ? good : white);
      else text(Font::note, std::to_string(game.filled()) + " of " + std::to_string(game.count() * game.length().questions) + " answered", middle, 300, faint);
      text(Font::fine, "Hold for the menu", middle, 326, faint);
      break;
    }

    case Phase::marking: {
      draw_question();
      const Dispute *asked = game.dispute();
      if (!asked) {
        // Nothing to decide: what the question is worth as it stands, and on to the next.
        int points = 0;
        for (int seat = 0; seat < game.count(); ++seat) points += mark(seat) == Mark::valid;
        text(Font::giant, std::to_string(points), middle, 162, gold);
        text(Font::small, points == 1 ? "gets a point, as it stands" : "get a point, as it stands", middle, 194, faint);
        const std::string same = named(Mark::same, Font::reading, 320 - text_width(Font::reading, "The same: "));
        if (!same.empty()) text(Font::reading, "The same: " + same, middle, 228, urgent);
        text(Font::body, game.question() + 1 < game.length().questions ? "Tap for the next" : "Tap to finish the round", middle, 276, white);
        text(Font::fine, "A phone can challenge an answer", middle, 310, faint);
        break;
      }
      // One answer, and whether it will do; or two, and whether they are the same.
      const auto line = [](int seat, int y) {
        const std::string words = seat_name(seat) + ": " + answer(seat);
        const Font font = largest({Font::reading, Font::note, Font::small, Font::body, Font::large}, words, 300);
        text(font, fit(font, words, 300), middle, y, white);
      };
      if (asked->same) {
        line(asked->by, 122);
        text(Font::fine, "the same as", middle, 150, faint);
        line(asked->about, 184);
      } else {
        line(asked->about, 150);
        text(Font::fine, "Challenged by " + fit(Font::fine, seat_name(asked->by), 180), middle, 190, faint);
      }
      text(Font::heading, asked->same ? (allow() ? "The same" : "Not the same") : (allow() ? "Valid" : "Not valid"), middle, 252, allow() ? good : urgent);
      text(Font::fine, "Twist to change it, tap to enter it", middle, 296, faint);
      break;
    }

    case Phase::marked: {
      const bool last = game.round() == game.length().rounds;
      text(Font::small, "Round " + std::to_string(game.round()) + " of " + std::to_string(game.length().rounds), middle, 96, faint);
      text(Font::heading, "Marked", middle, 164, gold);
      text(Font::body, go_words(last ? "Tap for the scores" : "Tap for the next spin"), middle, 244, white);
      text(Font::fine, "Hold for the menu", middle, 322, faint);
      break;
    }

    // The final scores are the engine's leaderboard, as every game's are.
    case Phase::finished:
      text(Font::plain, "Final scores", middle, 46, faint);
      leaderboard(66, 266, white, gold);
      text(Font::body, go_words("Tap to play again"), middle, 296, white);
      text(Font::plain, "Hold to leave", middle, 326, faint);
      break;
  }
}
