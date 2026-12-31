// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Heads, Bodies and Legs as the knob runs it: a WebAssembly module (games/sdk/knob.h) around
// the rules in game.h. It is played on phones (web/): everyone draws the part that is out,
// the drawings move round, and then each creature is unrolled on every page and on the dial.
//
// A drawing is a sketch (game.h), which a phone sends as "draw <sketch>" and which goes into
// what other pages are told as it came, once it has been checked to be one. Whoever is
// waiting for the others may send one to the wall, "post <sketch>", which the big screen and
// the dial show. The dial draws a sketch's lines and not its emoji, which its font hasn't.
//
// A part has a time (seconds_a_part), told with knob::get_ready(). When it is up, each phone
// that still owes its part is told to hurry and sends what it has, and a moment later
// whatever is missing is left blank.
//
// Starting, the next creature, counting the votes and another round wait for the go-ahead
// (knob::go_ahead()), and nothing here takes a tap. There is no practice round (owner,
// 2026-12-31).
#include "game.h"
#include "knob.h"

using namespace knob;
using namespace bodies;

namespace {

constexpr Colour ground = rgb(20, 26, 48), paper = rgb(246, 237, 214), gold = rgb(255, 196, 64), faint = rgb(160, 170, 200);
// The page's eight inks (web/src/sketch.js), in the same order.
constexpr Colour inks[8] = {rgb(28, 26, 20),  rgb(214, 54, 43),  rgb(240, 138, 28), rgb(46, 158, 79),
                            rgb(43, 111, 214), rgb(138, 63, 192), rgb(232, 90, 160), rgb(122, 74, 33)};
constexpr int middle = screen_size / 2;
// A sketch on the dial: a panel at 15/32 of its size, which the round screen has room for.
constexpr int pane_width = 240, pane_height = 180, pane_left = 60, pane_top = 88;
constexpr int64_t ready_ms = 3000;   // The Get Ready before a part.
constexpr int64_t grace_ms = 2500;   // For a hurried phone's drawing to arrive.
constexpr int64_t unroll_ms = 2500;  // Between one part of a creature and the next.
constexpr int64_t rest_ms = 2000;    // Between one seat's doodles.
constexpr size_t wall_room = 6;      // The newest doodles, which are all that is kept.
constexpr int64_t doodle_ms = 120000;  // How long one stays on the wall (owner, 2026-12-31).
constexpr uint64_t no_time = ~uint64_t{0};
constexpr const char *phase_names[] = {"waiting", "drawing", "reveal", "voting", "result", "over"};

struct Doodle {
  int seat;
  std::string sketch;
  int64_t until;  // When it comes off the wall.
};

Game game;
int64_t begins = 0, ends = 0;  // The time of the part that is out.
bool hurrying = false;         // Its time is up, and the phones that owe it are sending what they have.
int64_t unroll_at = -1;        // When the next part of a creature comes out.
std::vector<Doodle> wall;
std::map<int, int64_t> posted;  // When each seat last sent a doodle.
std::vector<uint16_t> pane;

bool lobby() { return game.phase == Phase::waiting && seats() >= fewest; }
// The Get Ready before a part: nothing of it is told yet, and nothing drawn is taken.
bool readying() { return game.phase == Phase::drawing && now() < begins; }
// What one person must settle: ending the game and wiping the wall. The marshal, or anyone
// at the table while there is none there.
bool may_run(int seat) { return seat >= 0 && (seat == marshal() || !marshalled()); }

void creature(Json &json, int paper, int shown) {
  json.open('{').key("id").value(game.round * 100 + paper).key("number").value(paper + 1).key("by").open('[');
  for (int part = 0; part < parts; ++part) json.value(game.artist(paper, part));
  json.close(']').key("parts").open('[');
  for (int part = 0; part < shown; ++part) json.value(game.papers[paper][part]);
  json.close(']').close('}');
}

std::string state(int seat) {
  Json json;
  json.open('{').key("phase").value(lobby() ? "lobby" : readying() ? "ready" : phase_names[static_cast<int>(game.phase)]);
  json.key("round").value(game.round).key("theme").value(themes[game.theme]).key("ink").value(static_cast<int>(longest_sketch));
  json.key("drawers").open('[');
  for (const int drawer : game.drawers) json.value(drawer);
  json.close(']');

  if (game.phase == Phase::drawing) {
    json.key("part").value(game.part);
    if (!readying()) {
      json.key("in").open('[');
      for (int index = 0; index < game.count(); ++index)
        if (game.drawn[index]) json.value(game.drawers[index]);
      json.close(']');
    }
    if (!readying() && game.owes(seat)) {
      json.key("draw").value(true);
      // ponytail: the whole part above is told, and the page shows its bottom strip. Cut it
      // to the strip here if anyone is found reading the rest out of their browser.
      if (game.part > 0) json.key("above").value(game.papers[game.paper_of(game.drawer(seat))][game.part - 1]);
      if (hurrying) json.key("hurry").value(true);
    }
  }
  if (game.phase == Phase::reveal) {
    json.key("of").value(game.count()).key("unrolled").value(game.unrolled()).key("creature");
    creature(json, game.showing, game.shown);
  }
  if (game.phase == Phase::voting || game.phase == Phase::result) {
    json.key("creatures").open('[');
    for (int paper = 0; paper < game.count(); ++paper) {
      json.open('{').key("id").value(game.round * 100 + paper).key("head").value(game.artist(paper, 0));
      if (game.phase == Phase::result) json.key("votes").value(game.votes_for(paper));
      json.close('}');
    }
    json.close(']');
  }
  if (game.phase == Phase::voting) {
    json.key("voted").open('[');
    for (const auto &[voter, vote] : game.votes) json.value(voter);
    json.close(']');
    if (game.votes.count(seat)) json.key("mine").value(game.votes.at(seat));
    if (game.count() > 2 && game.drawer(seat) >= 0) json.key("own").value(game.drawer(seat));
  }
  if (game.phase == Phase::result) {
    json.key("winners").open('[');
    for (const int paper : game.winners) json.value(paper);
    json.close(']');
    if (!game.winners.empty()) json.key("best"), creature(json, game.winners[0], parts);
    if (may_run(seat)) json.key("end").value(true);
  }

  // The wall, for whoever has nothing to do but look at it: before the first round and while
  // a part is drawn, and not a phone that is drawing. Once the creatures are out it would be
  // in their way (owner, 2026-12-31).
  const bool walled = game.phase == Phase::waiting || (game.phase == Phase::drawing && !game.owes(seat));
  if (walled) {
    json.key("wall").open('[');
    for (const Doodle &doodle : wall) json.open('{').key("seat").value(doodle.seat).key("sketch").value(doodle.sketch).close('}');
    json.close(']');
    if (may_run(seat) && !wall.empty()) json.key("wipe").value(true);
  }
  return json.close('}').text;
}

// What the table gives its go-ahead for.
void await() {
  switch (game.phase) {
    case Phase::waiting: return go_ahead(lobby() ? "Start drawing" : "", true);
    case Phase::reveal: return go_ahead(!game.unrolled() ? "" : game.showing + 1 < game.count() ? "Next creature" : "Vote for the best");
    case Phase::voting: return go_ahead(game.votes.empty() ? "" : "Count the votes");
    case Phase::result: return go_ahead("Another round", true);
    case Phase::over: return go_ahead("Play again");
    default: return go_ahead("");
  }
}

void update() {
  wall.erase(std::remove_if(wall.begin(), wall.end(), [](const Doodle &doodle) { return now() >= doodle.until; }), wall.end());
  for (int seat = -2; seat < seats(); ++seat) tell(seat, state(seat));
  await();
  redraw();

  // The one wake: the next thing that happens by the clock, a doodle coming off the wall
  // among them. No time at all is the largest number, so the soonest is the least.
  uint64_t at = no_time;
  if (game.phase == Phase::drawing) at = readying() ? begins : hurrying ? ends + grace_ms : ends;
  if (game.phase == Phase::reveal && !game.unrolled()) at = unroll_at;
  for (const Doodle &doodle : wall) at = std::min<uint64_t>(at, doodle.until);
  wake_at(at == no_time ? -1 : static_cast<int64_t>(at));
}

// A part is out to be drawn.
void start_part() {
  hurrying = false;
  begins = now() + ready_ms;
  ends = begins + seconds_a_part * 1000;
  get_ready(begins, ends);
}

// The part that was out is finished with, by the last drawing or the clock.
void parted() {
  if (game.phase == Phase::drawing) return start_part();
  hurrying = false;
  countdown(0, 0);
  unroll_at = now() + unroll_ms;
  log("Round " + std::to_string(game.round) + " is drawn, and its " + std::to_string(game.count()) + " creatures are unrolled");
}

// A round begins, for everyone with a phone that has its page open.
void begin() {
  std::vector<int> present;
  for (int seat = 0; seat < seats(); ++seat)
    if (seat_present(seat)) present.push_back(seat);
  if (!game.begin(present, static_cast<int>(random() % theme_count))) return log("No round began: it takes two phones with the page open");
  log("Round " + std::to_string(game.round) + " begins with " + std::to_string(game.count()) + " drawing: " + themes[game.theme]);
  start_part();
}

// Everyone's points so far, for the engine's leaderboard.
void report(bool final) {
  for (const auto &[seat, points] : game.points) score(seat, points);
  if (final) finished();
  else scored();
}

void count_votes() {
  if (!game.tally()) return;
  click(Click::tap);
  std::string whose;
  for (const int paper : game.winners) whose += (whose.empty() ? "" : " and ") + seat_name(game.artist(paper, 0));
  log(whose.empty() ? "Nobody voted, so nobody scored" : "The best was started by " + whose);
  report(false);
}

// Everyone who drew and still has their page open has voted.
bool all_voted() {
  for (const int seat : game.drawers)
    if (seat_present(seat) && !game.votes.count(seat)) return false;
  return !game.votes.empty();
}

int number(std::string_view digits) {
  if (digits.empty() || digits.size() > 3) return -1;
  int value = 0;
  for (const char digit : digits) {
    if (digit < '0' || digit > '9') return -1;
    value = value * 10 + digit - '0';
  }
  return value;
}

// A sketch's lines on the dial: a creature's on paper, and a doodle's on the dial itself,
// where its black ink is white.
void show(std::string_view sketch, bool on_paper = true) {
  pane.assign(pane_width * pane_height, on_paper ? paper : ground);
  const auto dot = [](int x, int y, Colour colour) {
    for (int row = y - 1; row < y + 2; ++row)
      for (int column = x - 1; column < x + 2; ++column)
        if (row >= 0 && row < pane_height && column >= 0 && column < pane_width) pane[row * pane_width + column] = colour;
  };
  for (const Stroke &stroke : strokes(sketch)) {
    Point from{stroke.points[0].x * 15 / 32, stroke.points[0].y * 15 / 32};
    for (const Point &point : stroke.points) {
      const Point to{point.x * 15 / 32, point.y * 15 / 32};
      const int steps = std::max({std::abs(to.x - from.x), std::abs(to.y - from.y), 1});
      for (int step = 0; step <= steps; ++step) dot(from.x + (to.x - from.x) * step / steps, from.y + (to.y - from.y) * step / steps, stroke.colour == 0 && !on_paper ? white : inks[stroke.colour]);
      from = to;
    }
  }
  pixels(pane_left, pane_top, pane_width, pane_height, pane.data());
}

}  // namespace

KNOB_EXPORT(start) void start() { update(); }

// Someone who sits down draws from the next round, and may vote in this one.
KNOB_EXPORT(seated) int seated(int) {
  update();
  return 1;
}

KNOB_EXPORT(said) void said(int seat, int size) {
  const std::string_view words = message(size);
  const size_t space = words.find(' ');
  const std::string_view what = words.substr(0, space), rest = space == std::string_view::npos ? "" : words.substr(space + 1);

  if (what == "draw") {
    const int part = game.part;
    if (readying() || !game.submit(seat, rest)) return;
    if (game.phase != Phase::drawing || game.part != part) parted();
  } else if (what == "post") {
    if (seat < 0 || rest.empty() || !drawable(rest) || (posted.count(seat) && now() < posted[seat] + rest_ms)) return;
    posted[seat] = now();
    wall.push_back({seat, std::string(rest), now() + doodle_ms});
    if (wall.size() > wall_room) wall.erase(wall.begin());
  } else if (what == "wipe") {
    if (!may_run(seat) || wall.empty()) return;
    log(seat_name(seat) + " wiped the wall");
    wall.clear();
  } else if (what == "vote") {
    if (!game.vote(seat, number(rest))) return;
    if (all_voted()) count_votes();
  } else if (what == "end") {
    if (!may_run(seat) || !game.finish()) return;
    log(seat_name(seat) + " ended the game in round " + std::to_string(game.round));
    report(true);
  } else {
    return;
  }
  update();
}

KNOB_EXPORT(go) void go() {
  if (lobby() || game.phase == Phase::result || game.phase == Phase::over) {
    begin();
  } else if (game.phase == Phase::reveal) {
    if (!game.next()) return;
    unroll_at = now() + unroll_ms;
  } else if (game.phase == Phase::voting) {
    count_votes();
  }
  update();
}

KNOB_EXPORT(woke) void woke() {
  if (game.phase == Phase::drawing && !readying()) {
    if (now() >= ends + grace_ms) {
      log("Time ran out on the " + std::string(part_names[game.part]) + " with " + std::to_string(game.in()) + " of " + std::to_string(game.count()) + " in");
      game.close();
      parted();
    } else if (now() >= ends) {
      hurrying = true;
    }
  } else if (game.phase == Phase::reveal && now() >= unroll_at && game.unroll()) {
    unroll_at = now() + unroll_ms;
    click(Click::tick);
  }
  update();
}

KNOB_EXPORT(draw) void draw() {
  fill(ground);
  switch (game.phase) {
    case Phase::waiting:
      if (!lobby()) return text(Font::body, "This takes two or\nmore with phones", middle, 160, white);
      text(Font::heading, "Heads, Bodies", middle, 126, white);
      text(Font::heading, "and Legs", middle, 168, white);
      text(Font::small, "Everyone draws a part\non their phone", middle, 212, faint);
      go_on("Start", 300);
      return;

    case Phase::drawing:
      text(Font::body, std::string("Draw the ") + part_names[game.part], middle, 66, white);
      if (wall.empty()) text(Font::small, "Done? Doodle here\nfrom your phone", middle, 170, faint);
      else show(wall.back().sketch, false), text(Font::small, fit(Font::small, "by " + seat_name(wall.back().seat), 230), middle, 296, white);
      text(Font::note, std::to_string(game.in()) + " of " + std::to_string(game.count()) + " done", middle, 322, faint);
      return;

    case Phase::reveal:
      text(Font::note, "Creature " + std::to_string(game.showing + 1) + " of " + std::to_string(game.count()), middle, 50, faint);
      text(Font::small, fit(Font::small, std::string("The ") + part_names[game.shown - 1] + ", by " + seat_name(game.artist(game.showing, game.shown - 1)), 250), middle, 76, white);
      show(game.papers[game.showing][game.shown - 1]);
      if (game.unrolled()) go_on(game.showing + 1 < game.count() ? "Next creature" : "Vote", 304);
      return;

    case Phase::voting:
      text(Font::body, "Which is best?", middle, 130, white);
      text(Font::small, "Vote on your phones", middle, 170, faint);
      text(Font::note, std::to_string(game.votes.size()) + " voted", middle, 210, faint);
      if (!game.votes.empty()) go_on("Count the votes", 290);
      return;

    case Phase::result:
      if (game.winners.empty()) {
        text(Font::body, "Nobody voted", middle, 160, white);
      } else {
        text(Font::note, game.winners.size() > 1 ? "Level! One of the best" : "The best", middle, 50, faint);
        text(Font::small, fit(Font::small, "started by " + seat_name(game.artist(game.winners[0], 0)), 250), middle, 76, gold);
        show(game.papers[game.winners[0]][0]);
      }
      go_on("Another round", 304);
      return;

    case Phase::over:
      text(Font::body, "Final scores", middle, 70, white);
      leaderboard(90, 250, white, gold);
      go_on("Play again", 300);
      return;
  }
}
