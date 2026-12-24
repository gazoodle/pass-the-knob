// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Pub Quiz as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the rules in
// game.h. A team is a seat, with one phone. The knob goes round the teams, and whoever has it
// is quizmaster for a round: they pick its category with a twist and a tap, read each
// question out from the dial and tap, and the teams' phones then take their answers. When
// those are in, the dial shows the quizmaster the answer, for a clue, and then any answer
// that is not plainly right or wrong, to rule on with a twist and a tap. A tap goes on from
// the answer to the next question, or passes the knob on.
//
// The knob changes hands by the engine's pass (knob::pass()), which is all the game waits for
// between rounds. The start and a rematch are the table's go-ahead.
//
// The questions are Trivia's (games/trivia/make-questions writes them, without those that
// need their four answers to be asked): `categories`, a line for each with its id, its title
// and a digit for each question, and a file for each category, `q-<id>`, with each question
// in `record` bytes: the question, its answer, and wrong answers this game has no use for. A
// question doesn't come again until all of its category have been asked, from one evening to
// the next (deck.h).
//
// What a phone says, each with the number of the question it was said at, so that one sent
// as the game moved on is not taken for the next:
//   answer <question> <words>   Its team's answer: unaided, or after the clue.
//   stick <question>            After the clue, its team keeps the answer it gave.
// between games, from the seat itself or the marshal (engine/table.h):
//   out <seat> <0 or 1>         The seat is nobody's team and sits out, or is one after all.
// and what only the marshal may say:
//   length <rounds>             How long the game is: rounds as quizmaster for each team.
//   end                         Between two questions: the game ends with the scores as they are.
#include <charconv>
#include <utility>
#include "choice.h"
#include "asked.h"
#include "deck.h"
#include "practice.h"
#include "game.h"
#include "knob.h"

using namespace knob;
using namespace pubquiz;

namespace {

constexpr Colour ground = rgb(18, 44, 36), gold = rgb(255, 196, 64), faint = rgb(170, 204, 186), urgent = rgb(255, 110, 90),
                 dim = rgb(52, 90, 74), good = rgb(120, 224, 146);
constexpr int middle = screen_size / 2;
constexpr int record = 256;  // As make-questions writes them.
const char *const title = "Pub Quiz";

struct Category {
  std::string id, title;
  size_t count = 0;     // How many questions it has.
  Deck deck;
  Asked asked;          // Those asked in any game that asks Trivia's questions (asked.h),
  std::vector<uint16_t> numbers;  // by Trivia's number for each of this category's: `n-<id>`.
  bool opened = false;  // Its deck has been read from the card.
};
std::vector<Category> categories;  // Empty if the pack's are missing.
Game game;
// The game and the picked category as they were before the quizmaster's pick, which a swipe
// to the right undoes until the first question has been read out (engine/back.h). Not where
// the table shares the dial, because there the question is on show already.
struct {
  bool can = false;
  Game game;
  Category category;
} before;
std::vector<int> offer;   // The categories a round is picked from.
int chosen = 0;           // Which of them the dial shows. One past the last ends the game.
// Where a choice is on the dial (choice.h): the categories, and Wrong and Right.
constexpr Choice picking{200, false, 284, 44, ground}, marking{236, false, 284, 44, ground};
int category = 0;         // The round's.
std::vector<int> coming;  // The round's questions still to be asked, by their numbers in the category.
std::string question;     // The one being asked.
bool selected = false;    // Right or Wrong has been chosen with a twist. Until it has, a tap marks nothing: a tap alone
                          // marked a team wrong, by a quizmaster who didn't know what was being asked (a pub, 2026-12-19).
bool allowed = false;     // What the dial shows for the answer being ruled on.
bool handed = false;      // The knob is on its way to the quizmaster.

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
    if (parts.size() == 3 && !parts[2].empty()) categories.push_back({parts[0], parts[1], parts[2].size(), {}, {}, {}, false});
  }
  if (categories.empty()) log("The pack has no questions, so the game can't be played");
}

// Reads a question of the round's category. False if the pack hasn't it.
bool read_question(int number) {
  char bytes[record];
  if (read("q-" + categories[category].id, static_cast<int64_t>(number) * record, bytes, record) != record) return false;
  std::string_view text(bytes, record);
  text = text.substr(0, text.find_last_not_of(" \n") + 1);
  const std::vector<std::string> parts = split(text, '\t');
  if (parts.size() < 2 || !game.ask(parts[1])) return false;
  question = parts[0];
  return true;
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

// The scores go to the engine, for the leaderboard on every page and, at the end, the medals.
void report(bool over) {
  for (int seat = 0; seat < game.count(); ++seat)
    if (game.plays(seat)) score(seat, game.points(seat));
  over ? finished() : scored();
}

// Whether the game may be ended where it is: between two questions, once one has been asked.
bool may_end() { return game.asked() > 0 && (game.phase() == Phase::passing || game.phase() == Phase::picking || game.phase() == Phase::reveal); }

// The knob goes to the round's quizmaster.
void pass_on() {
  handed = true;
  pass(game.quizmaster(), "Round " + std::to_string(game.round() + 1) + " of " + std::to_string(game.rounds()));
}

// The game is over, by its length or because it was ended: the medals are given.
void over(std::string_view why) {
  if (std::exchange(handed, false)) pass(nobody);
  log(std::string(why) + ", with " + std::to_string(game.asked()) + " asked");
  report(true);
}

// The categories a round is picked from: all of them, shuffled, so that the first on the
// dial, which is the easiest to pick, is not the same every time.
void make_offer() {
  offer.clear();
  for (int which = 0; which < static_cast<int>(categories.size()); ++which) offer.push_back(which);
  for (size_t last = offer.size(); last > 1; --last) std::swap(offer[last - 1], offer[knob::random() % last]);
  chosen = 0;
}

// A category is picked: the round's questions are dealt from it, and the first is to be read.
void begin_round(int which) {
  category = offer[which];
  Category &picked = categories[category];
  if (!picked.opened) {
    picked.deck.open("deck-" + picked.id, picked.count), picked.opened = true;
    // Trivia's count of the category's questions, and then its number for each of these. A
    // pack without them shares nothing.
    std::vector<uint16_t> numbers(picked.count + 1);
    if (read("n-" + picked.id, 0, numbers.data(), numbers.size() * 2) == static_cast<int>(numbers.size() * 2))
      picked.asked.open("q-" + picked.id, numbers[0]), picked.numbers.assign(numbers.begin() + 1, numbers.end());
  }
  before = {!game.shared(), game, picked};
  if (!game.shared()) log(seat_name(game.quizmaster()) + " picked " + picked.title + " for round " + std::to_string(game.round() + 1));

  coming.clear();
  bool kept = true;
  for (int slot = 0; slot < (game.shared() ? shared_size : round_size); ++slot) {
    const auto number = [&](int which) { return picked.numbers.empty() ? picked.count : picked.numbers[which]; };
    coming.push_back(deal_fresh(picked.deck, [&](int which) { return !picked.asked.has(number(which)); }, [](int) { return true; }));
    kept = picked.asked.mark(number(coming.back())) && kept;
  }
  if (!picked.deck.keep() || !kept) log("The questions asked couldn't be kept on the card, so some may come round again");

  game.pick();
  ask_next();
}

// The time to answer is over, or the quizmaster has ruled on an answer: the clue comes next,
// or an answer to rule on, or the points are given and the answer is shown.
void moved() {
  allowed = selected = false;
  if (game.phase() == Phase::clue) log("The clue for question " + std::to_string(game.asked()) + ", whose answer is " + game.right());
  if (game.phase() != Phase::reveal) return;
  int got = 0;
  for (int seat = 0; seat < game.count(); ++seat) got += game.gained(seat) > 0;
  log("Question " + std::to_string(game.asked()) + ": the answer was " + game.right() + ", and " + std::to_string(got) + " of " + std::to_string(game.teams()) + " teams got it");
  report(false);
}

// On from the answer: the next question, the knob to the next team, or the end.
void onwards() {
  if (practising()) return practised();  // A practice is one question.
  if (!game.next()) return;
  if (game.due()) ask_next();
  else if (game.phase() == Phase::finished) over("The game is over");
  else pass_on();
}

// What a seat's phones are told. web/table.js gives the page this and the phone's place at
// the table as one object, so no name here may be one of the table's (page, count, you, name,
// table, knob, waiting, display, leaderboard...). Nobody is told the question until it has
// been read out, or its answer or another team's until the reveal.
std::string state(int seat) {
  static const char *const phases[] = {"lobby", "passing", "picking", "reading", "huddle", "clue", "marking", "reveal", "finished"};
  const Phase phase = game.phase();
  const bool team = game.plays(seat);
  const bool asked = phase >= Phase::reading && phase <= Phase::reveal;
  const bool timed = phase == Phase::huddle || phase == Phase::clue;

  Json root;
  root.open('{').key("phase").value(phases[static_cast<int>(phase)]).key("missing").value(categories.empty());
  if (game.shared()) root.key("total").value(game.total());
  root.key("length").value(game.length()).key("size").value(game.shared() ? shared_size : round_size).key("teams").open('[');
  for (int each = 0; each < game.count(); ++each)
    if (game.plays(each)) root.value(each);
  root.close(']').key("round").value(std::min(game.round() + 1, std::max(game.rounds(), 1))).key("rounds").value(game.rounds());
  root.key("quizmaster").value(game.quizmaster()).key("asked").value(game.asked()).key("nth").value(game.number());
  if (team) root.key("points").value(game.points(seat));

  if (phase == Phase::picking) {
    root.key("offer").open('[');
    for (const int which : offer) root.value(categories[which].title);
    root.close(']');
  }
  if (asked) root.key("category").value(categories[category].title);
  if (asked && (game.shared() || phase != Phase::reading)) root.key("question").value(question);
  if (timed) {
    root.key("thinking").open('[');
    for (int each = 0; each < game.count(); ++each)
      if (game.awaited(each)) root.value(each);
    root.close(']');
  }
  if (team && asked && phase != Phase::reading && phase != Phase::reveal) {
    root.key("answers").value(game.answers(seat)).key("mine").value(game.first(seat)).key("second").value(game.second(seat));
    if (timed) root.key("settled").value(game.settled(seat)).key("again").value(game.may_again(seat));
  }
  if (phase == Phase::reveal) {
    root.key("right").value(game.right()).key("marks").open('[');
    for (int each = 0; each < game.count(); ++each) {
      if (!game.answers(each)) continue;  // With two teams, not the one that asked (game.h).
      root.open('{').key("who").value(each).key("first").value(game.first(each)).key("second").value(game.second(each));
      root.key("got").value(game.gained(each)).close('}');
    }
    root.close(']');
  }
  return root.close('}').text;
}

// Says what the game's time is, for the pages, and asks to be woken when the dial next has
// news: the next second of it.
void clock() {
  const Phase phase = game.phase();
  const bool timed = phase == Phase::huddle || phase == Phase::clue;
  countdown(timed ? game.ends_at() - (phase == Phase::huddle ? huddle_ms : clue_ms) : 0, timed ? game.ends_at() : 0);
  const int64_t time = now(), left = game.ends_at() - time;
  wake_at(timed ? time + (left > 0 ? (left - 1) % 1000 + 1 : 0) : -1);
}

// What follows the answer that is showing, as the go-ahead for it and the dial say it.
const char *following() {
  return game.number() < round_size ? "Next question" : game.round() + 1 >= game.rounds() ? "Final scores" : "Pass the knob on";
}

// What the table gives its go-ahead for (knob.h): the start, with everyone ready, a rematch,
// and going on from an answer (owner, 2026-12-20). Going on was the quizmaster's tap, and in
// a pub someone's tap moved the table on before it had read the answers. It is the marshal's
// now, or the knob's tap with no marshal, as every go-ahead is.
void await() {
  const bool enough = !categories.empty() && game.teams() >= fewest;
  const Phase phase = game.phase();
  if (phase == Phase::reveal && !game.shared()) return go_ahead(following());
  go_ahead(!enough ? "" : phase == Phase::lobby ? "Start the quiz" : phase == Phase::finished ? "Rematch" : "", phase == Phase::lobby);
}

// What the knob says of each step, while the game is practised (games/sdk/practice.h).
void coached() {
  switch (game.phase()) {
    case Phase::lobby: return coach("Pub Quiz: teams, with one phone each. The knob goes round, and whoever has it is quizmaster. This practice is one question.");
    case Phase::passing: return coach("The knob goes to this round's quizmaster, who presses and holds the screen to take it.", "pass");
    case Phase::picking: return coach("Quizmaster: twist to a category and tap. You choose it, so there is no need to read the list out.", "twist");
    case Phase::reading: return coach("Quizmaster: read the question out, then tap. The teams' phones show it once you have.");
    case Phase::huddle: return coach("Teams: type one answer on your phone and send it. Right first time is 2 points. A small spelling slip doesn't matter.");
    case Phase::clue: return coach("Quizmaster: you can see the answer now. Give a clue without saying it. Teams answer again for 1 point, or stick.");
    case Phase::marking: return coach("Quizmaster: the knob isn't sure of this answer. Tap Right or Wrong, or twist to one and tap.");
    case Phase::reveal: return coach("The answer, and what each team got for it. In a game, the next question follows.");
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

// What a phone may say, and what is done about it: the number that followed the word, and
// what followed that. False if it was not for them to say, or couldn't be done now.
using Act = bool (*)(int seat, int number, std::string_view rest);
const std::pair<std::string_view, Act> acts[] = {
    {"answer", [](int seat, int number, std::string_view words) {
       if (number != game.asked() || !game.answer(seat, words)) return false;
       if (game.all_settled() && game.close(now())) moved();
       return true;
     }},
    {"stick", [](int seat, int number, std::string_view) {
       if (number != game.asked() || !game.stick(seat)) return false;
       if (game.all_settled() && game.close(now())) moved();
       return true;
     }},
    {"out", [](int seat, int whose, std::string_view flag) { return (whose == seat || seat == marshal()) && (flag == "0" || flag == "1") && game.sit(whose, flag == "1"); }},
    {"length", [](int seat, int length, std::string_view) { return seat == marshal() && game.choose(length); }},
    {"rule", [](int seat, int whose, std::string_view gain) {
       if (seat != marshal() || gain.size() != 1 || !game.overrule(whose, gain[0] - '0')) return false;
       log(seat_name(seat) + " overruled the mark for " + seat_name(whose) + ": " + std::string(gain) + " points");
       report(false);
       return true;
     }},
    {"end", [](int seat, int, std::string_view) {
       if (seat != marshal() || !may_end() || !game.end()) return false;
       over("The marshal ended the game");
       return true;
     }},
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

#include "dial.h"

}  // namespace

KNOB_EXPORT(start) void start() {
  read_categories();
  if (!seats() && !categories.empty()) {
    game.spoken_round();
    make_offer();
  }
  for (int seat = 0; seat < seats(); ++seat) game.join();
  update();
}

// A phone that sits down part way is nobody's team until the game is over (game.h).
KNOB_EXPORT(seated) int seated(int) {
  game.join();
  update();
  return 1;
}

// The go-ahead: the game starts, or is played again by the same teams.
KNOB_EXPORT(go) void go() {
  if (game.phase() == Phase::reveal) return onwards(), update();
  const bool first = game.phase() == Phase::lobby;
  if (categories.empty() || !(first ? game.start() : game.again())) return;
  log(std::string(first ? "A new game" : "A rematch") + " for " + std::to_string(game.teams()) + " teams, of " + std::to_string(game.rounds()) + " rounds");
  scored();  // An empty leaderboard, in place of the last game's.
  pass_on();
  update();
}

// The quizmaster has the knob.
KNOB_EXPORT(passed) void passed(int) {
  handed = false;
  if (!game.taken()) return;
  make_offer();
  update();
}

KNOB_EXPORT(turned) void turned(int detents) {
  const int step = detents > 0 ? 1 : -1;
  const Phase phase = game.phase();
  if (phase == Phase::lobby && !marshalled()) {
    const int at = static_cast<int>(std::find(lengths.begin(), lengths.end(), game.length()) - lengths.begin());
    const int next = std::clamp(at + step, 0, static_cast<int>(lengths.size()) - 1);
    if (next == at) return;
    game.choose(lengths[next]);
    click(Click::tick);
    update();
  } else if (phase == Phase::picking) {
    // After the last category comes ending the game, once it has a question to its name.
    const int next = std::clamp(chosen + step, 0, static_cast<int>(offer.size()) - (may_end() ? 0 : 1));
    if (next == chosen) return;
    chosen = next;
    click(Click::tick);
    redraw();
  } else if (phase == Phase::marking || (game.shared() && phase == Phase::reveal)) {
    if (selected && allowed == (step > 0)) return;
    selected = true;
    allowed = step > 0;
    click(Click::tick);
    redraw();
  }
}

KNOB_EXPORT(touched) void touched(int gesture, int x, int y, int, int) {
  const Phase phase = game.phase();
  // Before a game and after one a hold leaves. During one, the engine's long hold stops it.
  if ((phase == Phase::lobby || phase == Phase::finished || (game.shared() && phase == Phase::picking)) && left_on_hold(gesture)) return;
  // The taps that start the game and play it again are the table's go-ahead, which the
  // engine takes (go()). The rest are the quizmaster's.
  if (!is_tap(gesture)) return;
  if (phase == Phase::picking) {
    // A tap on an option takes that option, and a tap on none of them takes nothing (choice.h).
    const int on = picking.tapped(static_cast<int>(offer.size()) + may_end(), chosen, y);
    if (on < 0) return click(Choice::no);
    chosen = on;
    if (chosen < static_cast<int>(offer.size())) begin_round(chosen);
    else if (game.end()) over("The quizmaster ended the game");
  } else if (phase == Phase::reading) {
    if (game.shared()) {
      selected = false;
      game.reveal();
    } else game.read(now());
  } else if (phase == Phase::marking) {
    // A tap on Wrong or on Right marks it so, with no twist.
    if (const int on = marking.pair_tapped(x, y); on >= 0) selected = true, allowed = on == 1;
    if (!selected) return click(Click::tick);
    game.mark(allowed);
    moved();
  } else if (phase == Phase::reveal) {
    if (game.shared()) {
      if (const int on = marking.pair_tapped(x, y); on >= 0) selected = true, allowed = on == 1;
      if (!selected) return;
      game.credit(allowed);
      if (game.due()) ask_next();
    }
  } else if (game.shared() && phase == Phase::finished) {
    game.spoken_round();
    make_offer();
  } else {
    return;
  }
  click(Click::tap);
  update();
}

KNOB_EXPORT(undoable) int undoable() { return before.can && game.phase() == Phase::reading && game.asked() == before.game.asked() + 1; }
KNOB_EXPORT(undo) void undo() {
  if (!undoable()) return;
  before.can = false;
  game = before.game;
  Category &picked = categories[category] = before.category;
  if (!picked.deck.keep() || !picked.asked.keep()) log("The questions asked couldn't be kept on the card, so some may come round again");
  log("The pick of " + picked.title + " was undone");
  update();
}

KNOB_EXPORT(said) void said(int seat, int size) {
  if (game.shared()) return;
  const std::string_view words = message(size);
  const size_t space = std::min(words.find(' '), words.size());
  std::string_view rest = words.substr(std::min(space + 1, words.size()));
  int number = nobody;
  const auto [after, error] = std::from_chars(rest.data(), rest.data() + rest.size(), number);
  if (error == std::errc()) rest.remove_prefix(std::min<size_t>(after - rest.data() + 1, rest.size()));
  for (const auto &[name, act] : acts)
    if (name == words.substr(0, space) && act(seat, number, rest)) update();
}

// The clock: a second of the time to answer has gone, or it is over.
KNOB_EXPORT(woke) void woke() {
  if (!game.tick(now())) {
    redraw();
    clock();
    return;
  }
  moved();
  update();
}

KNOB_EXPORT(draw) void draw() { paint(); }
