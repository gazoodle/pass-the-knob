// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Round the Houses as the knob runs it: a WebAssembly module (games/sdk/knob.h) around the rules in
// game.h. The game is played on the knob alone. Whoever describes holds it: the dial shows
// them the word, a tap says their partner got it, and a swipe skips a word for no points.
// The engine moves the knob from hand to hand (knob::pass()), and between turns that is all
// it takes: whoever is next holds the glass to take the knob, and no go-ahead is asked for
// (owner, 2026-12-16). The points are its
// leaderboard: a pair's, or each person's when the game is each for themselves, which it is
// unless everyone has a partner (game.h). The phones are for choosing partners before the
// game, and for whoever adjudicates a turn. Everyone with a seat but whoever guesses is told
// the word, which their page keeps covered until it is tapped (owner, 2026-12-15: for the
// humour). Whoever guesses, a phone with no seat and a big screen never are while it is
// described. Every phone and big screen is told the rest: who is describing to whom, the
// words guessed so far and the scores (web/), and the engine tells them the time left (knob::countdown()). A hold leaves for the knob's menu, except during a turn, when
// a hand gripping the glass must not end it.
//
// The words are the lists in the pack (lists/), one to a line: people, places and things, and
// an easier set of each for a pair with a child in it. Each set is dealt in a shuffled order
// that is kept on the card, so an evening doesn't meet the same word twice and nor does the
// next, until every word has been out. A word that was skipped, or was showing when the time
// ran out, goes back among those still to come (owner, 2026-12-16), and no page says what it
// was once the turn is over.
//
// What a phone says:
//   ask <seat>            Asks that seat to be its partner. They are a pair when both have asked.
//   split <seat>          Takes back its own asking, or ends its own pair.
//   out <seat> <0 or 1>   Sits itself out of the next game, or comes back in.
//   right <word>          From whoever adjudicates: the guess was right. <word> is the number
//   foul <word>           of the word they were shown, so a late press can't count against the
//                         next. A foul loses the word.
// and what only the marshal (engine/table.h) may say:
//   pair <seat> <seat>    Pairs those two, whoever they were with.
//   split <seat>          Ends anyone's pair.
//   out <seat> <0 or 1>   Sits anyone out, or brings them back.
//   adjudicate <0 or 1>   Whether someone not in the turn adjudicates it.
//   finish                Finishes it after a turn, as the dial can.
#include <algorithm>
#include <charconv>
#include <cmath>
#include <iterator>
#include <utility>
#include "game.h"
#include "knob.h"

using namespace knob;
using namespace describe;

namespace {

constexpr Colour ground = rgb(44, 18, 70), gold = rgb(255, 196, 64), faint = rgb(190, 170, 215), urgent = rgb(255, 110, 90), dim = rgb(84, 52, 116);
constexpr int middle = screen_size / 2;

// The words. There are two sets, everyone's and the easier one, each made of three lists.
const char *const kinds[] = {"Person", "Place", "Thing"};
struct Set {
  const char *lists[3];  // The files in the pack, in the order of `kinds`.
  const char *kept;      // What its order is kept on the card as.
  std::vector<std::string> words;
  std::vector<uint8_t> kind;    // Which of `kinds` each word is.
  std::vector<uint16_t> order;  // Every word once, shuffled, and how many have been dealt.
  uint16_t dealt = 0;
};
Set sets[] = {{{"people", "places", "things"}, "order", {}, {}, {}}, {{"easy-people", "easy-places", "easy-things"}, "easy-order", {}, {}, {}}};

Game game;
int set_now = 0;         // Which set this turn's words come from.
std::string word;        // The word that is showing, or was when the turn ended.
int word_kind = 0;
int word_number = -1;    // Game::word() when it was dealt.
int64_t dealt_at = 0;    // And when, for a tap that comes too soon and a word that has shown too long.
std::vector<std::string> got;  // The words guessed in this turn, for the room to see.
bool finishing = false;  // After a turn, the dial's choice: go on, or finish the game.
bool handed = false;     // After a turn, the knob is already on its way to whoever describes next.
// The describer has started the turn, and it begins at this time, after its Get Ready (owner,
// 2026-12-15: whoever guesses had no notice of the first word). Negative when none is on.
int64_t starting_at = -1;
// The game and the word as they were at the last go-ahead, for the marshal to take a turn
// that was started too soon back to.
struct Kept {
  Game game;
  std::string word;
  int word_kind, word_number;
};
Before<Kept> before;

void shuffle(Set &set) {
  for (size_t last = set.order.size(); last > 1; --last) std::swap(set.order[last - 1], set.order[knob::random() % last]);
  set.dealt = 0;
}

// Where the set has got to is kept as its size, how many have been dealt, and its order.
void keep(const Set &set) {
  std::vector<uint16_t> kept{static_cast<uint16_t>(set.order.size()), set.dealt};
  kept.insert(kept.end(), set.order.begin(), set.order.end());
  if (!save(set.kept, {reinterpret_cast<const char *>(kept.data()), kept.size() * 2})) log("The words dealt couldn't be kept on the card, so some may come round again");
}

// Reads a set's lists, and takes up its order where the last game left it. An order kept for
// lists of another size is no use, and is shuffled afresh.
void read_set(Set &set) {
  for (size_t list = 0; list < std::size(set.lists); ++list) {
    std::string text;
    char part[1024];
    for (int got; (got = read(set.lists[list], text.size(), part, sizeof part)) > 0;) text.append(part, got);
    for (size_t at = 0; at < text.size();) {
      const size_t end = std::min(text.find('\n', at), text.size());
      if (end > at) set.words.push_back(text.substr(at, end - at)), set.kind.push_back(list);
      at = end + 1;
    }
  }

  const size_t count = set.words.size();
  std::vector<uint16_t> kept(count + 3);  // One more than there should be, to see a longer one.
  const bool whole = load(set.kept, 0, kept.data(), kept.size() * 2) == static_cast<int>((count + 2) * 2);
  std::vector<bool> seen(count);
  bool good = whole && kept[0] == count && kept[1] <= count;
  for (size_t at = 0; good && at < count; ++at) {
    good = kept[at + 2] < count && !seen[kept[at + 2]];
    if (good) seen[kept[at + 2]] = true;
  }
  if (good) {
    set.order.assign(kept.begin() + 2, kept.begin() + 2 + count);
    set.dealt = kept[1];
  } else {
    for (size_t at = 0; at < count; ++at) set.order.push_back(at);
    shuffle(set);
  }
  log(std::string(set.kept) + ": " + std::to_string(count) + " words, " + std::to_string(set.dealt) + " dealt before");
}

bool no_words() { return sets[0].words.empty(); }

// The next word of this turn's set. When every word has been out, they are shuffled again.
void deal() {
  Set &set = sets[set_now];
  if (set.dealt >= set.order.size()) shuffle(set);
  const int which = set.order[set.dealt++];
  word = set.words[which];
  word_kind = set.kind[which];
  word_number = game.word();
  dealt_at = now();
}

// The word that is showing goes back among those still to come, anywhere but next if there
// is anywhere else.
void put_back() {
  Set &set = sets[set_now];
  if (set.dealt == 0) return;
  const size_t at = --set.dealt, left = set.order.size() - at;
  std::swap(set.order[at], set.order[at + (left > 1 ? 1 + knob::random() % (left - 1) : 0)]);
}

std::string names(const Pair &pair) { return seat_name(pair.one) + " & " + seat_name(pair.other); }

// A pair's names in `room`: whole if they fit, and otherwise the longer cut, or both, so that
// neither is lost. The engine's leaderboard does the same (engine/scores.h).
std::string names(Font font, const Pair &pair, int room) {
  const std::string one = seat_name(pair.one), other = seat_name(pair.other);
  const int both = room - text_width(font, " & "), half = both / 2;
  return fit(font, one, std::max(half, both - text_width(font, other))) + " & " + fit(font, other, std::max(half, both - text_width(font, one)));
}

// The easier words are for a turn with a child in it, whichever of the two describes.
bool child(int seat) { return seat_age(seat) > 0 && seat_age(seat) < child_under; }
bool easier() { return !sets[1].words.empty() && (child(game.describer()) || child(game.guesser())); }

// Someone to adjudicate the turn: anyone not in it whose phone is there, a player or not.
int an_adjudicator() {
  std::vector<int> able;
  for (int seat = 0; seat < seats(); ++seat)
    if (seat != game.describer() && seat != game.guesser() && seat_present(seat)) able.push_back(seat);
  if (able.empty() && game.adjudicated()) log("Nobody else has a phone open, so the describer judges this turn");
  return able.empty() ? nobody : able[knob::random() % able.size()];
}

// Who describes next, after the turn that is over, without moving on to it.
int next_describer() {
  Game peek = game;
  return peek.next() ? peek.describer() : nobody;
}

// The points, for the engine's leaderboards: each person's, or each pair's.
void report(bool final) {
  if (game.solo()) for (const Player &player : game.players()) score(player.seat, player.points);
  else for (const Pair &pair : game.pairs()) score_pair(pair.one, pair.other, pair.points);
  if (final) finished(); else scored();
}

// Whether a seat is in the game of each for themselves that is on.
bool playing(int seat) {
  const auto &players = game.players();
  return std::any_of(players.begin(), players.end(), [seat](const Player &player) { return player.seat == seat; });
}

// What a seat's phones are told. web/table.js gives the page this and the phone's place at the
// table as one object, so no name here may be one of the table's (page, count, you, name,
// table, knob, ages). While a word is described it is told to seats only, and never to
// whoever guesses it.
std::string state(int seat) {
  static const char *const phases[] = {"pairing", "passing", "ready", "playing", "over", "finished"};
  const Phase phase = game.phase();
  Json root;
  root.open('{').key("phase").value(phases[static_cast<int>(phase)]);
  root.key("partners").open('[');
  for (int other = 0; other < seats(); ++other) root.value(game.partner(other));
  root.close(']').key("asked").open('[');
  for (int other = 0; other < seats(); ++other) root.value(game.asked(other));
  root.close(']').key("pairs").open('[');
  for (const Pair &pair : game.pairs()) root.open('{').key("one").value(pair.one).key("other").value(pair.other).key("points").value(pair.points).close('}');
  root.close(']').key("can_start").value(game.can_start(seats())).key("adjudicated").value(game.adjudicated()).key("no_words").value(no_words());
  // Who is in the game, and whether it is each for themselves: the one that is on, or before
  // it the one a start would begin.
  const bool before = phase == Phase::pairing, solo = before ? !game.in_pairs(seats()) : game.solo();
  root.key("solo").value(solo).key("in").open('[');
  for (int other = 0; other < seats(); ++other) root.value(before ? !game.out(other) : solo ? playing(other) : game.partner(other) != nobody);
  root.close(']');

  if (phase != Phase::pairing && phase != Phase::finished) {
    root.key("round").value(game.round()).key("describer").value(game.describer()).key("guesser").value(game.guesser());
    root.key("easier").value(easier()).key("seconds").value(static_cast<int>(turn_ms / 1000));
  }
  if (phase == Phase::playing || phase == Phase::over) {
    root.key("adjudicator").value(game.adjudicator());
    root.key("right").value(game.right()).key("fouls").value(game.fouls()).key("skipped").value(game.skipped());
    if (phase == Phase::over) root.key("next").value(next_describer());
    root.key("got").open('[');
    for (const std::string &one : got) root.value(one);
    root.close(']');
  }
  const bool sees = phase == Phase::playing && seat >= 0 && seat != game.guesser();
  if (sees) root.key("word").value(word).key("kind").value(kinds[word_kind]).key("number").value(word_number);
  return root.close('}').text;
}

// The turn's clock. The engine tells every page the time, after the Get Ready it counts on
// the dial and every page (knob.h), and the dial is woken each time the seconds left change,
// to draw them.
void clock() {
  if (game.phase() != Phase::ready) starting_at = -1;
  if (starting_at >= 0) {
    get_ready(starting_at, starting_at + turn_ms);
    return wake_at(starting_at);
  }
  const bool timed = game.phase() == Phase::playing;
  get_ready(timed ? game.ends_at() - turn_ms : 0, timed ? game.ends_at() : 0);
  if (!timed) return;
  const int64_t left_ms = game.ends_at() - now();
  wake_at(now() + (left_ms > 0 ? (left_ms - 1) % 1000 + 1 : 0));
}

// Shows the dial and the phones whatever has changed, and keeps the turn's clock going.
void update() {
  if (game.phase() == Phase::playing && word_number != game.word()) deal();
  for (int seat = -2; seat < seats(); ++seat) tell(seat, state(seat));
  redraw();

  // What the table gives its go-ahead for (knob.h): the start, with everyone ready, and
  // playing again. Between turns the knob moves the game on. A turn can be taken back until
  // its points are given.
  const Phase phase = game.phase();
  if (phase == Phase::pairing || phase == Phase::over || phase == Phase::finished) before.forget();
  go_ahead(phase == Phase::pairing ? (game.can_start(seats()) && !no_words() ? "Start the game" : "")
           : phase == Phase::finished ? "Play again" : "",
           phase == Phase::pairing, before.kept());
  clock();
}

// What the dial and a phone both do.
bool begin() {
  if (no_words() || !game.begin(seats())) return false;
  log(game.solo() ? "A new game, each for themselves, with " + std::to_string(game.players().size()) + " playing"
                  : "A new game, with " + std::to_string(game.pairs().size()) + " pairs");
  report(false);
  pass(game.describer());
  return true;
}
bool correct() {
  if (!game.correct()) return false;
  got.push_back(word);
  click(Click::tap);
  report(false);  // The big screen's scores go up as the points are won.
  return true;
}
bool finish() {
  if (!game.finish()) return false;
  if (std::exchange(handed, false)) pass(nobody);
  log("The game was finished after " + std::to_string(game.turn() + 1) + " turns");
  report(true);
  return true;
}
// The next turn, with the game as it was kept for the marshal to take that turn back to.
bool next_turn() {
  const Kept was{game, word, word_kind, word_number};
  if (!game.next()) return false;
  before.keep(was);
  return true;
}
bool judged(int seat, int number) { return seat == game.adjudicator() && number == game.word(); }

// What a phone may say, and what is done about it. False if it was not for them to say, or
// couldn't be done now.
using Act = bool (*)(int seat, int first, int second);
const std::pair<std::string_view, Act> acts[] = {
    {"ask", [](int seat, int other, int) { return game.ask(seat, other, seats()); }},
    {"pair", [](int seat, int one, int other) { return seat == marshal() && game.pair(one, other, seats()); }},
    {"split", [](int seat, int who, int) { return (seat == who || seat == marshal()) && game.split(who); }},
    {"out", [](int seat, int who, int out) { return (seat == who || seat == marshal()) && game.sit_out(who, out == 1, seats()); }},
    {"adjudicate", [](int seat, int on, int) { return seat == marshal() && game.adjudicate(on == 1); }},
    {"right", [](int seat, int number, int) { return judged(seat, number) && correct(); }},
    {"foul", [](int seat, int number, int) { return judged(seat, number) && game.foul(); }},
    {"finish", [](int seat, int, int) { return seat == marshal() && finish(); }},
};

// The word, as large as it goes in three lines or fewer, about the middle of the glass and
// clear of what is above and below it.
void draw_word() {
  constexpr int room = 268, most_lines = 3, tallest = 144;
  for (const Font font : {Font::banner, Font::title, Font::heading, Font::large, Font::body}) {
    std::string lines, line;
    int count = 1;
    bool fits = true;
    for (size_t at = 0; at < word.size();) {
      const size_t end = std::min(word.find(' ', at), word.size());
      const std::string next = word.substr(at, end - at), longer = line.empty() ? next : line + " " + next;
      if (text_width(font, longer) <= room) {
        line = longer;
      } else {
        fits = fits && !line.empty() && text_width(font, next) <= room;
        lines += line + "\n";
        line = next;
        ++count;
      }
      at = end + 1;
    }
    lines += line;
    const int height = count * font_line(font);
    if ((!fits || count > most_lines || height > tallest) && font != Font::body) continue;

    text(font, lines, middle, 176 - height / 2 + font_ascent(font), white);
    return;
  }
}

// The turn's time as a ring of dots round the edge, which go out one by one from the top.
void draw_ring(int left) {
  constexpr int dots = 60;
  ring(left * dots / static_cast<int>(turn_ms / 1000), dots, left <= 10 ? urgent : gold, dim);
}

}  // namespace

KNOB_EXPORT(start) void start() {
  for (Set &set : sets) read_set(set);
  if (no_words()) log("The pack has no words in it, so there is nothing to describe");
  update();
}

// Someone who sits down during a game has no partner until the next.
KNOB_EXPORT(seated) int seated(int) {
  update();
  return 1;
}

// Whoever describes next has taken the knob: at the start of the game, or after a turn, which
// is the turn moving on.
KNOB_EXPORT(passed) void passed(int) {
  if (std::exchange(handed, false)) next_turn();
  game.passed();
  update();
}

// The go-ahead: the game starts, or it is played again.
KNOB_EXPORT(go) void go() {
  const Kept was{game, word, word_kind, word_number};
  if (game.phase() == Phase::pairing && begin()) before.keep(was);
  else if (game.phase() == Phase::finished) game.again();
  update();
}

// The marshal takes back a turn that was started too soon, to where the go-ahead for it was
// given. The words it showed have been out, as any that were shown.
KNOB_EXPORT(back) int back() {
  Kept kept{game, word, word_kind, word_number};
  if (!before.restore(kept)) return 0;
  game = kept.game, word = kept.word, word_kind = kept.word_kind, word_number = kept.word_number;
  pass(nobody);
  finishing = handed = false;
  log("The turn was taken back");
  update();
  return 1;
}

// After a turn, a twist chooses between going on and finishing, where the knob gives the
// go-ahead. A marshal finishes the game from their phone.
KNOB_EXPORT(turned) void turned(int detents) {
  if (game.phase() != Phase::over || finishing == (detents > 0) || marshalled()) return;
  finishing = detents > 0;
  click(Click::tick);
  update();
}

KNOB_EXPORT(touched) void touched(int gesture, int, int, int, int) {
  const bool swipe = gesture >= static_cast<int>(Gesture::north) && gesture <= static_cast<int>(Gesture::west);
  if (game.phase() != Phase::playing && left_on_hold(gesture)) return;

  // The taps that started the game and played again are now the table's go-ahead, which the
  // engine takes (go()).
  switch (game.phase()) {
    // The describer's tap starts the Get Ready, and the turn begins when it is over (woke()).
    case Phase::ready:
      if (!is_tap(gesture) || starting_at >= 0) break;
      starting_at = now() + ready_ms;
      click(Click::tap);
      break;
    case Phase::playing:
      if (is_tap(gesture)) {
        if (now() - dealt_at >= dead_ms) correct();
      } else if (swipe && game.skip()) {
        put_back();
        click(Click::tick);
      }
      break;
    // After a turn, where the knob is not already on its way: a tap goes on, or finishes the
    // game if that was twisted to. A quizmaster keeps the knob for the next turn.
    case Phase::over:
      if (!is_tap(gesture)) break;
      click(Click::tap);
      if (finishing) finish();
      else if (next_turn() && game.phase() == Phase::passing) pass(game.describer());
      finishing = false;
      break;
    default:
      break;
  }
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

// The clock: the turn begins, or ends, or has a second less, with a tick for each of the last
// five.
KNOB_EXPORT(woke) void woke() {
  if (game.phase() == Phase::ready && starting_at >= 0) {
    if (now() < starting_at) return clock();
    set_now = easier();
    got.clear();
    // From when it was to begin, so that the time the engine was told is the turn's.
    if (game.start(starting_at, an_adjudicator())) log(seat_name(game.describer()) + " describes to " + seat_name(game.guesser()) + (set_now ? ", with the easier words" : ""));
    return update();
  }
  if (!game.tick(now())) {
    // A second less is news for the dial alone: the pages have the time from the engine,
    // which also clicks the knob as it runs down, and taps it at the end.
    redraw();
    clock();
    return;
  }

  finishing = false;
  put_back();
  log((game.solo() ? seat_name(game.guesser()) : names(game.playing())) + " got " + std::to_string(game.right()) + " in " + seat_name(game.describer()) + "'s turn");
  for (const Set &set : sets) keep(set);
  report(false);
  // With a marshal about, who can finish the game from their phone, the knob goes straight
  // to whoever describes next. Otherwise the dial waits, for a tap to go on or a twist to finish.
  if (const int next = next_describer(); marshalled() && next != game.describer()) {
    handed = true;
    pass(next, std::to_string(game.right()) + " right this turn");
  }
  update();
}

KNOB_EXPORT(draw) void draw() {
  fill(ground);

  switch (game.phase()) {
    case Phase::pairing: {
      const Font title = largest({Font::large, Font::heading, Font::title}, "Round the Houses", 290);
      text(title, "Round the Houses", middle, 74, gold);
      if (no_words()) {
        text(Font::small, "This game's words\nare missing from its pack", middle, 160, white);
        text(Font::plain, "Hold to leave", middle, 300, faint);
        break;
      }
      // A row for each pair, and one for those with no partner yet.
      int row = 112;
      for (const Pair &pair : game.pairs()) text(Font::plain, names(Font::plain, pair, 290), middle, row, white), row += 26;
      // Who has no partner, by name if the names fit and by number if they don't.
      std::string alone;
      int lone = 0;
      for (int seat = 0; seat < seats(); ++seat)
        if (game.partner(seat) == nobody && !game.out(seat)) alone += (lone++ ? ", " : "") + seat_name(seat);
      alone = "No partner: " + alone;
      if (text_width(Font::note, alone) > 270) alone = std::to_string(lone) + (lone == 1 ? " has no partner" : " have no partner");
      const bool can_start = game.can_start(seats()), in_pairs = game.in_pairs(seats());
      if (game.pairs().empty()) text(Font::body, can_start ? "Choose partners on your\nphones, or play each\nfor themselves" : "Choose your partners\non your phones", middle, can_start ? 150 : 160, white);
      else if (lone) text(Font::note, alone, middle, row, faint);

      // What a tap would start, which depends on whether everyone has a partner.
      if (can_start && !game.pairs().empty()) text(Font::note, in_pairs ? "In pairs" : "Each for themselves", middle, 266, gold);
      if (can_start) text(Font::body, go_words("Tap to start"), middle, 294, white);
      else text(Font::small, "It takes two to play", middle, 290, faint);
      text(Font::fine, "Hold to leave", middle, 326, faint);
      break;
    }

    case Phase::passing:  // The engine draws this one.
      break;

    case Phase::ready: {
      const std::string describer = seat_name(game.describer()), guesser = seat_name(game.guesser());
      const Font font = largest({Font::small, Font::body, Font::large, Font::title}, describer, 290);
      const Font second = largest({Font::small, Font::body}, guesser, 300);
      text(Font::small, "Round " + std::to_string(game.round()), middle, 56, faint);
      text(font, fit(font, describer, 290), middle, 122, gold);
      text(Font::small, "describes to", middle, 156, faint);
      text(second, fit(second, guesser, 300), middle, 196, white);
      text(Font::note, "Tap for each one they get", middle, 232, white);
      text(Font::note, "Swipe to skip one, for no points", middle, 254, white);
      text(Font::body, "Tap to start", middle, 296, gold);
      text(Font::fine, std::to_string(turn_ms / 1000) + " seconds" + (easier() ? ", easier words" : ""), middle, 324, faint);
      break;
    }

    case Phase::playing: {
      const int left = game.left(now());
      draw_ring(left);
      text(Font::small, std::string(kinds[word_kind]) + " · " + std::to_string(game.right()) + " right", middle, 62, faint);
      draw_word();
      // The two things to do. A word that has shown a while has the skip pointed out, larger
      // and changing colour each second (owner, 2026-12-16).
      const bool stuck = now() - dealt_at >= stuck_ms;
      text(Font::note, "✔ Tap: got it", middle, 262, white);
      text(stuck ? Font::body : Font::note, "❌ Swipe: skip", middle, stuck ? 292 : 286, !stuck ? white : left % 2 ? gold : urgent);
      text(Font::body, std::to_string(left), middle, 328, left <= 10 ? urgent : gold);
      break;
    }

    case Phase::over: {
      const std::string side = game.solo() ? fit(Font::plain, seat_name(game.guesser()), 250) : names(Font::plain, game.playing(), 250);
      text(Font::small, "Time's up", middle, 52, faint);
      text(Font::giant, std::to_string(game.right()), middle, 126, gold);
      text(Font::small, "right this turn", middle, 156, faint);
      text(Font::plain, side + "  " + std::to_string(game.points()), middle, 204, white);
      text(Font::body, finishing ? "Tap to finish" : next_describer() != game.describer() ? "Tap to pass it on" : "Tap to go on", middle, 282, white);
      if (!marshalled()) text(Font::fine, finishing ? "Twist back to go on" : "Twist to finish the game", middle, 314, faint);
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
