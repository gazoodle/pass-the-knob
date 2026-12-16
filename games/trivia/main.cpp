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
// A hold during a game asks for a break, as a phone can (knob::pause()), and the game rests
// after the question until the table carries it on.
//
// What a phone says, each with the number of the question it was said at, so that a press
// made as the game moved on is not taken for the next:
//   answer <question> <which>   Its answer, 0 to 3 as they are shown.
//   pick <question> <which>     From whoever's pick it is: the round's category, of those offered.
// and what only the marshal (engine/table.h) may say:
//   length <questions>          How long the game is.
#include <charconv>
#include <utility>
#include "deck.h"
#include "game.h"
#include "knob.h"

using namespace knob;
using namespace trivia;

namespace {

constexpr Colour ground = rgb(30, 18, 66), gold = rgb(255, 196, 64), faint = rgb(190, 178, 224), urgent = rgb(255, 110, 90),
                 dim = rgb(74, 58, 122), good = rgb(120, 224, 146);
// The four answers are a controller's A, B, X and Y, in a controller's colours.
constexpr Colour colours[most_answers] = {rgb(110, 210, 110), rgb(245, 100, 90), rgb(96, 160, 255), rgb(250, 204, 70)};
constexpr char names[] = "ABXY";
constexpr int middle = screen_size / 2;
constexpr int record = 256;  // As make-questions writes them.
constexpr int fewest = 6;    // Categories to pick from, at the least.
constexpr int child = 12;    // Anyone younger at the table brings easier questions.
const char *const title = "Trivia";

struct Category {
  std::string id, title, levels;  // A digit for each question: 1 a child can answer, 3 is hard.
  Deck deck;
  bool opened = false;  // Its deck has been read from the card.
  bool spent = false;   // A round in this game used up the last of its questions not yet asked.
};
std::vector<Category> categories;  // Empty if the pack's are missing.
Game game;
std::vector<int> offer;   // The categories this round is picked from.
int chosen = 0;           // Which of them the dial shows.
int category = 0;         // The round's.
std::vector<int> coming;  // The round's questions still to be asked, by their numbers in the category.
std::string question;     // The one being asked,
bool young = false;       // whether it is one a child can answer,
std::vector<std::string> answers;  // and its answers as they are shown.
int dial = 0;             // The answer the dial shows.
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
    if (parts.size() == 3 && !parts[2].empty()) categories.push_back({parts[0], parts[1], parts[2], {}, false, false});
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
  dial = 0;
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
}

// A category is picked: the round's questions are dealt from it, and the first is asked. With
// a child at the table three in five are the easiest, and with none, none are, where the
// category has enough of each left. Why (owner, 2026-12-15): "What colour is the sky on a
// clear day?" is silly at a table of adults.
void begin_round(int which) {
  category = offer[which];
  Category &picked = categories[category];
  if (!picked.opened) picked.deck.open("deck-" + picked.id, picked.levels.size()), picked.opened = true;
  log(seat_name(game.picker()) + "'s pick is " + picked.title + ", with " + std::to_string(picked.deck.size() - picked.deck.dealt()) + " of its questions not yet asked");

  const bool easier = child_at_table();
  const int count = std::min(round_size, game.length() - game.asked());
  // A deck with none left starts again with all of them. A round that takes the last of
  // them is the category's last in this game, so that none is asked twice in it.
  const size_t left = picked.deck.dealt() >= picked.deck.size() ? picked.deck.size() : picked.deck.size() - picked.deck.dealt();
  picked.spent = left <= static_cast<size_t>(count);
  coming.clear();
  for (int slot = 0; slot < count; ++slot) {
    const bool easy = easier && slot % 2 == 0;
    coming.push_back(picked.deck.deal([&](int number) { return (picked.levels[number] == '1') == easy; }));
  }
  std::reverse(coming.begin(), coming.end());  // They are asked from the back.
  if (!picked.deck.keep()) log("The questions asked couldn't be kept on the card, so some may come round again");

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
    if (!seat_present(seat) && !padded[seat]) continue;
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

  if (phase == Phase::picking) {
    root.key("picker").value(game.picker()).key("offer").open('[');
    for (const int which : offer) root.value(categories[which].title);
    root.close(']');
  }
  if (shown || phase == Phase::ready || phase == Phase::resting) root.key("category").value(categories[category].title);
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
  if (asking) wake_at(time + (left > 0 ? (left - 1) % 1000 + 1 : 0));
  else wake_at(phase == Phase::ready ? game.asked_at() : phase == Phase::reveal ? game.ends_at() : -1);
}

// What the table gives its go-ahead for (knob.h): the start and carrying on after a break,
// with everyone ready, and playing again.
void await() {
  const Phase phase = game.phase();
  go_ahead(phase == Phase::lobby ? (categories.empty() || game.count() == 0 ? "" : "Start the game")
           : phase == Phase::resting ? "Carry on" : phase == Phase::finished ? "Play again" : "",
           phase != Phase::finished);
}

// Shows the dial and the phones whatever has changed.
void update() {
  for (int seat = -2; seat < seats(); ++seat) tell(seat, state(seat));
  redraw();
  clock();
  await();
}

// The time to answer is over.
void closed() {
  knob_last = game.answered(on_knob);
  log("Question " + std::to_string(game.asked()) + " of " + std::to_string(game.length()) + ": the answer was " + answers[game.right()]);
  report(false);
}

// The game has moved on from a question or a break: to the end, to the next pick, or to the
// round's next question.
void moved_on() {
  if (game.due()) ask_next();
  else if (game.phase() == Phase::finished) log("The game is over after " + std::to_string(game.asked()) + " questions"), report(true);
  else if (game.phase() == Phase::resting) log("The game is resting, because a break was asked for");
  else make_offer();
}

// An answer, from a phone, the dial or a controller. When it is the last one waited for, the
// time to answer ends there.
bool answer(int who, int which) {
  if (!game.answer(who, which)) return false;
  if (everyone_answered() && game.close(now())) closed();
  return true;
}

// What a phone may say, and what is done about it. False if it was not for them to say, or
// couldn't be done now.
using Act = bool (*)(int seat, int first, int second);
const std::pair<std::string_view, Act> acts[] = {
    {"answer", [](int seat, int number, int which) { return number == game.asked() && answer(seat, which); }},
    {"pick", [](int seat, int number, int which) {
       if (game.phase() != Phase::picking || seat != game.picker() || number != game.asked() || which < 0 || which >= static_cast<int>(offer.size())) return false;
       begin_round(which);
       return true;
     }},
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

// A row of dots, one for each of `count`, with the one chosen lit. Many dots stand closer,
// so that a row of every category stays on the glass.
void dots(int count, int lit, int row) {
  const int pitch = std::min(18, 300 / std::max(count, 1));
  for (int dot = 0; dot < count; ++dot) disc(middle + (2 * dot - count + 1) * pitch / 2, row, dot == lit ? 5 : 3, dot == lit ? white : dim);
}

// Where the game has got to and the question, at the top of the glass.
void draw_question() {
  line({Font::fine}, std::to_string(game.asked()) + " of " + std::to_string(game.length()) + " \xC2\xB7 " + categories[category].title, 200, 44, faint);
  std::string words = wrapped(Font::note, question, 250);
  const bool small = std::count(words.begin(), words.end(), '\n') > 2;
  if (small) words = wrapped(Font::reading, question, 250);
  text(small ? Font::reading : Font::note, words, middle, small ? 68 : 76, white);
}

}  // namespace

KNOB_EXPORT(start) void start() {
  read_categories();
  for (int seat = 0; seat < seats(); ++seat) game.join();
  padded.assign(seats(), false);
  update();
}

// Someone who sits down part way plays from where the game is.
KNOB_EXPORT(seated) int seated(int) {
  game.join();
  padded.push_back(false);
  update();
  return 1;
}

// The go-ahead: the game starts, or is carried on after a break, or is played again.
KNOB_EXPORT(go) void go() {
  if (game.phase() == Phase::lobby) {
    if (categories.empty() || !game.start()) return;
    log("A new game of " + std::to_string(game.length()) + " questions for " + std::to_string(game.count()));
    for (Category &each : categories) each.spent = false;
    knob_last = false;
    scored();  // An empty leaderboard, in place of the last game's.
    make_offer();
  } else if (game.carry_on()) {
    moved_on();
  } else {
    game.again();
  }
  update();
}

KNOB_EXPORT(turned) void turned(int detents) {
  const int step = detents > 0 ? 1 : -1;
  int *shown = nullptr, count = 0;
  int length = static_cast<int>(std::find(lengths.begin(), lengths.end(), game.length()) - lengths.begin());
  if (game.phase() == Phase::lobby && !marshalled()) shown = &length, count = lengths.size();
  else if (game.phase() == Phase::picking) shown = &chosen, count = offer.size();
  else if (game.phase() == Phase::asking && !game.answered(on_knob)) shown = &dial, count = game.answers();
  if (!shown) return;

  // The answers go round, as there is no first among them. The others stop at their ends.
  const int next = shown == &dial ? (dial + step + count) % count : std::clamp(*shown + step, 0, count - 1);
  if (next == *shown) return;
  *shown = next;
  click(Click::tick);
  if (shown == &length) game.choose(lengths[length]), update();
  else redraw();
}

KNOB_EXPORT(touched) void touched(int gesture, int, int, int, int) {
  const Phase phase = game.phase();
  // Before a game and after one a hold leaves. During one it asks for a break.
  if (phase == Phase::lobby || phase == Phase::finished) {
    if (left_on_hold(gesture)) return;
  } else if (gesture == static_cast<int>(Gesture::hold)) {
    if (paused()) return;
    click(Click::tap);
    pause();
    redraw();
    return;
  }
  // The taps that start the game, carry it on and play it again are the table's go-ahead,
  // which the engine takes (go()).
  if (!is_tap(gesture)) return;
  if (phase == Phase::picking) begin_round(chosen);
  else if (phase != Phase::asking || !answer(on_knob, dial)) return;
  click(Click::tap);
  update();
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

KNOB_EXPORT(draw) void draw() {
  fill(ground);
  const std::string of = " of " + std::to_string(game.length());

  switch (game.phase()) {
    case Phase::lobby: {
      text(Font::heading, title, middle, 84, gold);
      if (categories.empty()) {
        text(Font::small, "This game's questions\nare missing from its pack", middle, 160, white);
        text(Font::plain, "Hold to leave", middle, 300, faint);
        break;
      }
      text(Font::body, std::to_string(game.count()) + " at the table", middle, 140, white);
      text(Font::small, std::to_string(game.length()) + " questions", middle, 184, gold);
      text(Font::reading, marshalled() ? "The marshal chooses how many" : "Twist to change how many", middle, 212, faint);
      if (game.count() > 0) text(Font::body, go_words("Tap to start"), middle, 288, white);
      else text(Font::small, "Nobody is at the table", middle, 286, faint);
      text(Font::fine, "Hold to leave", middle, 322, faint);
      break;
    }

    case Phase::picking: {
      text(Font::fine, "Round " + std::to_string(game.asked() / round_size + 1) + " of " + std::to_string((game.length() + round_size - 1) / round_size), middle, 44, faint);
      line({Font::small, Font::body, Font::large}, seat_name(game.picker()), 260, 96, gold);
      text(Font::note, "picks a category", middle, 126, faint);
      line({Font::small, Font::body, Font::large, Font::heading}, categories[offer[chosen]].title, 310, 200, white);
      dots(offer.size(), chosen, 232);
      text(Font::reading, "Twist to choose, tap to pick", middle, 282, faint);
      if (seat_present(game.picker())) text(Font::fine, "or on their phone", middle, 306, faint);
      break;
    }

    case Phase::ready:  // The engine draws this one: its Get Ready.
      break;

    case Phase::asking: {
      const int left = static_cast<int>((game.ends_at() - now() + 999) / 1000), total = answer_ms / 1000;
      ring(left, total, left <= 5 ? urgent : gold, dim);
      draw_question();
      const bool locked = game.answered(on_knob);
      const int shown = locked ? game.answer(on_knob) : dial;
      disc(middle, 186, 17, colours[shown]);
      text(Font::small, std::string(1, names[shown]), middle, 193, black);
      line({Font::reading, Font::note, Font::small, Font::body}, answers[shown], 300, 236, white);
      dots(game.answers(), shown, 258);
      text(Font::reading, locked ? "Your answer is in" : "Twist to choose, tap to answer", middle, 290, locked ? good : faint);
      int in = 0;
      for (int who = on_knob; who < game.count(); ++who) in += game.answered(who);
      text(Font::fine, std::to_string(in) + (in == 1 ? " has answered" : " have answered"), middle, 316, faint);
      break;
    }

    case Phase::reveal: {
      draw_question();
      int got = 0;
      for (int who = on_knob; who < game.count(); ++who) got += game.answer(who) == game.right();
      disc(middle, 186, 17, colours[game.right()]);
      text(Font::small, std::string(1, names[game.right()]), middle, 193, black);
      line({Font::reading, Font::note, Font::small, Font::body}, answers[game.right()], 300, 236, gold);
      text(Font::note, got == 0 ? "Nobody got it" : got == 1 ? "1 got it right" : std::to_string(got) + " got it right", middle, 270, faint);
      if (game.answered(on_knob)) {
        const bool right = game.answer(on_knob) == game.right();
        text(Font::small, right ? "You got it!" : "Not this time", middle, 304, right ? good : urgent);
      } else if (paused()) {
        text(Font::reading, "A break comes next", middle, 302, faint);
      }
      break;
    }

    case Phase::resting:
      text(Font::small, "After question " + std::to_string(game.asked()) + of, middle, 100, faint);
      text(Font::heading, "A break", middle, 164, gold);
      text(Font::body, go_words("Tap to carry on"), middle, 244, white);
      break;

    // The final scores are the engine's leaderboard, as every game's are.
    case Phase::finished:
      text(Font::plain, "Final scores", middle, 46, faint);
      leaderboard(66, 266, white, gold);
      text(Font::body, go_words("Tap to play again"), middle, 296, white);
      text(Font::plain, "Hold to leave", middle, 326, faint);
      break;
  }
}
