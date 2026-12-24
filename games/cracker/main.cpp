// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Christmas Cracker as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the
// rules in game.h. It is played on the knob alone, with no names. Whoever holds it has a
// cracker's contents in front of them, something and then a joke, does what each says, taps,
// and passes the knob on, and whoever takes it has pulled the next (knob::pass(on)).
//
// Whoever starts it first says whether charades are in, as they mean getting up to act,
// which suits the lounge better than the lunch table (owner, 2026-12-22). Out is where it
// starts. Each cracker is then pulled on the glass in one of the pack's films of a pull,
// which a tap skips, and the knob kicks at its snap.
//
// What a cracker holds comes from the pack, each kind dealt in a shuffled order that is kept
// on the card (games/sdk/deck.h), so nothing comes again until all of its kind has:
//   categories, q-<id>   Trivia's questions, as games/trivia/make-questions writes them.
//   charades             A line each: what it is (film, tv, book, song or play), a '|', its title.
//   words                Round the Houses' words, a line each.
//   jokes                A line each: the question, a '|', the punchline.
//   fish-<move>.bin      The fortune fish's seven films (knob::film()), for the moves below.
//   pull-<name>.bin      The films of a cracker being pulled, below.
//   decrees              The paper crown's rules for the table, a line each.
//   votes                A line each: one thing, a '|', the other.
// A kind the pack has nothing of never comes, and nothing needs a film: without the pull's
// the contents are there at once, and without the fish's its fortune is told in words alone.
//
// The fish wants the knob resting on an open palm, as the cellophane fish lies on one, and a
// twist of the knob sets it going. A tap does nothing there, so taking the knob can't start
// it. A hold leaves for the knob's menu from the question about charades. Anywhere else the
// game does nothing with one, so the engine asks whether to stop (owner, 2026-12-22: a finger
// held on a question to keep a place in it must not end the game).
//
// A charade's title and the thing to describe are for whoever holds the knob alone, so they
// hide themselves after a moment and a swipe or a twist brings them back for a look
// (games/sdk/secret.h).
//
// A crown's decree stands until the next crown, and the table is what remembers it: the knob
// shows it once and keeps nothing, so the other crackers' screens are as they were.
#include "choice.h"
#include "asked.h"
#include "deck.h"
#include "game.h"
#include "knob.h"
#include "practice.h"
#include "secret.h"
#include "words.h"

using namespace knob;
using namespace cracker;

namespace {

constexpr Colour ground = rgb(70, 8, 16), gold = rgb(255, 204, 84), faint = rgb(232, 176, 168), blind = rgb(104, 22, 32);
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
constexpr int frame_ms = 40;  // How often a film is drawn: it has 24 frames a second.

// The films of a cracker being pulled, which Codex made (owner, 2026-12-22), and when each
// snaps: the knob kicks then, and only ticks for the damp squib, which fizzles.
struct Pull {
  const char *film;
  int snap_ms;
  Click kick;
};
constexpr Pull pulls[] = {
    {"pull-classic.bin", 1000, Click::tap}, {"pull-squib.bin", 1000, Click::tick}, {"pull-loud.bin", 1000, Click::tap},
    {"pull-tug.bin", 1500, Click::tap},     {"pull-sparkle.bin", 1000, Click::tap},
};

struct Category {
  std::string id;
  int count;
  Asked asked;  // Those asked in any game that asks Trivia's questions (asked.h).
};
constexpr int record = 256;  // A question in a q-<id> file, as make-questions writes it.

std::vector<Category> categories;
std::vector<std::string> charades, words, jokes, decrees, votes;
Deck trivia_deck, charade_deck, word_deck, joke_deck, decree_deck, vote_deck;
// The decks as they were when charades were asked about. A swipe to the right while the first
// cracker is being pulled goes back to that question (engine/back.h), and the cracker goes
// back in with it, since what was in it may have hung on the answer.
struct {
  bool can = false;
  Deck trivia, charade, word, joke, decree, vote;
} before;
Game game;

bool asking = false;        // Whoever started it is saying whether charades are in.
// Where a choice is on the dial (choice.h): Yes and No to charades, and a question's answer.
constexpr Choice yes_or_no{226, false, 284, 44, ground}, answered{230, false, 284, 44, ground};
bool charades_in = false;

// What is out: a line saying what it is, the thing itself, and its second half, or for a
// vote the two things. Then the joke, and its punchline.
std::string label, first, second, quip, punchline;
std::vector<std::string> answers;  // A trivia question's, in the order they are shown.
int fortune = 0;
Secret secret;  // A charade's title or the thing to describe, which only whoever holds the knob may read.

// The film that is the whole screen while it plays: a cracker being pulled, or the fish.
struct Playing {
  std::string film;
  int64_t began = -1, ends = 0, snap = -1;  // The snap is when the knob kicks, if it is to.
  Click kick = Click::tap;
} playing;
bool pulling = false;          // The film is a cracker being pulled, and not the fish.
bool helping = false;          // The film is the console's, showing how the fish is set going.
std::vector<int> pull_films;   // Which of `pulls` the pack has.
int last_pull = -1;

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

// Whether a question, numbered as ask() numbers them, has been asked in no game.
bool fresh(int number) {
  for (const Category &category : categories) {
    if (number < category.count) return !category.asked.has(number);
    number -= category.count;
  }
  return false;
}

bool has(Kind kind) {
  switch (kind) {
    case Kind::trivia: return trivia_count() > 0;
    case Kind::charade: return charades_in && !charades.empty();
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
  if (category < categories.size()) categories[category].asked.mark(number);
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
  return "Act out this " + std::string(what == "film" ? "film" : what == "tv" ? "TV programme" : what == "book" ? "book" : what == "song" ? "song" : "play or musical");
}

// A page is told what kind is out once it is, and nothing while a cracker is being pulled.
void tell_all() {
  Json json;
  json.open('{').key("pulled").value(game.pulled);
  if (!asking && !pulling) json.key("kind").value(kind_names[static_cast<int>(game.out())]);
  tell_everyone(json.close('}').text);
  redraw();
}

void coached();

void wake_for_film() {
  const int64_t next = std::min(now() + frame_ms, playing.ends);
  wake_at(playing.snap >= 0 ? std::min(next, playing.snap) : next);
}

// Plays a film of the pack's over the whole screen. False if the pack hasn't it.
bool play(const std::string &name, int snap_ms = -1, Click kick = Click::tap) {
  const int length = film(name, -1);
  if (!length) return false;
  playing = {name, now(), now() + length, snap_ms < 0 ? -1 : now() + snap_ms, kick};
  wake_for_film();
  redraw();
  return true;
}

// One of the pull's films at random, and not the one before where there is another.
bool play_pull() {
  std::vector<int> fresh;
  for (const int each : pull_films)
    if (each != last_pull || pull_films.size() == 1) fresh.push_back(each);
  if (fresh.empty()) return false;
  last_pull = fresh[knob::random() % fresh.size()];
  return play(pulls[last_pull].film, pulls[last_pull].snap_ms, pulls[last_pull].kick);
}

// The practice round (games/sdk/practice.h): one cracker of each kind, in this order, with
// charades in whatever the table would choose, and the pull's film for the first alone.
constexpr Kind practice_order[] = {Kind::trivia, Kind::vote, Kind::describe, Kind::charade, Kind::crown, Kind::fish};
size_t practice_at = 0;

// What the knob says of what is out, while the game is practised.
void coached() {
  if (!practising() || pulling) return;
  switch (game.out()) {
    case Kind::trivia:
      return coach(game.revealed ? "That was the answer. Tap again to go on." : "A quiz question. Read it and its answers out, let the table guess, then tap for the answer.", "tap");
    case Kind::vote: return coach("Read both out, then count to three. Everyone puts one hand up for the first, or two hands for the second. Then tap.");
    case Kind::describe: return coach("Describe it without saying the word. Swipe any way for another. It hides after a moment: twist to look again. Tap when it's guessed.", "swipe");
    case Kind::charade: return coach("Stand up and act it out without a word. Swipe any way for another one, and tap when someone gets it.");
    case Kind::crown: return coach("You wear the crown. Read your rule out. The table keeps it until the next crown. Then tap.");
    case Kind::fish: return coach(game.revealed ? "Tell the table your fortune, then tap." : "Lay the knob flat on your open palm and give it a spin.", game.revealed ? "" : "palm");
    case Kind::joke: return coach(game.revealed ? "Every cracker ends on its joke. Tap, then pass the knob to the next person." : "Your joke. Read it out, wait for the groans, then tap for the punchline.");
  }
}

// The cracker has been pulled and what was in it is out.
void spilled() {
  pulling = false;
  if (game.out() == Kind::charade || game.out() == Kind::describe) secret.show();
  tell_all();
  coached();
}

// Deals what is in a cracker of this kind.
void deal() {
  answers.clear();
  second.clear();

  switch (game.kind) {
    case Kind::trivia:
      if (!ask(deal_fresh(trivia_deck, fresh, [](int) { return true; }))) first = "This pack's questions can't be read", answers = {"Never mind"}, second = answers[0];
      trivia_deck.keep();
      break;
    case Kind::charade: {
      const auto charade = parts(charades[charade_deck.deal()], '|');
      label = charade.size() > 1 ? charade_label(charade[0]) : "Act it out";
      first = charade.back();
      charade_deck.keep();
      break;
    }
    case Kind::describe:
      first = words[word_deck.deal()];
      word_deck.keep();
      break;
    case Kind::joke: break;  // Every cracker has one, below.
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

}

// A charade or a word that whoever has it can't do is swapped for another, while it shows.
bool swapped(int gesture) {
  const bool swipe = gesture >= static_cast<int>(Gesture::north) && gesture <= static_cast<int>(Gesture::west);
  if (!swipe || !secret.on() || secret.hidden()) return false;
  deal();
  click(Click::tap);
  secret.show();
  return true;
}

// Whoever has just taken the knob has pulled a cracker.
void pull() {
  // A practice has had one of each kind once this is asked for the kind after the last.
  if (practising() && practice_at == sizeof practice_order / sizeof *practice_order) return practised();
  game.pull(has, knob::random);  // The fish is always there, so there is always a cracker.
  if (practising()) {
    // The kinds come in the practice's order, each if the pack has it.
    while (practice_at < sizeof practice_order / sizeof *practice_order && !has(practice_order[practice_at])) ++practice_at;
    if (practice_at == sizeof practice_order / sizeof *practice_order) return practised();
    game.kind = practice_order[practice_at++], game.joking = false, game.bag.clear();
  }
  if (!game.joking) deal();

  if (game.jokes) {
    const auto joke = parts(jokes[joke_deck.deal()], '|');
    quip = joke.front();
    punchline = joke.size() > 1 ? joke[1] : "";
    joke_deck.keep();
  }

  // A cracker's contents are the table's own business, so the log says only its kind.
  log("Cracker " + std::to_string(game.pulled) + " is " + kind_names[static_cast<int>(game.out())]);
  if (!(pulling = (!practising() || game.pulled == 1) && play_pull())) return spilled();
  coach("A cracker is being pulled. In it are a joke and something else. Tap to skip the pull.");
  tell_all();
}

// The fish has moved, and its fortune is out.
void told() {
  game.tap();
  click(Click::tap);
  tell_all();
  coached();
}

// The film is over, or a tap skipped the pull's.
void ended() {
  playing.began = -1;
  wake_at(-1);
  if (std::exchange(helping, false)) return redraw();
  if (pulling) return spilled();
  told();
}

#include "dial.h"

}  // namespace

KNOB_EXPORT(start) void start() {
  for (const std::string &line : lines("categories")) {
    const auto category = parts(line, '\t');
    if (category.size() == 3 && !category[2].empty()) categories.push_back({category[0], static_cast<int>(category[2].size()), {}}), categories.back().asked.open("q-" + category[0], category[2].size());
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
  for (int each = 0; each < static_cast<int>(sizeof pulls / sizeof *pulls); ++each)
    if (film(pulls[each].film, -1)) pull_films.push_back(each);
  log("The crackers hold " + std::to_string(trivia_count()) + " questions, " + std::to_string(charades.size()) + " charades, " +
      std::to_string(words.size()) + " words, " + std::to_string(jokes.size()) + " jokes, " + std::to_string(decrees.size()) +
      " decrees and " + std::to_string(votes.size()) + " votes, with " + std::to_string(pull_films.size()) + " films of a pull");

  // Whoever started the game has the first cracker, once they have said whether charades are in.
  // A practice shows a charade whatever the table would choose.
  charades_in = practising();
  if (charades.empty() || practising()) return pull();
  asking = true;
  tell_all();
}

// The table is nothing to this game, so anyone may sit down at any time.
KNOB_EXPORT(seated) int seated(int) {
  tell_all();
  return 1;
}

KNOB_EXPORT(passed) void passed(int) { pull(); }

KNOB_EXPORT(woke) void woke() {
  if (playing.began < 0) {
    if (secret.on()) secret.woke();
    return;
  }
  if (playing.snap >= 0 && now() >= playing.snap) {
    click(playing.kick);
    playing.snap = -1;
  }
  if (now() >= playing.ends) return ended();
  wake_for_film();
  redraw();
}

// A twist chooses whether charades are in. Any twist sets the fish going, and which way it
// moves was the knob's choice already, so a spin can't be aimed.
KNOB_EXPORT(turned) void turned(int detents) {
  if (helping) ended();  // The twist the help film asks for.
  if (playing.began >= 0) return;
  if (asking) {
    charades_in = !charades_in;
    click(Click::tick);
    return redraw();
  }
  if (secret.on()) return secret.turned(detents);
  if (game.out() != Kind::fish || game.revealed) return;
  if (!play(fortunes[fortune].film)) return told();
  click(Click::tap);
}

KNOB_EXPORT(touched) void touched(int gesture, int x, int y, int, int) {
  if (asking && left_on_hold(gesture)) return;
  if (playing.began >= 0) {
    if (pulling && is_tap(gesture)) ended();  // A tap skips the pull, and the fish is left to move.
    return;
  }

  if (swapped(gesture) || secret.touched(gesture) || !is_tap(gesture)) return;
  click(Click::tick);
  if (asking) {
    // A tap on Yes or on No takes that one (choice.h).
    if (const int on = yes_or_no.pair_tapped(x, y); on >= 0) charades_in = on == 0;
    asking = false;
    log(charades_in ? "Charades are in" : "Charades are out");
    before = {true, trivia_deck, charade_deck, word_deck, joke_deck, decree_deck, vote_deck};
    return pull();
  }
  // The fish waits for a twist, and a tap is shown how (the console's help-palm.bin).
  if (game.out() == Kind::fish && !game.revealed) {
    helping = play("help-palm.bin");
    return;
  }
  const bool done = game.tap();
  secret.stop();  // Whatever is next, a charade or a word to describe is done with.
  if (done && practising() && practice_at == sizeof practice_order / sizeof *practice_order) return practised();
  if (done) {
    coach("Now pass the knob to the next person. They press and hold the screen to take it, and that pulls their cracker.", "pass");
    return pass(on, "The next cracker");
  }
  tell_all();
  coached();
}

KNOB_EXPORT(undoable) int undoable() { return before.can && pulling && playing.began >= 0 && game.pulled == 1; }
KNOB_EXPORT(undo) void undo() {
  if (!undoable()) return;
  before.can = pulling = false;
  playing.began = -1;
  wake_at(-1);
  game = {};
  trivia_deck = before.trivia, charade_deck = before.charade, word_deck = before.word, joke_deck = before.joke, decree_deck = before.decree, vote_deck = before.vote;
  for (const Deck *deck : {&trivia_deck, &charade_deck, &word_deck, &joke_deck, &decree_deck, &vote_deck})
    if (deck->size()) deck->keep();
  asking = true;
  log("The answer about charades was undone");
  tell_all();
}

KNOB_EXPORT(draw) void draw() { paint(); }
