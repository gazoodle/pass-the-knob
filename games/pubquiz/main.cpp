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
#include "deck.h"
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
  bool opened = false;  // Its deck has been read from the card.
};
std::vector<Category> categories;  // Empty if the pack's are missing.
Game game;
std::vector<int> offer;   // The categories a round is picked from.
int chosen = 0;           // Which of them the dial shows. One past the last ends the game.
int category = 0;         // The round's.
std::vector<int> coming;  // The round's questions still to be asked, by their numbers in the category.
std::string question;     // The one being asked.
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
    if (parts.size() == 3 && !parts[2].empty()) categories.push_back({parts[0], parts[1], parts[2].size(), {}, false});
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
  if (!picked.opened) picked.deck.open("deck-" + picked.id, picked.count), picked.opened = true;
  log(seat_name(game.quizmaster()) + " picked " + picked.title + " for round " + std::to_string(game.round() + 1));

  coming.clear();
  for (int slot = 0; slot < round_size; ++slot) coming.push_back(picked.deck.deal());
  if (!picked.deck.keep()) log("The questions asked couldn't be kept on the card, so some may come round again");

  game.pick();
  ask_next();
}

// The time to answer is over, or the quizmaster has ruled on an answer: the clue comes next,
// or an answer to rule on, or the points are given and the answer is shown.
void moved() {
  allowed = false;
  if (game.phase() == Phase::clue) log("The clue for question " + std::to_string(game.asked()) + ", whose answer is " + game.right());
  if (game.phase() != Phase::reveal) return;
  int got = 0;
  for (int seat = 0; seat < game.count(); ++seat) got += game.gained(seat) > 0;
  log("Question " + std::to_string(game.asked()) + ": the answer was " + game.right() + ", and " + std::to_string(got) + " of " + std::to_string(game.teams()) + " teams got it");
  report(false);
}

// On from the answer: the next question, the knob to the next team, or the end.
void onwards() {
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
  root.key("length").value(game.length()).key("size").value(round_size).key("teams").open('[');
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
  if (asked && phase != Phase::reading) root.key("question").value(question);
  if (timed) {
    root.key("thinking").open('[');
    for (int each = 0; each < game.count(); ++each)
      if (game.awaited(each)) root.value(each);
    root.close(']');
  }
  if (team && asked && phase != Phase::reading && phase != Phase::reveal) {
    root.key("mine").value(game.first(seat)).key("second").value(game.second(seat));
    if (timed) root.key("settled").value(game.settled(seat)).key("again").value(game.may_again(seat));
  }
  if (phase == Phase::reveal) {
    root.key("right").value(game.right()).key("marks").open('[');
    for (int each = 0; each < game.count(); ++each) {
      if (!game.plays(each)) continue;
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

// What the table gives its go-ahead for (knob.h): the start, with everyone ready, and a rematch.
void await() {
  const bool enough = !categories.empty() && game.teams() >= fewest;
  go_ahead(!enough ? "" : game.phase() == Phase::lobby ? "Start the quiz" : game.phase() == Phase::finished ? "Rematch" : "", game.phase() == Phase::lobby);
}

// Shows the dial and the phones whatever has changed.
void update() {
  for (int seat = -2; seat < seats(); ++seat) tell(seat, state(seat));
  redraw();
  clock();
  await();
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

// A row of dots, one for each of `count`, with the one chosen lit. Many dots stand closer,
// so that a row of every category stays on the glass.
void dots(int count, int lit, int row) {
  const int pitch = std::min(18, 300 / std::max(count, 1));
  for (int dot = 0; dot < count; ++dot) disc(middle + (2 * dot - count + 1) * pitch / 2, row, dot == lit ? 5 : 3, dot == lit ? white : dim);
}

// Where the round has got to, at the top of the glass, in `room`.
void draw_place(int room) {
  line({Font::fine}, std::to_string(game.number()) + " of " + std::to_string(round_size) + " \xC2\xB7 " + categories[category].title, room, 44, faint);
}

// The question, in the middle of the rows from `top` down for `height`, no wider than `room`,
// in the largest of these fonts that it fits them in.
void draw_question(std::initializer_list<Font> fonts, int top, int height, int room) {
  Font font = *fonts.begin();
  int tall = 0;
  for (const Font each : fonts) {
    const std::string words = wrapped(each, question, room);
    const int lines = static_cast<int>(std::count(words.begin(), words.end(), '\n')) + 1;
    if (each == *fonts.begin() || lines * font_line(each) <= height) font = each, tall = lines * font_line(each);
  }
  text(font, wrapped(font, question, room), middle, top + std::max(height - tall, 0) / 2 + font_ascent(font), white);
}

// How many teams the time that is running still waits for, in words.
std::string waited_for() {
  int waited = 0;
  for (int seat = 0; seat < game.count(); ++seat) waited += game.awaited(seat);
  return waited == 0 ? "Every answer is in" : waited == 1 ? "Waiting for 1 team" : "Waiting for " + std::to_string(waited) + " teams";
}

}  // namespace

KNOB_EXPORT(start) void start() {
  read_categories();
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
  } else if (phase == Phase::marking) {
    if (allowed == (step > 0)) return;
    allowed = step > 0;
    click(Click::tick);
    redraw();
  }
}

KNOB_EXPORT(touched) void touched(int gesture, int, int, int, int) {
  const Phase phase = game.phase();
  // Before a game and after one a hold leaves. During one, the engine's long hold stops it.
  if ((phase == Phase::lobby || phase == Phase::finished) && left_on_hold(gesture)) return;
  // The taps that start the game and play it again are the table's go-ahead, which the
  // engine takes (go()). The rest are the quizmaster's.
  if (!is_tap(gesture)) return;
  if (phase == Phase::picking) {
    if (chosen < static_cast<int>(offer.size())) begin_round(chosen);
    else if (game.end()) over("The quizmaster ended the game");
  } else if (phase == Phase::reading) {
    game.read(now());
  } else if (phase == Phase::marking) {
    game.mark(allowed);
    moved();
  } else if (phase == Phase::reveal) {
    onwards();
  } else {
    return;
  }
  click(Click::tap);
  update();
}

KNOB_EXPORT(said) void said(int seat, int size) {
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

KNOB_EXPORT(draw) void draw() {
  fill(ground);

  switch (game.phase()) {
    case Phase::lobby: {
      text(Font::heading, title, middle, 84, gold);
      if (categories.empty()) {
        text(Font::small, "This game's questions\nare missing from its pack", middle, 160, white);
        text(Font::plain, "Hold to leave", middle, 300, faint);
        break;
      }
      const int teams = game.teams();
      text(Font::body, teams == 1 ? "1 team" : std::to_string(teams) + " teams", middle, 140, white);
      text(Font::small, std::to_string(std::max(teams, fewest) * game.length() * round_size) + " questions", middle, 184, gold);
      text(Font::reading, marshalled() ? "The marshal chooses how many" : "Twist to change how many", middle, 212, faint);
      if (teams >= fewest) text(Font::body, go_words("Tap to start"), middle, 288, white);
      else text(Font::small, "It takes two teams", middle, 286, faint);
      text(Font::fine, "Hold to leave", middle, 322, faint);
      break;
    }

    case Phase::passing:  // The engine draws this one: the knob on its way.
      break;

    case Phase::picking: {
      text(Font::fine, "Round " + std::to_string(game.round() + 1) + " of " + std::to_string(game.rounds()), middle, 44, faint);
      line({Font::small, Font::body, Font::large}, seat_name(game.quizmaster()), 260, 96, gold);
      text(Font::note, "picks a category", middle, 126, faint);
      const bool ending = chosen >= static_cast<int>(offer.size());
      line({Font::small, Font::body, Font::large, Font::heading}, ending ? "End the quiz here" : categories[offer[chosen]].title, 310, 200, ending ? urgent : white);
      dots(static_cast<int>(offer.size()) + may_end(), chosen, 232);
      text(Font::reading, ending ? "Tap for the final scores" : "Twist to choose, tap to pick", middle, 282, faint);
      break;
    }

    case Phase::reading:
      draw_place(200);
      draw_question({Font::reading, Font::note, Font::small, Font::body}, 60, 210, 270);
      text(Font::small, "Read it out, then tap", middle, 306, gold);
      break;

    case Phase::huddle: {
      const int left = static_cast<int>((game.ends_at() - now() + 999) / 1000), total = huddle_ms / 1000;
      ring(left, total, left <= 5 ? urgent : gold, dim);
      draw_place(180);
      draw_question({Font::reading, Font::note}, 58, 140, 236);
      text(Font::small, "The teams are conferring", middle, 232, gold);
      text(Font::note, waited_for(), middle, 262, white);
      text(Font::reading, "The answer comes next,\nfor you alone", middle, 292, faint);
      break;
    }

    case Phase::clue: {
      const int left = static_cast<int>((game.ends_at() - now() + 999) / 1000), total = clue_ms / 1000;
      ring(left, total, left <= 5 ? urgent : gold, dim);
      text(Font::fine, "For your eyes only", middle, 44, faint);
      text(Font::note, "The answer", middle, 96, faint);
      line({Font::note, Font::small, Font::body, Font::large, Font::heading}, game.right(), 300, 148, gold);
      text(Font::small, "Give a clue", middle, 204, white);
      text(Font::reading, "Describe it without saying it.\nYour own team can't answer again.", middle, 232, faint);
      text(Font::note, waited_for(), middle, 296, white);
      break;
    }

    case Phase::marking: {
      const Game::Ruling ruling = game.pending();
      if (ruling.seat == nobody) break;
      line({Font::reading, Font::note}, "The answer: " + game.right(), 230, 50, gold);
      line({Font::note, Font::small}, seat_name(ruling.seat), 250, 98, faint);
      text(Font::reading, ruling.second ? "said, after the clue" : "said", middle, 120, faint);
      line({Font::note, Font::small, Font::body, Font::large}, ruling.second ? game.second(ruling.seat) : game.first(ruling.seat), 320, 178, white);
      text(Font::body, "Wrong", 108, 244, allowed ? dim : urgent);
      text(Font::body, "Right", 252, 244, allowed ? good : dim);
      text(Font::reading, "Twist to choose, tap to mark", middle, 296, faint);
      break;
    }

    case Phase::reveal: {
      draw_place(200);
      text(Font::note, "The answer", middle, 96, faint);
      line({Font::note, Font::small, Font::body, Font::large, Font::heading}, game.right(), 300, 148, gold);
      int got = 0;
      for (int seat = 0; seat < game.count(); ++seat) got += game.gained(seat) > 0;
      text(Font::small, got == 0 ? "Nobody got it" : got == 1 ? "1 team got it" : std::to_string(got) + " teams got it", middle, 210, white);
      const bool last = game.number() >= round_size;
      text(Font::small, !last ? "Tap for the next question" : game.round() + 1 >= game.rounds() ? "Tap for the final scores" : "Tap to pass the knob on", middle, 284, gold);
      break;
    }

    // The final scores are the engine's leaderboard, as every game's are.
    case Phase::finished:
      text(Font::plain, "Final scores", middle, 46, faint);
      leaderboard(66, 266, white, gold);
      if (game.teams() >= fewest) text(Font::body, go_words("Tap for a rematch"), middle, 296, white);
      else text(Font::small, "It takes two teams", middle, 294, faint);
      text(Font::plain, "Hold to leave", middle, 326, faint);
      break;
  }
}
