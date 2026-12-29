// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Trivia as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the rules in
// game.h. Everyone is asked the same question at once, on the phones, the big screen and the
// dial. A phone answers with a press. Whoever holds the knob answers on the dial, with a twist
// to an answer and a tap, and is in the game from their first answer. A controller the
// marshal gave a seat answers for it with A, B, X and Y, which are the four answers' names on
// every screen. Each round's category is picked by the next person round the table, on their
// phone or on the dial.
//
// The questions are the pack's (make-questions writes them): `categories`, a line for each
// with its id, its title and a digit for each question's level, and a file for each category,
// `q-<id>`, with each question in `record` bytes, so that one is read without the rest. A
// question doesn't come again until all of its category have been asked, from one evening to
// the next (deck.h). A table with a child at it is asked more of the easiest.
//
// A phone asks for a break (the kit's Pause), and the game rests after the question until the
// table carries it on. A hold on the dial is the engine's menu, as everywhere.
//
// What a phone says, each with the number of the question it was said at, so that a press
// made as the game moved on is not taken for the next:
//   answer <question> <which>   Its answer, 0 to 3 as they are shown.
//   pick <question> <which>     From whoever's pick it is: the round's category, of those offered.
// and what only the marshal (engine/table.h) may say:
//   length <questions>          How long the game is.
#include <charconv>
#include <utility>
#include "choice.h"
#include "asked.h"
#include "deck.h"
#include "practice.h"
#include "game.h"
#include "knob.h"

using namespace knob;
using namespace trivia;

namespace {

constexpr Colour ground = rgb(30, 18, 66), gold = rgb(255, 196, 64), faint = rgb(190, 178, 224), urgent = rgb(255, 110, 90),
                 dim = rgb(74, 58, 122), good = rgb(120, 224, 146);
constexpr char names[] = "ABXY";
constexpr int middle = screen_size / 2;
constexpr int record = 256;  // As make-questions writes them.
constexpr int fewest = 6;    // Categories to pick from, at the least.
constexpr int child = 12;    // Anyone younger at the table brings easier questions.
const char *const title = "Trivia";

struct Category {
  std::string id, title, levels;  // A digit for each question: 1 a child can answer, 3 is hard.
  Deck deck;
  Asked asked;          // Those asked in any game that asks these questions (asked.h).
  bool opened = false;  // Its deck has been read from the card.
  bool spent = false;   // A round in this game used up the last of its questions not yet asked.
};
std::vector<Category> categories;  // Empty if the pack's are missing.
Game game;
std::vector<int> offer;   // The categories this round is picked from.
int chosen = 0;           // Which of them the dial shows.
bool twisted = false;     // The knob has been twisted since they were offered.
int category = 0;         // The round's.
std::vector<int> coming;  // The round's questions still to be asked, by their numbers in the category.
std::string question;     // The one being asked,
bool young = false;       // whether it is one a child can answer,
std::vector<std::string> answers;  // and its answers as they are shown.
// Where a choice is on the dial (choice.h): the answers, all of them on the screen under the
// question, the categories as a list, and the right answer once it is shown.
constexpr Choice answering{164, false, 264, 38, ground}, picking{200, false, 284, 44, ground}, revealing{180, false, 240, 44, ground};
// The game and the picked category as they were before a pick, which whoever made it undoes
// until its first question is asked: with a swipe to the right on the dial (engine/back.h),
// or "unpick" from the phone that picked.
struct {
  bool can = false;
  int by = on_knob;  // Who picked.
  Game game;
  Category category;
} before;
std::vector<bool> padded; // The seats that have answered with a controller.
bool knob_last = false;   // Whether the last question was answered on the dial.

std::vector<std::string> split(std::string_view text, char at) {
  std::vector<std::string> parts;
  for (size_t from = 0; from <= text.size();) {
    const size_t end = std::min(text.find(at, from), text.size());
    parts.emplace_back(text.substr(from, end - from));
    from = end + 1;
  }
  return parts;
}

void read_categories() {
  std::string text;
  char part[1024];
  for (int got; (got = read("categories", text.size(), part, sizeof part)) > 0;) text.append(part, got);
  for (const std::string &line : split(text, '\n')) {
    const std::vector<std::string> parts = split(line, '\t');
    if (parts.size() == 3 && !parts[2].empty()) categories.push_back({parts[0], parts[1], parts[2], {}, {}, false, false});
  }
  if (categories.empty()) log("The pack has no questions, so the game can't be played");
}

// Reads a question of the round's category, and shuffles its answers. False if the pack
// hasn't it.
bool read_question(int number) {
  char bytes[record];
  if (read("q-" + categories[category].id, static_cast<int64_t>(number) * record, bytes, record) != record) return false;
  std::string_view text(bytes, record);
  text = text.substr(0, text.find_last_not_of(" \n") + 1);
  std::vector<std::string> parts = split(text, '\t');
  if (parts.size() != 3 && parts.size() != 5) return false;

  question = parts[0];
  young = categories[category].levels[number] == '1';
  answers.assign(parts.begin() + 1, parts.end());
  // The right answer is the first as it is kept. True is always shown before false.
  int right = 0;
  if (answers.size() == 2) {
    if (answers[0] == "False") std::swap(answers[0], answers[1]), right = 1;
  } else {
    for (int last = static_cast<int>(answers.size()); last > 1; --last) {
      const int other = static_cast<int>(knob::random() % last);
      std::swap(answers[last - 1], answers[other]);
      if (right == last - 1) right = other;
      else if (right == other) right = last - 1;
    }
  }
  answering.begin_answers(static_cast<int>(answers.size()));
  return game.ask(static_cast<int>(answers.size()), right, now());
}

// The round's next question. One that can't be read is passed over, and a pack with none
// that can ends the game.
void ask_next() {
  while (game.due() && !coming.empty()) {
    const int number = coming.back();
    coming.pop_back();
    if (read_question(number)) return;
    log("Question " + std::to_string(number) + " of " + categories[category].id + " can't be read from the pack");
  }
  if (!game.due()) return;
  log("Leaving, because the pack's questions can't be read");
  quit();
}

bool is_child(int seat) { return seat_age(seat) > 0 && seat_age(seat) < child; }

bool child_at_table() {
  for (int seat = 0; seat < seats(); ++seat)
    if (is_child(seat)) return true;
  return false;
}

// The categories the next round is picked from: every one that still has questions not yet
// asked, so one may be picked again in the same game (owner, 2026-12-16: someone wanted more
// of a category that had gone after one round, with most of it unasked). Once too few are
// left, all of them. They are shuffled, so that the first on the
// dial and at the top of a phone, which is the easiest to pick, is not the same every time.
void make_offer() {
  const auto fresh = [] {
    std::vector<int> found;
    for (int which = 0; which < static_cast<int>(categories.size()); ++which)
      if (!categories[which].spent) found.push_back(which);
    return found;
  };
  offer = fresh();
  if (offer.size() < static_cast<size_t>(std::min<int>(fewest, categories.size()))) {
    for (Category &each : categories) each.spent = false;
    offer = fresh();
  }
  for (size_t last = offer.size(); last > 1; --last) std::swap(offer[last - 1], offer[knob::random() % last]);
  chosen = 0;
  twisted = false;
}

// A category is picked: the round's questions are dealt from it, and the first is asked. With
// a child at the table three in five are the easiest, and with none, none are, where the
// category has enough of each left. Why (owner, 2026-12-15): "What colour is the sky on a
// clear day?" is silly at a table of adults.
void begin_round(int which) {
  category = offer[which];
  Category &picked = categories[category];
  if (!picked.opened) picked.deck.open("deck-" + picked.id, picked.levels.size()), picked.asked.open("q-" + picked.id, picked.levels.size()), picked.opened = true;
  before = {false, on_knob, game, picked};
  log(seat_name(game.picker()) + "'s pick is " + picked.title + ", with " + std::to_string(picked.deck.size() - picked.deck.dealt()) + " of its questions not yet asked");

  const bool easier = child_at_table();
  const int count = std::min(round_size, game.length() - game.asked());
  // A deck with none left starts again with all of them. A round that takes the last of
  // them is the category's last in this game, so that none is asked twice in it.
  const size_t left = picked.deck.dealt() >= picked.deck.size() ? picked.deck.size() : picked.deck.size() - picked.deck.dealt();
  picked.spent = left <= static_cast<size_t>(count);
  coming.clear();
  bool kept = true;
  for (int slot = 0; slot < count; ++slot) {
    const bool easy = easier && slot % 2 == 0;
    coming.push_back(deal_fresh(picked.deck, [&](int number) { return !picked.asked.has(number); }, [&](int number) { return (picked.levels[number] == '1') == easy; }));
    kept = picked.asked.mark(coming.back()) && kept;
  }
  std::reverse(coming.begin(), coming.end());  // They are asked from the back.
  if (!picked.deck.keep() || !kept) log("The questions asked couldn't be kept on the card, so some may come round again");

  game.pick();
  ask_next();
}

// Who the question waits for: the seats with a page open or a controller, and whoever holds
// the knob if they answered the last question. One idle tap on the dial would otherwise
// make every question after it run its whole time.
bool everyone_answered() {
  int waited = game.answered(on_knob);
  if (knob_last && !game.answered(on_knob)) return false;
  for (int seat = 0; seat < game.count(); ++seat) {
    if (game.watching(seat) || (!seat_present(seat) && !padded[seat])) continue;
    if (!game.answered(seat)) return false;
    ++waited;
  }
  return waited > 0;
}

// The scores go to the engine, for the leaderboard on every page and, at the end, the medals.
void report(bool over) {
  for (int seat = 0; seat < game.count(); ++seat) score(seat, game.points(seat));
  if (game.holder_plays()) score(knob::holder, game.points(on_knob));
  over ? finished() : scored();
}

// Whether the round's pick is this one's to undo: theirs, with its first question not yet asked.
bool undoable_by(int who) { return before.can && before.by == who && game.phase() == Phase::ready && game.asked() == before.game.asked() + 1; }

// What a seat's phones are told. web/table.js gives the page this and the phone's place at
// the table as one object, so no name here may be one of the table's (page, count, you, name,
// table, knob, pause, display, leaderboard...). Nobody is told which answer is right, or what
// anyone chose, until the time to answer is over.
std::string state(int seat) {
  static const char *const phases[] = {"lobby", "picking", "ready", "asking", "reveal", "resting", "finished"};
  const Phase phase = game.phase();
  const bool player = seat >= 0 && seat < game.count();
  const bool shown = phase == Phase::asking || phase == Phase::reveal;

  Json root;
  root.open('{').key("phase").value(phases[static_cast<int>(phase)]).key("missing").value(categories.empty());
  root.key("length").value(game.length()).key("number").value(game.asked()).key("holder").value(game.holder_plays());
  if (player) root.key("points").value(game.points(seat));
  if (player && game.watching(seat)) root.key("watching").value(true);

  if (phase == Phase::picking) {
    root.key("picker").value(game.picker()).key("offer").open('[');
    for (const int which : offer) root.value(categories[which].title);
    root.close(']');
    // Which one the knob is on, so the table can see where whoever holds it is going (owner,
    // 2026-12-27). Not while the pick is a phone's and nobody has touched the knob.
    if (game.picker() == on_knob || twisted) root.key("dial").value(chosen);
  }
  if (shown || phase == Phase::ready || phase == Phase::resting) root.key("category").value(categories[category].title);
  if (player && undoable_by(seat)) root.key("undo").value(true);
  if (shown) {
    // Whoever is no child is told that an easy one is for those who are, so that it isn't
    // taken for a silly question (owner, 2026-12-15).
    if (young && player && !is_child(seat)) root.key("young").value(true);
    root.key("question").value(question).key("answers").open('[');
    for (const std::string &each : answers) root.value(each);
    root.close(']').key("answered").open('[');
    for (int who = on_knob; who < game.count(); ++who)
      if (game.answered(who)) root.value(who);
    root.close(']');
    if (player) root.key("mine").value(game.answer(seat));
  }
  if (phase == Phase::reveal) {
    // Who chose each answer, so that a page can put everyone by theirs (owner, 2026-12-15).
    root.key("right").value(game.right()).key("chose").open('[');
    for (int which = 0; which < game.answers(); ++which) {
      root.open('[');
      for (int who = on_knob; who < game.count(); ++who)
        if (game.answer(who) == which) root.value(who);
      root.close(']');
    }
    root.close(']');
  }
  return root.close('}').text;
}

// Says what the game's time is, for the pages, with a Get Ready before it that the engine
// counts on the dial and every page (knob.h). Asks to be woken when the dial next has news:
// the question, the next second of the time to answer, or the end of the right answer's
// showing.
void clock() {
  const Phase phase = game.phase();
  const bool asking = phase == Phase::asking, timed = asking || phase == Phase::ready;
  get_ready(timed ? game.asked_at() : 0, timed ? game.ends_at() : 0);
  const int64_t time = now(), left = game.ends_at() - time;
  // Each second, and more often while the dial's answer is not yet settled: that time runs
  // down under the answers, and the question may end the moment it is over.
  const int unsettled = Choice::answer_unsettled();
  if (asking) wake_at(time + std::min<int64_t>(left > 0 ? (left - 1) % 1000 + 1 : 0, unsettled ? std::min(unsettled, 250) : 1000));
  else wake_at(phase == Phase::ready ? game.asked_at() : phase == Phase::reveal ? game.ends_at() : -1);
}

bool active_table() {
  for (int seat = 0; seat < game.count(); ++seat)
    if (seat_present(seat) || padded[seat]) return true;
  return false;
}

// What the table gives its go-ahead for (knob.h): the start and carrying on after a break,
// with everyone ready, and playing again.
void await() {
  const Phase phase = game.phase();
  go_ahead(phase == Phase::lobby ? (categories.empty() || game.count() == 0 ? "" : "Start the game")
           : phase == Phase::resting ? "Carry on" : phase == Phase::finished ? "Play again" : "",
           phase != Phase::finished && active_table());
}

// What the knob says of each step, while the game is practised (games/sdk/practice.h).
void coached() {
  switch (game.phase()) {
    case Phase::lobby: return coach("Trivia: one question for everyone at once. This practice is two questions, and they don't count.");
    case Phase::picking: return coach("One of you picks the category for the next few questions, on their phone. With no phones, twist the knob and tap.", "twist");
    case Phase::ready: return coach("A question is coming. Tap your answer on your phone. Whoever holds the knob twists to theirs and taps. A right answer is a point.");
    case Phase::reveal: return coach("Time's up. The right answer is shown, with who chose what. The next question follows by itself.");
    default: return;
  }
}

// Shows the dial and the phones whatever has changed.
void update() {
  for (int seat = -2; seat < seats(); ++seat) tell(seat, state(seat));
  redraw();
  clock();
  await();
  coached();
}

// The time to answer is over.
void closed() {
  knob_last = game.picker() == on_knob || game.answered(on_knob);
  log("Question " + std::to_string(game.asked()) + " of " + std::to_string(game.length()) + ": the answer was " + answers[game.right()]);
  report(false);
}

// The game has moved on from a question or a break: to the end, to the next pick, or to the
// round's next question.
void moved_on() {
  if (practising() && game.asked() >= 2) return practised();  // A practice is two questions.
  if (game.due()) ask_next();
  else if (game.phase() == Phase::finished) log("The game is over after " + std::to_string(game.asked()) + " questions"), report(true);
  else if (game.phase() == Phase::resting) log("The game is resting, because a break was asked for");
  else make_offer();
}

// An answer, from a phone, the dial or a controller. When it is the last one waited for, the
// time to answer ends there.
bool answer(int who, int which) {
  if (!game.answer(who, which)) return false;
  if (everyone_answered() && !Choice::answer_unsettled() && game.close(now())) closed();
  return true;
}

// What a phone may say, and what is done about it. False if it was not for them to say, or
// couldn't be done now.
// The pick is undone, and what was dealt for it goes back. False if it isn't theirs to undo.
bool unpick(int who) {
  if (!undoable_by(who)) return false;
  before.can = false;
  game = before.game;
  Category &picked = categories[category] = before.category;
  if (!picked.deck.keep() || !picked.asked.keep()) log("The questions asked couldn't be kept on the card, so some may come round again");
  log("The pick of " + picked.title + " was undone");
  return true;
}

using Act = bool (*)(int seat, int first, int second);
const std::pair<std::string_view, Act> acts[] = {
    {"answer", [](int seat, int number, int which) { return number == game.asked() && answer(seat, which); }},
    {"pick", [](int seat, int number, int which) {
       if (game.phase() != Phase::picking || seat != game.picker() || number != game.asked() || which < 0 || which >= static_cast<int>(offer.size())) return false;
       begin_round(which);
       before.can = true, before.by = seat;
       return true;
     }},
    {"unpick", [](int seat, int, int) { return unpick(seat); }},
    {"length", [](int seat, int length, int) { return seat == marshal() && game.choose(length); }},
};

// Words broken into lines no wider than `room`.
std::string wrapped(Font font, std::string_view words, int room) {
  std::string lines, line;
  for (const std::string &word : split(words, ' ')) {
    if (!line.empty() && text_width(font, line + " " + word) > room) lines += line + "\n", line.clear();
    line += (line.empty() ? "" : " ") + word;
  }
  return lines + line;
}

// Words on one line, as large as they go in `room`.
void line(std::initializer_list<Font> fonts, std::string_view words, int room, int baseline, Colour colour) {
  const Font font = largest(fonts, words, room);
  text(font, fit(font, std::string(words), room), middle, baseline, colour);
}

void begin_game() {
  if (categories.empty() || !game.start(!active_table())) return;
  log("A new game of " + std::to_string(game.length()) + " questions for " + std::to_string(game.count()));
  for (Category &each : categories) each.spent = false;
  knob_last = game.holder_plays();
  scored();  // An empty leaderboard, in place of the last game's.
  make_offer();
}

#include "dial.h"

}  // namespace

KNOB_EXPORT(start) void start() {
  read_categories();
  for (int seat = 0; seat < seats(); ++seat) game.join();
  padded.assign(seats(), false);
  if (!active_table()) {
    // With nobody to wait for, the game starts without its go-ahead. Asking for it all the same
    // tells the engine that this game has them, so that a late phone's asking to be the marshal
    // waits for one. It came up over a question, and took the holder's answer as its own.
    // await() takes it back at once.
    go_ahead("Start the game");
    begin_game();
  }
  update();
}

// A new seat watches any question already on the glass.
KNOB_EXPORT(seated) int seated(int) {
  game.join();
  padded.push_back(false);
  update();
  return 1;
}

// The go-ahead: the game starts, or is carried on after a break, or is played again.
KNOB_EXPORT(go) void go() {
  if (game.phase() == Phase::lobby) {
    begin_game();
  } else if (game.carry_on()) {
    moved_on();
  } else if (game.again() && !active_table()) {
    begin_game();
  }
  update();
}

KNOB_EXPORT(turned) void turned(int detents) {
  // The answers are the engine's to work (choice.h), which clicks for them too. A twist
  // that changed the dial's answer is that answer.
  if (game.phase() == Phase::asking) {
    const Choice::Did did = answering.answers_turned(detents);
    if (did == Choice::Did::gave && answer(on_knob, Choice::answer_given())) update();
    else if (did != Choice::Did::nothing) redraw();
    return;
  }
  const int step = detents > 0 ? 1 : -1;
  int *shown = nullptr, count = 0;
  int length = static_cast<int>(std::find(lengths.begin(), lengths.end(), game.length()) - lengths.begin());
  if (game.phase() == Phase::lobby && !marshalled()) shown = &length, count = lengths.size();
  else if (game.phase() == Phase::picking) shown = &chosen, count = offer.size();
  if (!shown) return;

  // Each stops at its ends, and the hand feels that a twist went nowhere.
  const int next = std::clamp(*shown + step, 0, count - 1);
  if (next == *shown) return click(Choice::no);
  *shown = next;
  click(Click::tick);
  if (shown == &length) game.choose(lengths[length]), update();
  else twisted = true, update();
}

KNOB_EXPORT(woke) void woke();

KNOB_EXPORT(touched) void touched(int gesture, int, int y, int, int) {
  const Phase phase = game.phase();
  // A hold is the engine's, for its menu, at every point. It asked for a break while a
  // question was out, which showed so little that the owner held, saw nothing and couldn't
  // get out (2026-12-24). A break is asked for on a phone.
  if (left_on_hold(gesture)) return;
  // The taps that start the game, carry it on and play it again are the table's go-ahead,
  // which the engine takes (go()).
  if (!is_tap(gesture)) return;
  // Played on the knob alone, a tap on the right answer goes on to the next question.
  if (phase == Phase::reveal && !active_table()) {
    if (game.seen(now())) woke();
    return;
  }
  // The answers are the engine's to work (choice.h): a tap gives one, or changes the one given.
  if (phase == Phase::asking) {
    if (answering.answers_tapped(y) == Choice::Did::gave && answer(on_knob, Choice::answer_given())) update();
    return;
  }
  // A tap on a category takes it, and a tap on none of them takes nothing (choice.h).
  if (phase != Phase::picking) return;
  const int on = picking.tapped(static_cast<int>(offer.size()), chosen, y);
  if (on < 0) return click(Choice::no);
  begin_round(chosen = on), before.can = true, before.by = on_knob;
  click(Click::tap);
  update();
}

KNOB_EXPORT(undoable) int undoable() { return undoable_by(on_knob); }
KNOB_EXPORT(undo) void undo() {
  if (unpick(on_knob)) update();
}

KNOB_EXPORT(said) void said(int seat, int size) {
  const std::string_view words = message(size);
  const size_t space = std::min(words.find(' '), words.size());
  int numbers[2] = {nobody, nobody};
  const char *at = words.data() + std::min(space + 1, words.size()), *const end = words.data() + words.size();
  for (int &number : numbers) {
    const auto [after, error] = std::from_chars(at, end, number);
    if (error != std::errc()) break;
    at = std::min(after + 1, end);
  }
  for (const auto &[name, act] : acts)
    if (name == words.substr(0, space) && act(seat, numbers[0], numbers[1])) update();
}

// A controller the marshal gave a seat answers for it: A, B, X and Y are the four answers.
// While a question is asked it does nothing else, so its stick can't move the dial's answer.
KNOB_EXPORT(pad) int pad(int seat, int buttons, int, int, int, int, int, int, int) {
  if (game.phase() != Phase::asking || seat < 0 || seat >= game.count()) return 0;
  if (game.watching(seat)) return 1;
  static constexpr int bits[most_answers] = {1, 2, 8, 16};
  for (int which = 0; which < most_answers; ++which) {
    if (!(buttons & bits[which])) continue;
    padded[seat] = true;
    if (answer(seat, which)) update();
    break;
  }
  return 1;
}

// The clock: the question is asked, or a second of the time to answer has gone, or it is
// over, or the right answer has been shown for long enough.
KNOB_EXPORT(woke) void woke() {
  const Phase before = game.phase();
  // A phone may have left since the last answer.
  if (before == Phase::asking && everyone_answered() && !Choice::answer_unsettled() && game.close(now())) {
    closed();
    return update();
  }
  if (!game.tick(now(), paused())) {
    redraw();
    clock();
    return;
  }
  // The question's arrival is felt as the engine's "Go".
  if (before != Phase::ready) {
    click(Click::tap);
    before == Phase::asking ? closed() : moved_on();
  }
  update();
}

KNOB_EXPORT(draw) void draw() { paint(); }
