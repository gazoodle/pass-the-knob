// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Starts With… as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the rules in
// game.h. The knob is passed to whoever spins next (knob::pass()), and a twist spins it for
// the round's letter. While everyone writes on their phones the dial shows the letter, with a
// ring that empties as the time goes. Then the round is marked a question at a time, with
// everyone's answers to it on the phones and the big screen at once. A tap on the knob goes
// on to the next question, once there has been time to read it (game.h). What a phone
// disputes is voted on by the phones, and the dial shows the vote (owner, 2026-12-17). A hold
// opens a short menu, to end the round or the game or to leave, so that a hand on the glass
// ends nothing by accident.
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
//   vote <question> <0 or 1>    Its vote on what is being decided: 1 for, 0 against.
//   fine <question>             The answers to the question look fine to it.
// Each names the question, and is not taken once the knob has gone on from it: a press made
// as the holder tapped landed on the next question's answer (playtest, 2026-12-15).
//   side <seat> <side>          Puts its own seat in a side, or with 0 in none.
// and what only the marshal (engine/table.h) may say:
//   side <seat> <side>          Puts anyone in a side.
//   length <0 or 1>             A long game, or with 1 a short one.
#include <charconv>
#include <optional>
#include <iterator>
#include <utility>
#include "game.h"
#include "knob.h"
#include "practice.h"
#include "words.h"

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
bool skip = false;
bool passing = false;  // The knob is on its way to whoever spins, and the engine has the screen.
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
// During the countdown, whether the letters have stopped whirling.
bool settled() { return game.phase() != Phase::countdown || now() >= game.go_at() - settled_ms; }
Mark mark(int seat) { return game.mark(seat); }
// Which seats have a page open, so that a vote and the wait to read don't wait for someone
// the marshal seated with no phone.
Present present() {
  Present open;
  for (int seat = 0; seat < game.count(); ++seat) open.push_back(seat_present(seat));
  return open;
}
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
  if (game.spoken()) {
    root.key("total").value(game.total());
    if (phase == Phase::writing) root.key("prompt").value(ask(game.question())).key("letter").value(std::string(1, game.letter()));
    return root.close('}').text;
  }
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

    // Who has said the answers look fine, and what this phone may raise: a doubt about each
    // answer it may doubt, and a claim that its own is the same as each it may claim it of.
    root.key("fine").open('[');
    for (int other = 0; other < game.count(); ++other)
      if (game.players()[other].fine) root.value(other);
    root.close(']');
    if (player) {
      root.key("can").open('[');
      for (int other = 0; other < game.count(); ++other) {
        const bool doubt = game.can_challenge(seat, other), same = game.can_claim(seat, other);
        if (doubt || same) root.open('{').key("who").value(other).key("doubt").value(doubt).key("same").value(same).close('}');
      }
      root.close(']');
    }

    // The vote, with everyone's votes so far as 1 for, -1 against and 0 for none yet, open
    // for all to see (owner, 2026-12-17: "it's there for fun").
    if (const Dispute *asked = game.dispute()) {
      root.key("dispute").open('{').key("same").value(asked->same).key("by").value(asked->by).key("about").value(asked->about).key("spotted").value(asked->spotted);
      root.key("votes").open('[');
      for (int other = 0; other < game.count(); ++other) root.value(game.can_vote(other) ? game.players()[other].vote : 0);
      root.close(']').key("voter").value(game.can_vote(seat)).key("queued").value(game.queued()).close('}');
    }
  }

  // A marked round: what each player got in it, for all to see. Their totals stay their own
  // until the end (DECISIONS.md).
  if (phase == Phase::marked) {
    root.key("round_points").open('[');
    for (int other = 0; other < game.count(); ++other) root.value(game.points(other) - game.players()[other].banked);
    root.close(']');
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
// While a question is marked, the time is the vote's, or else the wait to read it. Only the
// vote's is felt on the knob: a click a second through every question's wait would be too much.
void clock() {
  const int64_t time = now(), settles = game.go_at() - settled_ms;
  const bool timed = game.phase() == Phase::countdown || game.phase() == Phase::writing;
  const bool voting = marking() && game.dispute(), reading = marking() && !voting && time < game.review_ends();
  if (timed) countdown(game.go_at(), game.ends_at());
  else if (voting) countdown(game.vote_ends() - vote_ms, game.vote_ends());
  else if (reading) countdown(game.review_ends() - review_ms, game.review_ends());
  else countdown(0, 0);
  clock_felt(!marking() || voting);

  const auto next_second = [&](int64_t until) { return time + (until > time ? (until - time - 1) % 1000 + 1 : 0); };
  if (game.phase() == Phase::countdown) wake_at(time < settles ? std::min(time + whirl_ms, settles) : next_second(game.go_at()));
  else if (game.phase() == Phase::writing) wake_at(next_second(game.ends_at()));
  else if (voting) wake_at(next_second(game.vote_ends()));
  else if (reading) wake_at(next_second(game.review_ends()));
}

// What the table gives its go-ahead for (knob.h): the start and each next round, with
// everyone ready, and playing again. While a question is marked it goes on by itself when
// everyone says the answers look fine, and the go-ahead is for a table where someone hasn't,
// once there has been time to read them. None while the menu is open, whose taps are its own. A
// round can be taken back until its writing is over.
void await() {
  if (game.spoken()) return;
  const Phase phase = game.phase();
  const bool last = game.round() >= game.length().rounds;
  if (phase != Phase::spin && phase != Phase::countdown && phase != Phase::writing) before.forget();
  const char *const what = menu >= 0 ? ""
                           : phase == Phase::sides ? (game.can_start() && !asks.empty() ? "Start the game" : "")
                           : marking() ? (game.dispute() || now() < game.review_ends() ? "" : "Next question")
                           : phase == Phase::marked ? (last ? "The final scores" : "Next round")
                           : phase == Phase::finished ? "Play again" : "";
  go_ahead(what, phase == Phase::sides || (phase == Phase::marked && !last), before.kept());
}

// What the knob says of each step, while the game is practised (games/sdk/practice.h).
void coached() {
  switch (game.phase()) {
    case Phase::sides: return coach("The knob is spun for a letter, and everyone answers questions with something that starts with it. This practice is three questions.");
    case Phase::spin: return coach("Whoever has the knob gives it a twist, and it spins to a letter.", "twist");
    case Phase::countdown: return coach("On your phone, answer each question with something that starts with the letter. It ends when every box is full or the time is up.");
    case Phase::marking: return coach("Now the answers, a question at a time. Challenge one you don't believe on your phone, and the table votes on it.");
    case Phase::marked: return coach("A point for each answer that stood and that nobody else gave.");
    default: return;
  }
}

// Shows the dial and the phones whatever has changed.
void update() {
  if (practising() && game.phase() == Phase::finished) return practised();  // One round, and it is over.
  for (int seat = -2; seat < seats(); ++seat) tell(seat, state(seat));
  redraw();
  clock();
  await();
  coached();
}

// The knob goes to whoever spins next.
void pass_on() {
  passing = true;
  pass(game.spinner());
}

// The scores go to the engine, for its leaderboard and the evening's medals, and the card is
// told which set of questions the next game starts on.
void keep_set() {
  first_set = (first_set + std::max(game.round(), 1)) % sets;
  const char kept = static_cast<char>(first_set);
  if (!save("set", {&kept, 1})) log("Where the questions had got to couldn't be kept on the card, so the next game starts on the same ones");
}

void report() {
  for (int seat = 0; seat < game.count(); ++seat) score(seat, game.points(seat));
  finished();
  keep_set();
}

// A new game for the table as it is, with the sides and the length the last one had.
void new_game() {
  Game fresh(first_set);
  fresh.choose(game.length());
  for (int seat = 0; seat < seats(); ++seat) fresh.side(fresh.join(), seat < game.count() ? game.players()[seat].side : 0);
  game = fresh;
  passing = false, menu = -1;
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
  if (game.phase() == Phase::writing) lines.push_back({"End this round", [] { log("The round was ended early, from the menu"); game.stop(now(), present()); }});
  lines.push_back({"End the game", [] { end_game(); }});
  lines.push_back({"Leave", [] { log("Leaving, because the menu said so"); quit(); }});
  return lines;
}

// The vote open now, if any, to be compared with the one open after something is done.
std::optional<Dispute> open_vote() { return game.dispute() ? std::optional(*game.dispute()) : std::nullopt; }
bool still_open(const Dispute &vote) {
  const Dispute *now_open = game.dispute();
  return now_open && now_open->same == vote.same && now_open->by == vote.by && now_open->about == vote.about;
}

// What a vote that has ended decided, in the log, and felt on the knob.
void settled(const Dispute &vote) {
  const std::string whose = seat_name(vote.about) + "'s \"" + answer(vote.about) + "\"";
  const bool yes = vote.same ? game.groups()[vote.by] == game.groups()[vote.about] : mark(vote.about) != Mark::invalid;
  log(vote.same ? seat_name(vote.by) + "'s \"" + answer(vote.by) + "\" is " + (yes ? "" : "not ") + "the same as " + whose + ", the table voted"
                : whose + " is " + (yes ? "" : "not ") + "allowed, the table voted");
  click(Click::tap);
}
// After something that may have ended the vote that was open.
void after(const std::optional<Dispute> &was) {
  if (was && !still_open(*was)) settled(*was);
}
// After something was raised: the knob taps so that whoever holds it looks, and with nobody
// else to vote it is settled at once (two at the table).
bool raised(bool done, const Dispute &vote) {
  if (!done) return false;
  if (still_open(vote) || game.queued() > 0) click(Click::tap);
  else if (!game.dispute()) settled(vote);
  return true;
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
    {"challenge", [](int seat, int question, int about, std::string_view) { return question == game.question() && raised(game.challenge(seat, about, now(), present()), {false, seat, about}); }},
    {"same", [](int seat, int question, int about, std::string_view) { return question == game.question() && raised(game.claim(seat, about, now(), present()), {true, seat, about}); }},
    {"vote", [](int seat, int question, int yes, std::string_view) { return question == game.question() && game.vote(seat, yes == 1, now(), present()); }},
    {"fine", [](int seat, int question, int, std::string_view) { return question == game.question() && game.fine(seat, now(), present()); }},
    {"side", [](int seat, int who, int side, std::string_view) { return (seat == who || seat == marshal()) && game.phase() != Phase::finished && game.side(who, side); }},
    {"length", [](int seat, int brief, int, std::string_view) { return seat == marshal() && game.choose(brief == 1 ? short_game : long_game); }},
};

#include "dial.h"

}  // namespace

KNOB_EXPORT(start) void start() {
  read_questions();
  char kept = 0;
  if (load("set", 0, &kept, 1) == 1 && kept >= 0 && kept < sets) first_set = kept;
  // A short game unless the marshal says otherwise (owner, 2026-12-15): twelve rounds of
  // eighteen is a long evening, and the paper game people know is three of twelve.
  game.choose(practising() ? Length{1, 3} : short_game);  // A practice is one letter and three questions.
  new_game();
  if (!seats() && !asks.empty()) game.speak();
  update();
}

// Someone who sits down part way plays from where the game is.
KNOB_EXPORT(seated) int seated(int) {
  if (!game.spoken()) game.join();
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
  if (practising() && game.phase() == Phase::marked) return practised();
  if (game.phase() == Phase::sides) {
    if (begin()) before.keep(was);
  } else if (marking()) {
    game.next(now(), present());
  } else if (game.phase() == Phase::marked && game.next(now(), present())) {
    if (game.phase() == Phase::finished) log("The game is over after " + std::to_string(game.round()) + " rounds"), report();
    else pass_on(), before.keep(was);
  } else if (game.phase() == Phase::finished) {
    new_game();
  }
  update();
}

// The marshal takes back a round that was started too soon, up to the end of its writing:
// to the sides before the first, or to the marks of the round before. What was written in it
// is lost. Whoever sat down since is still in the game.
KNOB_EXPORT(back) int back() {
  if (!before.restore(game)) return 0;
  while (game.count() < seats()) game.join();
  passing = false, menu = -1;
  pass(-1);
  log("The round was taken back");
  update();
  return 1;
}

KNOB_EXPORT(turned) void turned(int detents) {
  if (game.spoken() && game.phase() == Phase::writing) {
    skip = detents < 0;
    click(Click::tick);
    return redraw();
  }
  if (menu >= 0) {
    const int chosen = std::clamp(menu + (detents > 0 ? 1 : -1), 0, static_cast<int>(items().size()) - 1);
    if (chosen == menu) return;
    menu = chosen;
    click(Click::tick);
    redraw();
  } else if (game.phase() == Phase::spin && !passing) {
    if (!game.spin(now(), knob::random())) return;
    click(Click::tap);
    if (!game.spoken()) log("Round " + std::to_string(game.round()) + " starts with " + game.letter() + ", spun by " + seat_name(game.spinner()));
    update();
  }
}

KNOB_EXPORT(touched) void touched(int gesture, int, int, int, int) {
  if (game.spoken()) {
    if (left_on_hold(gesture) || !is_tap(gesture)) return;
    if (game.phase() == Phase::finished) {
      game = Game(first_set);
      game.choose(short_game);
      game.speak();
    } else if (game.phase() == Phase::writing && now() < game.ends_at()) {
      game.credit(!skip);
      if (game.phase() == Phase::finished) keep_set();
    } else return;
    skip = false;
    click(Click::tap);
    return update();
  }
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

  // No tap moves the game on. The start, each next question and round, and playing again
  // are the table's go-ahead, which the engine takes (go()). The spin is a twist, and the
  // countdown and the writing are the clock's.
}

KNOB_EXPORT(said) void said(int seat, int size) {
  if (game.spoken()) return;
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

  const std::optional<Dispute> was = open_vote();
  for (const auto &[name, act] : acts) {
    if (name != words.substr(0, space) || !act(seat, numbers[0], numbers[1], rest)) continue;
    after(was);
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
  const std::optional<Dispute> was = open_vote();
  const bool changed = game.tick(now(), present());
  if (changed && game.spoken() && game.phase() == Phase::finished) keep_set();
  after(was);  // A vote whose time is up.

  // The menu's lines are those of the phase it was opened in (items()), so it shuts when the
  // clock changes the phase under it. Left open, the line chosen became another line, and a
  // tap meant to end the round ended the game, or chose a line past the end of the list,
  // which stopped the game (tools/monkey, 2026-12-29).
  if (game.phase() != before) menu = -1;

  if (changed || whirling) {
    // Each letter of the whirl is felt, and so are the start and the end of the writing.
    if (game.phase() != before) click(Click::tap);
    else if (whirling) click(Click::tick);
    if (game.phase() != before && marking()) log("Round " + std::to_string(game.round()) + " was written, with " + std::to_string(game.filled()) + " boxes filled");
    update();
    return;
  }
  redraw();
  clock();
  await();  // The wait to read a question's answers may just have ended.
}

KNOB_EXPORT(draw) void draw() { paint(); }
