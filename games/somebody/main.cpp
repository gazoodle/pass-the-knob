// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Well, Somebody Did as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the
// rules in game.h. The knob sits in the middle of the table and asks a "Have you ever…?". Each
// phone answers yes or no in private (web/), and when the answers are in, the table agrees how
// many said yes, which whoever is nearest the knob sets with a twist and a tap.
//
// The questions are the pack's `questions` file, one to a line, each read after "Have you
// ever", dealt in a shuffled order that is kept on the card (games/sdk/deck.h).
//
// Who said what is told only to their own phone, while the question is out, and never to the
// log: once the answering closes the rules have forgotten it. Every page is told who has
// answered, so the table can see who it waits for. tools/monkey checks that no page is told
// anyone's answer.
//
// Starting, the next question and playing again wait for the go-ahead (knob::go_ahead()).
// Closing the answering early and setting the guess are play on the knob, and are taps. A hold
// leaves for the knob's menu only when no round is being played.
#include "deck.h"
#include "game.h"
#include "knob.h"
#include "practice.h"
#include "words.h"

using namespace knob;
using namespace somebody;

namespace {

constexpr Colour ground = rgb(28, 18, 40), gold = rgb(255, 196, 64), faint = rgb(170, 160, 190), rose = rgb(255, 120, 150);
constexpr int middle = screen_size / 2;
constexpr const char *phase_names[] = {"waiting", "asking", "guessing", "reveal", "summary"};

std::vector<std::string> list;
Deck deck;
int showing = -1;  // Which question is out, once one is.
Game game;

// A round can begin. Seats are counted, not open pages: a game hears of a seat before its
// phone is in it, and is not told when a page closes. Someone the marshal seated with no phone
// can't answer, and a table that has fewer than three who can is left waiting for a tap that
// can't close the answering (BACKLOG.md).
bool lobby() { return game.phase == Phase::waiting && !list.empty() && seats() >= fewest; }
bool playing() { return game.phase == Phase::asking || game.phase == Phase::guessing || game.phase == Phase::reveal; }

// Who may put a question aside: the marshal, or anyone at the table while there is none there.
bool may_skip(int seat) { return game.phase == Phase::asking && seat >= 0 && seat < game.players && (seat == marshal() || !marshalled()); }

std::string state(int seat) {
  Json json;
  json.open('{').key("phase").value(lobby() ? "lobby" : phase_names[static_cast<int>(game.phase)]);
  json.key("asked").value(game.asked).key("questions").value(questions).key("score").value(game.score).key("most").value(game.most());
  json.key("players").value(game.players);
  if (playing()) json.key("question").value(list[showing]);
  if (game.phase == Phase::asking) {
    json.key("in").open('[');
    for (int each = 0; each < game.players; ++each)
      if (game.has_answered(each)) json.value(each);
    json.close(']');
    if (game.answer_of(seat) >= 0) json.key("mine").value(game.answer_of(seat) == 1);
    if (may_skip(seat)) json.key("skip").value(true);
    if (game.can_close()) json.key("closable").value(true);
  }
  if (game.phase == Phase::guessing || game.phase == Phase::reveal) json.key("answered").value(game.answered);
  if (game.phase == Phase::reveal) json.key("yeses").value(game.yeses).key("guess").value(game.guess).key("points").value(game.points());
  return json.close('}').text;
}

// What the table gives its go-ahead for.
void await() {
  go_ahead(lobby() ? "Ask the first question" : game.phase == Phase::reveal ? (game.asked >= questions ? "Show the score" : "Ask the next question")
           : game.phase == Phase::summary ? "Play again" : "");
}

// What the knob says of each step, while the game is practised (games/sdk/practice.h).
void coached() {
  if (lobby()) return coach("The knob asks a \"Have you ever\" question, and everyone answers on their phone in secret. This practice is one question.");
  switch (game.phase) {
    case Phase::asking: return coach("Answer yes or no on your phone. Nobody is ever told who said what. Tap the knob when everyone has answered.");
    case Phase::guessing: return coach("Phones down. Agree how many of you said yes, twist the knob to that number and tap.", "twist");
    case Phase::reveal: return coach("That's how many said yes. Spot on is 2 points for the table, and one out is 1. Tell the story if you like.");
    default: return;
  }
}

void update() {
  for (int seat = -2; seat < seats(); ++seat) tell(seat, state(seat));
  await();
  redraw();
  coached();
}

void deal() {
  showing = deck.deal();
  if (!deck.keep()) log("Which questions have been out couldn't be kept on the card, so some may come round again");
}

void begin() {
  if (!game.begin(seats())) return;
  log("A round of " + std::to_string(questions) + " questions begins, with " + std::to_string(game.players) + " at the table");
  deal();
}

// The answering has closed, by the last answer or a tap.
void closed() {
  click(Click::tap);
  log(std::to_string(game.answered) + " answered, and the table is to guess how many said yes");
}

void notice(const char *words) {
  text(Font::body, words, middle, 160, white);
  text(Font::small, "Hold to leave", middle, 290, faint);
}

// The question in the middle of the dial, under "Have you ever".
void question(int centre_row, int height) {
  text(Font::note, "Have you ever", middle, centre_row - height / 2 - 14, faint);
  text_centred(block({Font::reading, Font::plain, Font::body}, list[showing] + "?", 270, height), middle, centre_row, white);
}

}  // namespace

KNOB_EXPORT(start) void start() {
  std::string all;
  char part[1024];
  for (int got; (got = read("questions", all.size(), part, sizeof part)) > 0;) all.append(part, got);
  for (size_t at = 0; at < all.size();) {
    const size_t end = std::min(all.find('\n', at), all.size());
    if (end > at) list.push_back(all.substr(at, end - at));
    at = end + 1;
  }
  if (list.empty()) log("The pack has no questions in it, so there is nothing to play");
  else deck.open("deck", list.size());
  update();
}

// Someone who sits down is in the next round.
KNOB_EXPORT(seated) int seated(int) {
  update();
  return 1;
}

KNOB_EXPORT(said) void said(int seat, int size) {
  const std::string_view words = message(size);
  if (words == "yes" || words == "no") {
    if (!game.vote(seat, words == "yes")) return;
    if (game.phase == Phase::guessing) closed();
  } else if (words == "skip") {
    if (!may_skip(seat) || !game.skip()) return;
    log(seat_name(seat) + " put the question aside");
    deal();
  } else {
    return;
  }
  update();
}

KNOB_EXPORT(go) void go() {
  if (lobby()) {
    begin();
  } else if (game.phase == Phase::reveal || game.phase == Phase::summary) {
    if (practising()) return practised();  // A practice is one question.
    const bool again = game.phase == Phase::summary;
    game.tap(seats());
    if (again) {
      if (game.phase == Phase::asking) log("Another round begins, with " + std::to_string(game.players) + " at the table");
    } else if (game.phase == Phase::summary) {
      log("The round is over: " + std::to_string(game.score) + " out of " + std::to_string(game.most()));
    }
    if (game.phase == Phase::asking) deal();
  }
  update();
}

KNOB_EXPORT(turned) void turned(int detents) {
  if (!game.turn(detents)) return;
  click(Click::tick);
  redraw();
}

KNOB_EXPORT(touched) void touched(int gesture, int, int, int, int) {
  if (!playing() && left_on_hold(gesture)) return;
  if (!is_tap(gesture)) return;
  if (game.phase == Phase::asking) {
    if (!game.tap(seats())) return;
    closed();
  } else if (game.phase == Phase::guessing) {
    game.tap(seats());
    click(Click::tap);
    log(std::to_string(game.yeses) + " of " + std::to_string(game.answered) + " said yes, and the table said " + std::to_string(game.guess) + ", for " + std::to_string(game.points()));
  } else {
    return;  // A go-ahead's tap reaches go() instead.
  }
  update();
}

KNOB_EXPORT(draw) void draw() {
  fill(ground);
  if (list.empty()) return notice("This pack has no\nquestions in it");

  switch (game.phase) {
    case Phase::waiting:
      if (!lobby()) return notice("This takes three or\nmore at the table");
      text(Font::body, "Well,", middle, 112, faint);
      text(Font::heading, "Somebody Did", middle, 160, white);
      text(Font::small, "Answer each question on your\nphone, in secret. Then guess\nhow many said yes.", middle, 204, faint);
      text(Font::body, go_words("Tap to start"), middle, 300, gold);
      return;

    case Phase::asking: {
      question(150, 132);
      const int in = game.in();
      text(Font::small, std::to_string(in) + " of " + std::to_string(game.players) + " have answered", middle, 254, faint);
      text(Font::note, game.can_close() ? "Tap when all are in" : "Answer on your phones", middle, 300, gold);
      return;
    }

    case Phase::guessing:
      text(Font::note, "How many said yes?", middle, 70, faint);
      text(Font::giant, std::to_string(game.pointer), middle, 176, white);
      text(Font::small, "of the " + std::to_string(game.answered) + " who answered", middle, 212, faint);
      text(Font::note, "Phones down. Agree, then", middle, 262, faint);
      text(Font::note, "twist and tap", middle, 288, gold);
      return;

    case Phase::reveal: {
      const int out = std::abs(game.yeses - game.guess);
      text(Font::note, game.yeses == 0 ? "Nobody did" : game.yeses == game.answered ? "Everybody did" : "Somebody did", middle, 66, faint);
      text(Font::giant, std::to_string(game.yeses), middle, 158, gold);
      text(Font::small, "said yes. The table said " + std::to_string(game.guess), middle, 194, white);
      text(Font::body, out == 0 ? "Spot on! 2 points" : out == 1 ? "One out. 1 point" : std::to_string(out) + " out. No points", middle, 236, game.points() ? gold : rose);
      text(Font::body, go_words(game.asked >= questions ? "Tap for the score" : "Tap for the next"), middle, 300, gold);
      return;
    }

    case Phase::summary:
      text(Font::body, "Round over", middle, 90, white);
      text(Font::giant, std::to_string(game.score), middle, 170, gold);
      text(Font::small, "out of " + std::to_string(game.most()), middle, 202, white);
      text(Font::body, go_words("Tap to play on"), middle, 270, gold);
      text(Font::note, "Hold to leave", middle, 306, faint);
      return;
  }
}
