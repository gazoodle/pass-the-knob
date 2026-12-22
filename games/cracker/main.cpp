// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Christmas Cracker as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the
// rules in game.h. It is played on the knob alone, with no names. Whoever holds it has a
// cracker's contents in front of them, does what it says, taps, and passes the knob on, and
// whoever takes it has pulled the next (knob::pass(on)).
//
// What a cracker holds comes from the pack, each kind dealt in a shuffled order that is kept
// on the card (games/sdk/deck.h), so nothing comes again until all of its kind has:
//   categories, q-<id>   Trivia's questions, as games/trivia/make-questions writes them.
//   charades             A line each: what it is (film, tv, book, song or play), a '|', its title.
//   words                Round the Houses' words, a line each.
//   jokes                A line each: the question, a '|', the punchline.
//   fish-<move>.bin      The fortune fish's seven films (knob::film()), for the moves below.
//   decrees              The paper crown's rules for the table, a line each.
//   votes                A line each: one thing, a '|', the other.
// A kind the pack has nothing of never comes, and the fish needs no film: without one its
// fortune is told in words alone.
//
// The fish wants the knob resting on an open palm, as the cellophane fish lies on one, and a
// twist of the knob sets it going. A tap does nothing there, so taking the knob can't start
// it. A hold leaves for the knob's menu at any time.
//
// A charade's title and the thing to describe are for whoever holds the knob alone, so they
// hide themselves after a moment and a swipe or a twist brings them back for a look
// (games/sdk/secret.h).
//
// A crown's decree stands until the next crown, and the table is what remembers it: the knob
// shows it once and keeps nothing, so the other crackers' screens are as they were.
#include "deck.h"
#include "game.h"
#include "knob.h"
#include "secret.h"
#include "words.h"

using namespace knob;
using namespace cracker;

namespace {

constexpr Colour ground = rgb(70, 8, 16), gold = rgb(255, 204, 84), faint = rgb(232, 176, 168), green = rgb(120, 220, 140), blind = rgb(104, 22, 32);
constexpr int middle = screen_size / 2;
constexpr const char *kind_names[] = {"trivia", "charade", "describe", "joke", "fish", "crown", "vote"};

// How the fish moves and what that says of whoever holds it, as the slip in a cracker has it.
struct Fortune {
  const char *film, *move, *says;
};
constexpr Fortune fortunes[] = {
    {"fish-head.bin", "A moving head", "Jealous"},     {"fish-tail.bin", "A moving tail", "Indifferent"},
    {"fish-both.bin", "Head and tail", "In love"},     {"fish-sides.bin", "Curling sides", "Fickle"},
    {"fish-over.bin", "It turns over", "False"},       {"fish-still.bin", "Motionless", "A dead one"},
    {"fish-curl.bin", "It curls right up", "Passionate"},
};
constexpr int frame_ms = 40;  // How often the fish's film is drawn: it has 24 frames a second.

struct Category {
  std::string id;
  int count;
};
constexpr int record = 256;  // A question in a q-<id> file, as make-questions writes it.

std::vector<Category> categories;
std::vector<std::string> charades, words, jokes, decrees, votes;
Deck trivia_deck, charade_deck, word_deck, joke_deck, decree_deck, vote_deck;
Game game;

// What is out: a line saying what it is, the thing itself, and its second half, or for a
// vote the two things.
std::string label, first, second;
std::vector<std::string> answers;  // A trivia question's, in the order they are shown.
int fortune = 0;
int64_t fish_began = -1, fish_ends = 0;  // While the fish's film plays.
Secret secret;  // A charade's title or the thing to describe, which only whoever holds the knob may read.

// A file of the pack as its lines, with the empty ones left out.
std::vector<std::string> lines(std::string_view name) {
  std::string all;
  char part[1024];
  for (int got; (got = read(name, all.size(), part, sizeof part)) > 0;) all.append(part, got);

  std::vector<std::string> found;
  for (size_t at = 0; at < all.size();) {
    const size_t end = std::min(all.find('\n', at), all.size());
    if (end > at) found.push_back(all.substr(at, end - at));
    at = end + 1;
  }
  return found;
}

// The parts of a line that `between` divides.
std::vector<std::string> parts(std::string_view line, char between) {
  std::vector<std::string> found;
  for (size_t at = 0; at <= line.size();) {
    const size_t end = std::min(line.find(between, at), line.size());
    found.emplace_back(line.substr(at, end - at));
    at = end + 1;
  }
  return found;
}

int trivia_count() {
  int count = 0;
  for (const Category &category : categories) count += category.count;
  return count;
}

bool has(Kind kind) {
  switch (kind) {
    case Kind::trivia: return trivia_count() > 0;
    case Kind::charade: return !charades.empty();
    case Kind::describe: return !words.empty();
    case Kind::joke: return !jokes.empty();
    case Kind::fish: return true;
    case Kind::crown: return !decrees.empty();
    case Kind::vote: return !votes.empty();
  }
  return false;
}

// The question with this number, counting through the categories. Its answers are shuffled,
// with the right one first before that. False if the pack's file doesn't hold it.
bool ask(int number) {
  size_t category = 0;
  for (; category < categories.size() && number >= categories[category].count; ++category) number -= categories[category].count;
  char bytes[record];
  if (category == categories.size() || read("q-" + categories[category].id, static_cast<int64_t>(number) * record, bytes, record - 1) != record - 1) return false;

  std::string_view all(bytes, record - 1);
  all = all.substr(0, all.find_last_not_of(' ') + 1);
  answers = parts(all, '\t');
  if (answers.size() < 3) return false;
  first = answers.front();
  answers.erase(answers.begin());
  second = answers.front();
  for (size_t last = answers.size(); last > 1; --last) std::swap(answers[last - 1], answers[knob::random() % last]);
  return true;
}

std::string charade_label(const std::string &what) {
  return what == "film" ? "A film" : what == "tv" ? "A television programme" : what == "book" ? "A book" : what == "song" ? "A song" : "A play or a musical";
}

void tell_all() {
  Json json;
  json.open('{').key("pulled").value(game.pulled).key("kind").value(kind_names[static_cast<int>(game.kind)]);
  tell_everyone(json.close('}').text);
  redraw();
}

// Whoever has just taken the knob has pulled a cracker.
void pull() {
  game.pull(has, knob::random);  // The fish is always there, so there is always a cracker.
  answers.clear();
  second.clear();

  switch (game.kind) {
    case Kind::trivia:
      label = "Ask the table";
      if (!ask(trivia_deck.deal())) first = "This pack's questions can't be read", answers = {"Never mind"}, second = answers[0];
      trivia_deck.keep();
      break;
    case Kind::charade: {
      const auto charade = parts(charades[charade_deck.deal()], '|');
      label = charade.size() > 1 ? charade_label(charade[0]) : "A charade";
      first = charade.back();
      charade_deck.keep();
      break;
    }
    case Kind::describe:
      label = "without saying it";
      first = words[word_deck.deal()];
      word_deck.keep();
      break;
    case Kind::joke: {
      const auto joke = parts(jokes[joke_deck.deal()], '|');
      label = "Read it out";
      first = joke.front();
      second = joke.size() > 1 ? joke[1] : "";
      joke_deck.keep();
      break;
    }
    case Kind::fish:
      fortune = static_cast<int>(knob::random() % (sizeof fortunes / sizeof *fortunes));
      break;
    case Kind::crown:
      first = decrees[decree_deck.deal()];
      decree_deck.keep();
      break;
    case Kind::vote: {
      const auto vote = parts(votes[vote_deck.deal()], '|');
      first = vote.front();
      second = vote.back();
      vote_deck.keep();
      break;
    }
  }

  if (game.kind == Kind::charade || game.kind == Kind::describe) secret.show();

  // A cracker's contents are the table's own business, so the log says only its kind.
  log("Cracker " + std::to_string(game.pulled) + " is " + kind_names[static_cast<int>(game.kind)]);
  tell_all();
}

// The fish has moved, and its fortune is out.
void told() {
  fish_began = -1;
  wake_at(-1);
  game.tap();
  click(Click::tap);
  tell_all();
}

void heading(std::string_view words, Colour colour = gold) { text(Font::small, words, middle, 58, colour); }
void hint(std::string_view words) { text(Font::small, words, middle, 316, faint); }

// A paper crown: a band, five points cut out of the paper above it, and a fold down each.
void crown(int top) {
  constexpr int points = 5, wide = 28, tall = 30, left = middle - points * wide / 2;
  for (int point = 0; point < points; ++point)
    for (int row = 0; row < tall; ++row) {
      const int half = (row + 1) * wide / (2 * tall);
      rect(left + point * wide + wide / 2 - half, top + row, 2 * half, 1, gold);
      if (!row) disc(left + point * wide + wide / 2, top, 4, gold);
    }
  rect(left, top + tall, points * wide, 14, gold);
  rect(left, top + tall + 9, points * wide, 2, rgb(200, 150, 40));
}

}  // namespace

KNOB_EXPORT(start) void start() {
  for (const std::string &line : lines("categories")) {
    const auto category = parts(line, '\t');
    if (category.size() == 3 && !category[2].empty()) categories.push_back({category[0], static_cast<int>(category[2].size())});
  }
  charades = lines("charades");
  words = lines("words");
  jokes = lines("jokes");
  decrees = lines("decrees");
  votes = lines("votes");

  if (trivia_count()) trivia_deck.open("trivia", trivia_count());
  if (!charades.empty()) charade_deck.open("charades", charades.size());
  if (!words.empty()) word_deck.open("words", words.size());
  if (!jokes.empty()) joke_deck.open("jokes", jokes.size());
  if (!decrees.empty()) decree_deck.open("decrees", decrees.size());
  if (!votes.empty()) vote_deck.open("votes", votes.size());
  log("The crackers hold " + std::to_string(trivia_count()) + " questions, " + std::to_string(charades.size()) + " charades, " +
      std::to_string(words.size()) + " words, " + std::to_string(jokes.size()) + " jokes, " + std::to_string(decrees.size()) +
      " decrees and " + std::to_string(votes.size()) + " votes");

  // Whoever started the game has the first cracker.
  pull();
}

// The table is nothing to this game, so anyone may sit down at any time.
KNOB_EXPORT(seated) int seated(int) {
  tell_all();
  return 1;
}

KNOB_EXPORT(passed) void passed(int) { pull(); }

KNOB_EXPORT(woke) void woke() {
  if (secret.on()) return secret.woke();
  if (fish_began < 0) return;
  if (now() >= fish_ends || !film(fortunes[fortune].film, -1)) return told();
  wake_at(std::min(now() + frame_ms, fish_ends));
  redraw();
}

// Any twist sets the fish going, and which way it moves was the knob's choice already, so a
// spin can't be aimed.
KNOB_EXPORT(turned) void turned(int detents) {
  if (secret.on()) return secret.turned(detents);
  if (game.kind != Kind::fish || game.revealed || fish_began >= 0) return;
  const int length = film(fortunes[fortune].film, -1);
  if (!length) return told();
  fish_began = now();
  fish_ends = fish_began + length;
  click(Click::tap);
  wake_at(fish_began + frame_ms);
  redraw();
}

KNOB_EXPORT(touched) void touched(int gesture, int, int, int, int) {
  if (fish_began >= 0) return;  // The fish is moving.

  if (left_on_hold(gesture) || secret.touched(gesture) || !is_tap(gesture)) return;
  if (game.kind == Kind::fish && !game.revealed) return;  // The fish waits for a twist.
  click(Click::tick);
  if (game.tap()) {
    secret.stop();
    return pass(on, "The next cracker");
  }
  tell_all();
}

KNOB_EXPORT(draw) void draw() {
  fill(ground);
  switch (game.kind) {
    case Kind::trivia: {
      heading(label);
      text_centred(block({Font::note, Font::small}, first, 264, 84), middle, 112, white);
      int row = 190 + 14 * (4 - static_cast<int>(answers.size()));
      for (const std::string &answer : answers) {
        text(Font::small, answer, middle, row, !game.revealed ? white : answer == second ? green : faint);
        row += 28;
      }
      return hint(game.revealed ? "Tap to pass it on" : "Tap for the answer");
    }

    case Kind::charade:
    case Kind::describe:
      heading(game.kind == Kind::charade ? "Act it out" : "Describe it");
      text(Font::small, label, middle, 92, faint);
      text_centred(block({Font::small, Font::body, Font::large, Font::heading}, first, 290, 150), middle, 186, white);
      secret.draw(104, 168, blind, gold, faint);
      return hint(secret.hidden() ? "Tap when it's guessed" : "It hides in a moment");

    case Kind::joke:
      heading(label);
      if (!game.revealed) {
        text_centred(block({Font::small, Font::body, Font::large}, first, 290, 170), middle, 180, white);
        return hint("Tap for the answer");
      }
      text_centred(block({Font::note, Font::small}, first, 270, 70), middle, 112, faint);
      text_centred(block({Font::small, Font::body, Font::large}, second, 300, 120), middle, 220, gold);
      return hint("Tap to pass it on");

    case Kind::crown:
      crown(22);
      text(Font::small, "By royal decree…", middle, 104, gold);
      text_centred(block({Font::small, Font::body, Font::large}, first, 296, 120), middle, 186, white);
      text(Font::small, "Until the next crown", middle, 284, faint);
      return hint("Tap to pass it on");

    case Kind::vote:
      heading("Christmas Vote");
    {
      // Both are written as large as the longer of them can be, so neither looks the favourite.
      const bool longer = text_width(Font::small, first) >= text_width(Font::small, second);
      const Font font = block({Font::small, Font::body, Font::large}, longer ? first : second, 290, 56).font;
      text(Font::body, "1", middle, 96, gold);
      text_centred(block({font}, first, 290, 56), middle, 132, white);
      text(Font::body, "2", middle, 186, gold);
      text_centred(block({font}, second, 290, 56), middle, 222, white);
      text(Font::small, "On three, show 1 or 2", middle, 284, gold);
      return hint("Tap to pass it on");
    }

    case Kind::fish:
      // The film is the whole screen while it plays, and once it is over the fortune is out.
      if (fish_began >= 0 && film(fortunes[fortune].film, now() - fish_began) && now() < fish_ends) return;
      heading("The fortune fish");
      if (!game.revealed) {
        text(Font::large, "Rest the knob on\nyour open palm", middle, 164, white);
        return text(Font::small, "then give it a spin", middle, 250, faint);
      }
      text(Font::body, fortunes[fortune].move, middle, 124, faint);
      text(Font::small, "means you are", middle, 158, faint);
      text_centred(block({Font::body, Font::heading, Font::banner}, fortunes[fortune].says, 290, 80), middle, 214, gold);
      return hint("Tap to pass it on");
  }
}
