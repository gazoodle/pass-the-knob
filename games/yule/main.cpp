// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Would I Lie to Yule? as a game for the console: what the knob, the tap and the phones do to
// the game, what the knob's screen shows, and what each phone may know. The rules are in
// game.h. tools/wasm compiles this into the pack's game.wasm.
//
// This is the prototype's board code (its firmware/yule.h, written for ESPHome) carried over
// as it was: the same choices on the knob, the same screens with every line in the same
// place, and the same state for the phones' page. What changed is what the console now does
// for every game. The codes that bring a phone in, the "pass me on" page and the screen's way
// up are the navigator's and the settings page's. Seats, tokens and nudges are the table's,
// so a phone's place at the table reaches its page from there and is left out of the state
// here. In their place the lobby has one more choice, which leaves the game for the menu.
#include <algorithm>
#include <array>
#include <cstdlib>
#include <utility>
#include <vector>
#include "game.h"
#include "knob.h"
#include "practice.h"

namespace {

using knob::Font;
using knob::Json;

yule::Game game;

// In the lobby the knob turns between these: the table, and leaving for the knob's menu. A tap
// on the table moves on to choosing a question, where the knob picks and a tap starts the round.
enum Screen { lobby, leave, screens };
int screen = lobby;
bool choosing = false;
// After a reveal the knob shows the leaderboard first. A turn or a tap moves on to the next question.
bool board = false;
// The quizmaster has been told who isn't ready, and may now start without them.
bool warned = false;

// When the question in play was dealt, and how long everyone is given to read their part
// before anyone can say they are ready, so that the bluffer isn't the one still reading. The
// engine tells every page the time left (knob::countdown()).
int64_t dealt_at = 0;
constexpr int64_t reading_ms = 8000;

// The knob's choice wherever it has one. In the question chooser it is a question, or one past the
// last for the extra entry: "Back", or "Final scores" after a reveal.
int pick = 0;

constexpr int question_count = yule::questions.size();
// Where the question chooser opens: the one after the last question played.
int next_question = 0;

// How many positions the knob has now.
int choices() {
  if (choosing || game.phase() == yule::Phase::reveal) return question_count + 1;
  switch (game.phase()) {
    case yule::Phase::lobby: return screens;
    case yule::Phase::briefing: return 2;  // Start now, or another question.
    // The speaker; then "open the vote" once the last has spoken; then "back".
    case yule::Phase::stories: return game.turn() + 1 < game.participants() ? 2 : 3;
    case yule::Phase::voting: return 3;    // The votes coming in, "reveal", or "back".
    case yule::Phase::finished: return 2;  // The scores, or a new game.
    default: return 1;
  }
}

// Questions already dealt since the game was started. The chooser steps over them, so none
// comes round twice in an evening, a new game included. When all are used they all return.
std::array<bool, question_count> dealt{};

// Moves the knob's choice off a dealt question, onwards in the direction it was turning.
// "Back" and "Final scores" sit after the questions and are never dealt, so this always stops.
void skip_dealt(int direction) {
  const int count = question_count + 1;
  while (pick < question_count && dealt[pick]) pick = ((pick + direction) % count + count) % count;
}

void deal() {
  if (!game.start(pick, knob::random() % game.count(), knob::random() % yule::lies_per_question)) return;
  dealt[pick] = true;
  dealt_at = knob::now();
  if (std::all_of(dealt.begin(), dealt.end(), [](bool done) { return done; })) dealt.fill(false);
  next_question = (pick + 1) % question_count;
  choosing = false;
}

// The quizmaster's tap moves the game on. The engine refuses whatever isn't allowed yet.
void tap() {
  static int64_t last = -700;
  const int64_t now = knob::now();
  if (now - last < 700) return;  // One tap is one step, however eagerly the screen is tapped.
  last = now;

  const yule::Phase before = game.phase();
  const bool chose = choosing, boarded = board, warn = warned;
  const int turn = game.turn();
  if (choosing) {
    // The last entry is "Back", to wherever the chooser was opened from.
    if (pick < question_count) deal(); else choosing = false;
  } else {
    switch (game.phase()) {
      case yule::Phase::lobby:
        if (screen == lobby && game.count() >= 3) choosing = true;
        else if (screen == leave) return knob::click(knob::Click::tap), knob::quit();
        break;
      case yule::Phase::briefing:
        if (pick != 0) {
          choosing = true;
        } else if (game.ready_in() < game.participants() && !warned) {
          // Not everyone has read their part. The first tap tells them so instead of starting,
          // and the quizmaster can tap again if a phone has really gone.
          warned = true;
          for (int seat = 0; seat < game.participants(); ++seat)
            if (!game.is_ready(seat)) knob::nudge(seat);
        } else {
          game.begin(knob::random());
        }
        break;
      // The reveal can't be taken by a stray tap as the knob goes round the table: it needs a
      // turn of the knob first. The vote did too, until every holder in the playtests of
      // 2026-12-14 tapped at "Turn to vote" for a minute or two; and with a second tap asked
      // for, the first was taken for one that had failed. So a tap opens it (owner, 2026-12-14).
      case yule::Phase::stories:
        if (pick == choices() - 1) game.back(); else game.next();
        break;
      case yule::Phase::voting:
        if (pick == 1) game.reveal();
        else if (pick == 2) game.back();
        break;
      case yule::Phase::reveal:
        if (board) board = false;
        else if (pick < question_count) deal(); else game.finish();
        break;
      case yule::Phase::finished:
        if (pick == 1) game.restart();
        break;
    }
  }
  // Felt only when the tap did something.
  if (game.phase() != before || choosing != chose || board != boarded || warned != warn || game.turn() != turn)
    knob::click(knob::Click::tap);
}

const char *phase_name(yule::Phase phase) {
  static const char *const names[] = {"lobby", "briefing", "stories", "voting", "reveal", "finished"};
  return names[static_cast<int>(phase)];
}

// What one phone may know. The rules' accessors decide what is private in each phase. A phone
// with no seat is seat -1. People are told by their seats, which are the table's, so a page
// draws each with the name and the face the table has for them.
std::string state(int seat) {
  const yule::Phase phase = game.phase();
  Json root;
  root.open('{').key("phase").value(phase_name(phase));
  // Who the table is waiting for: not ready in the briefing, not voted in the vote.
  if (phase == yule::Phase::briefing || phase == yule::Phase::voting) {
    root.key("waiting").open('[');
    for (int other = 0; other < game.participants(); ++other) {
      if (!(phase == yule::Phase::briefing ? game.is_ready(other) : game.has_voted(other))) root.value(other);
    }
    root.close(']');
  }
  if (phase == yule::Phase::briefing || phase == yule::Phase::stories || phase == yule::Phase::voting) {
    static const char *const roles[] = {"spectator", "truthful", "bluffer"};
    root.key("role").value(roles[static_cast<int>(game.role(seat))]);
    root.key("title").value(game.question().title);
    root.key("prompt").value(game.question().prompt);
    root.key("story").value(game.backstory(seat));  // Empty for everyone but the bluffer.
    root.key("players").value(game.participants());
  }
  // Who was dealt in, for the big screen to name, so someone with no phone knows why the
  // stories number one fewer than the table.
  if (seat < 0 && (phase == yule::Phase::briefing || phase == yule::Phase::stories)) {
    root.key("playing").open('[');
    for (int other = 0; other < game.participants(); ++other) root.value(other);
    root.close(']');
  }
  if (phase == yule::Phase::stories) {
    root.key("speaker").value(game.speaker());
    root.key("speaking").value(game.speaker() == seat);
    root.key("turn").value(game.turn());
  }
  if (phase == yule::Phase::briefing) {
    root.key("ready").value(game.is_ready(seat));
    root.key("readies").value(game.ready_in());
  }
  if (phase == yule::Phase::voting) {
    root.key("votes").value(game.votes_in());
    root.key("voted").value(game.has_voted(seat));
    root.key("suspects").open('[');
    for (int other = 0; other < game.count(); ++other) {
      if (other != seat && game.role(other) != yule::Role::spectator) root.value(other);
    }
    root.close(']');
  }
  if (phase == yule::Phase::reveal) {
    static const char *const verdicts[] = {"none", "right", "wrong", "bluffer"};
    for (int other = 0; other < game.participants(); ++other)
      if (game.verdict(other) == yule::Verdict::bluffer) root.key("culprit").value(other);
    root.key("verdict").value(verdicts[static_cast<int>(game.verdict(seat))]);
    root.key("fooled").value(game.fooled());
    root.key("players").value(game.participants());
    // The big screen names who caught the bluffer and who was fooled (owner, 2026-12-15: glory
    // and shame in the same breath). Only once the bluffer is revealed, never while voting.
    if (seat < 0) {
      for (const yule::Verdict which : {yule::Verdict::right, yule::Verdict::wrong}) {
        root.key(which == yule::Verdict::right ? "caught" : "taken_in").open('[');
        for (int other = 0; other < game.participants(); ++other)
          if (game.verdict(other) == which) root.value(other);
        root.close(']');
      }
    }
  }
  return root.close('}').text;
}

// Applies the knob, and whatever a tap or a phone has just done, to what the knob's screen
// and the phones show.
void update(int turned) {
  if (turned != 0) knob::click(knob::Click::tick);

  // A new phase, or the chooser opening or closing, puts the knob at a sensible first choice.
  static int context = -1;
  const int context_now = static_cast<int>(game.phase()) * 2 + choosing + game.turn() * 16;
  if (std::exchange(context, context_now) != context_now) {
    pick = choosing || game.phase() == yule::Phase::reveal ? next_question : 0;
    board = game.phase() == yule::Phase::reveal;
    warned = false;
    if (choosing || board) skip_dealt(1);
    if (game.phase() == yule::Phase::lobby && !choosing) screen = lobby;
  }

  if (game.ready_in() == game.participants()) warned = false;  // Nobody left to wait for.

  const bool joining = game.phase() == yule::Phase::lobby && !choosing;
  if (board) {
    if (turned != 0) board = false;  // The first click only leaves the leaderboard.
  } else {
    const int count = choices();
    int &position = joining ? screen : pick;
    position = ((position + turned) % count + count) % count;
    if (choosing || game.phase() == yule::Phase::reveal) skip_dealt(turned < 0 ? -1 : 1);
  }

  // The engine keeps the scores, for its leaderboard on every page and the evening's medals.
  // The leaderboard on the dial stays Yule's own.
  static yule::Phase scored = yule::Phase::lobby;
  const yule::Phase phase = game.phase();
  if (std::exchange(scored, phase) != phase && (phase == yule::Phase::reveal || phase == yule::Phase::finished)) {
    for (int seat = 0; seat < game.count(); ++seat) knob::score(seat, game.score(seat));
    if (phase == yule::Phase::finished) knob::finished(); else knob::scored();
  }

  // The screen is drawn again only when it has something new to show.
  static knob::Shown shown;
  shown(board, warned, game.phase(), pick, screen, choosing, game.count(), game.votes_in(), game.ready_in(), game.stuck_in(), game.turn());

  // Every seat is told what it may know, and the phones with no seat. The table passes on
  // only what has changed.
  for (int seat = -1; seat < game.count(); ++seat) knob::tell(seat, state(seat));

  // The game is the quizmaster's to move on, from the dial, as it was in the prototype, so it
  // waits for no go-ahead. A marshal may step it back where the quizmaster may (knob.h).
  knob::go_ahead("", false, phase == yule::Phase::stories || phase == yule::Phase::voting);
  const bool reading = phase == yule::Phase::briefing;
  knob::countdown(reading ? dealt_at : 0, reading ? dealt_at + reading_ms : 0);

  // The practice round (games/sdk/practice.h) is one question: it is over when the game
  // moves on from its reveal. Until then the knob says what each step is.
  static bool revealed = false;
  if (!knob::practising()) return;
  if (phase == yule::Phase::reveal) revealed = true;
  else if (revealed) return knob::practised();
  switch (phase) {
    case yule::Phase::lobby: return knob::coach("Whoever holds the knob is the quizmaster. Twist to choose a question and tap to deal it. This practice is one question.", "twist");
    case yule::Phase::briefing: return knob::coach("Look at your phone. In secret, it tells you to tell a true story of your own, or gives you one to make up. One of you is the bluffer.");
    case yule::Phase::stories: {
      // A practice is played in the open, so the table is told who has the made-up story.
      std::string bluffer;
      for (int seat = 0; seat < game.participants(); ++seat)
        if (game.role(seat) == yule::Role::bluffer) bluffer = knob::seat_name(seat);
      return knob::coach("This once: " + bluffer + " is the bluffer. Everyone tells their story in turn, and the quizmaster taps for the next.");
    }
    case yule::Phase::voting: return knob::coach("Now vote on your phone for who you think was bluffing. The quizmaster taps when the votes are in.");
    case yule::Phase::reveal: return knob::coach("The bluffer is shown, and who was fooled. In a game, the quizmaster twists on to the next question.");
    default: return;
  }
}

// The prototype placed a line by its top, and the engine's text is placed by its baseline.
void print(int top, Font font, knob::Colour colour, std::string_view text) {
  knob::text(font, text, 180, top + knob::font_ascent(font), colour);
}

// The screen is round, so lines are short and centred. Wraps on spaces, by character count.
int wrapped(int y, Font font, std::string text, size_t width, int line_height, knob::Colour colour = knob::white) {
  while (!text.empty()) {
    size_t cut = text.size();
    if (cut > width) {
      cut = text.rfind(' ', width);
      if (cut == std::string::npos) cut = width;
    }
    print(y, font, colour, text.substr(0, cut));
    text.erase(0, text.find_first_not_of(' ', cut));
    y += line_height;
  }
  return y;
}

std::string of(int count, int total, const char *what) { return std::to_string(count) + " of " + std::to_string(total) + what; }

}  // namespace

KNOB_EXPORT(start) void start() {
  // Whoever is at the table already is in the game.
  for (const std::string &name : knob::table()) game.join(name);
  update(0);
}

KNOB_EXPORT(turned) void turned(int detents) { update(detents); }

KNOB_EXPORT(touched) void touched(int gesture, int, int, int, int) {
  if (!knob::is_tap(gesture)) return;
  tap();
  update(0);
}

// The marshal steps the game back, as the quizmaster's "Back" does: a speaker, or from the
// vote to the last speaker, or from the first speaker to the briefing.
KNOB_EXPORT(back) int back() {
  if (!game.back()) return 0;
  pick = 0;
  update(0);
  return 1;
}

// A new seat joins the game, unless the game is over, when the rules take nobody.
KNOB_EXPORT(seated) int seated(int seat) {
  const bool joined = game.join(knob::seat_name(seat)) == seat;
  update(0);
  return joined;
}

// What a phone's page sends: "ready", "stuck", or "vote" and the seat voted for.
KNOB_EXPORT(said) void said(int seat, int size) {
  const std::string_view words = knob::message(size);
  if (words == "ready") game.ready(seat);
  else if (words == "stuck") game.stuck(seat);
  else if (words.substr(0, 5) == "vote ") game.vote(seat, std::atoi(std::string(words.substr(5)).c_str()));
  update(0);
}

KNOB_EXPORT(draw) void draw() {
  const Font big = Font::large, small = Font::plain;
  const knob::Colour white = knob::white, gold = knob::rgb(255, 200, 80), dim = knob::rgb(150, 150, 150), red = knob::rgb(255, 120, 100);
  const auto title = [&](std::string_view text) { print(40, small, gold, text); };
  const auto hint = [&](std::string_view text) { print(300, small, gold, text); };
  knob::fill(knob::black);

  // The table's scores, best first. ponytail: the round screen fits `rows`; every phone shows them all.
  const auto scores = [&](int y, size_t rows) {
    std::vector<int> seats(game.count());
    for (int seat = 0; seat < game.count(); ++seat) seats[seat] = seat;
    std::stable_sort(seats.begin(), seats.end(), [](int a, int b) { return game.score(a) > game.score(b); });
    for (size_t row = 0; row < seats.size() && row < rows; ++row)
      print(y + 30 * row, small, white, game.name(seats[row]) + "  " + std::to_string(game.score(seats[row])));
  };

  if (board && game.phase() == yule::Phase::reveal) {
    print(28, small, gold, "The bluffer was");
    const int y = wrapped(54, big, game.culprit(), 18, 38);
    scores(y + 8, (300 - y - 8) / 30);
    hint("Twist for the next");
    return;
  }

  if (choosing || game.phase() == yule::Phase::reveal) {
    const bool question = pick < question_count;
    int y = 104;
    if (choosing) {
      title("Choose a question");
    } else {
      print(28, small, gold, "The bluffer was");
      wrapped(54, big, game.culprit(), 18, 38);
      y = 138;
    }
    // One line above the choice. Two were drawn here once, on top of each other.
    if (question) {
      const int left = static_cast<int>(std::count(dealt.begin(), dealt.end(), false));
      print(y - 26, small, dim, (choosing ? "" : "Next: ") + of(pick + 1, question_count, "   ") + std::to_string(left) + " left");
    } else if (!choosing) {
      print(y - 26, small, dim, "Or finish:");
    }
    y = wrapped(y, big, question ? yule::questions[pick].title : choosing ? "Back" : "Final scores", 18, 38);
    // What the question asks, so the quizmaster knows what they are about to deal.
    if (question) wrapped(y + 4, small, yule::questions[pick].prompt, 26, 24, dim);
    hint(question ? "Tap to deal it" : "Tap to choose this");
    return;
  }

  switch (game.phase()) {
    case yule::Phase::lobby:
      if (screen == leave) {
        title("Other games");
        wrapped(120, big, "Back to the knob's menu", 18, 38);
        hint("Tap to leave");
        break;
      }
      {
        print(30, small, gold, "Would I Lie to Yule?");
        print(62, big, white, std::to_string(game.count()) + " at the table");
        std::string names;
        for (int seat = 0; seat < game.count(); ++seat) names += (seat ? ", " : "") + game.name(seat);
        // ponytail: six lines of names fit. A long table runs off the bottom, behind the hint.
        wrapped(112, small, names, 26, 26);
        hint(game.count() < 3 ? "Needs three players" : "Tap to choose a question");
      }
      break;
    case yule::Phase::briefing:
      title(game.question().title);
      print(90, big, white, of(game.ready_in(), game.participants(), " ready"));
      if (game.stuck_in() > 0) print(140, small, red, std::to_string(game.stuck_in()) + " with no story for this");
      if (warned && pick == 0) {
        std::string slow;
        for (int seat = 0; seat < game.participants(); ++seat)
          if (!game.is_ready(seat)) slow += (slow.empty() ? "" : ", ") + game.name(seat);
        // ponytail: three lines of names fit above the hint. A longer list runs under it.
        wrapped(180, small, "Nudged: " + slow, 26, 26, red);
        hint("Tap again to start anyway");
        break;
      }
      print(200, big, gold, pick == 0 ? "Start the round" : "Another question");
      hint(game.ready_in() == game.participants() ? "Everyone is ready: tap" : "Twist to choose, then tap");
      break;
    case yule::Phase::stories:
      title(game.question().title);
      print(80, small, dim, "Speaker " + of(game.turn() + 1, game.participants(), ""));
      if (pick == choices() - 1) {
        print(150, big, gold, "Go back");
        wrapped(200, small, game.turn() > 0 ? "To the speaker before" : "To the briefing", 26, 24, dim);
        hint("Tap to go back");
      } else if (pick == 1) {
        print(150, big, gold, "Open the vote");
        hint("Tap to open it");
      } else {
        wrapped(120, big, game.name(game.speaker()), 18, 38);
        wrapped(210, small, game.question().prompt, 28, 24);
        hint(game.turn() + 1 < game.participants() ? "Tap: next. Twist: back" : "Last one. Tap to vote");
      }
      break;
    case yule::Phase::voting:
      title("Who is bluffing?");
      print(110, big, white, of(game.votes_in(), game.participants(), " votes"));
      if (pick == 0) {
        hint(game.votes_in() == game.participants() ? "All in. Twist to reveal" : "Twist to reveal or go back");
      } else {
        print(190, big, gold, pick == 1 ? "Reveal the bluffer" : "Back to the stories");
        hint("Tap to choose this");
      }
      break;
    case yule::Phase::finished:
      if (pick == 1) {
        title("New game?");
        wrapped(120, big, "Same table, scores back to nothing", 18, 38);
        hint("Tap to start again");
        break;
      }
      print(30, small, gold, "Final scores");
      scores(65, 8);
      print(314, small, dim, "Twist for a new game");
      break;
    case yule::Phase::reveal: break;  // Drawn above, with the chooser.
  }
}
