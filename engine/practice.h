// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The practice round (owner, 2026-12-22, after someone who played alone asked for "an open
// or example round so that everyone could become familiar with how to play"): a round of a
// game played in the open, where the knob says what each step is and waits to be told it
// was read, and nothing that happens counts.
//
// It is the engine's, so that every game's is the same, and a game says only what to say.
// A game that has one exports practise() (games/sdk/practice.h). The engine asks "Practice
// round first?" before such a game starts, and tells it so if the answer is yes. A game
// with no practise() is never asked about and plays as it always did, and an engine before
// this one never calls it, so a pack and a firmware of different ages still play together.
//
// While a game practises:
//   - Its scores are shown and give no medals, and no record is kept of it (records.h).
//   - Nothing it saves is written, so a deck doesn't move on and a question isn't used up.
//   - What it says with Console::coach() is put on the dial and on every page until a tap
//     on the knob, or the marshal's phone, says "Got it". Until then the game's clock stands
//     still, so no timer starts while people are reading, and the knob reaches no game.
//     Each thing is said once in a practice, however often the game says it.
//   - Its clock runs at half speed while a countdown of its own runs, so everything timed
//     lasts twice as long. Why the clock and not the countdown's length: a game works out
//     what happens from its own clock, and a countdown that disagreed with it would end
//     twice (PracticeClock).
//   - The dial says "Practice" at the top of every screen.
// When the game says Console::practised(), the engine asks what next: play for real, the
// practice again, or leave.
//
// What a page is told, as its own message, and a page as it loads:
//   {"practice": null}                               None.
//   {"practice": {"stage": "ask", "yes": true}}      The question, and which answer a tap gives.
//   {"practice": {"stage": "on", "coach": "..."}}    Practising, with what is being said, if anything.
//   {"practice": {"stage": "over", "choice": 0}}     What next: 0 for real, 1 again, 2 leave.
// And what the marshal's phone says (table.h): practice yes, no, got, real, again, leave.
#pragma once
#include <algorithm>
#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <vector>
#include "board.h"
#include "canvas.h"
#include "font.h"
#include "quoted.h"
#include "scores.h"
#include "stopping.h"

namespace engine {

// The clock a game is told. It is the board's until start(), or until the menu's first
// pause (hold()). After that it stands still while frozen or held, and in a practice it
// goes at half speed between two of its own times, a countdown's. Times are milliseconds, the game's or the board's, and never is Board::never.
class PracticeClock {
 public:
  void start(uint64_t real) { on_ = true, frozen_ = held_ = false, base_real_ = base_game_ = real, slow_from_ = slow_to_ = 0; }
  void stop() { on_ = false; }
  bool frozen() const { return on_ && (frozen_ || held_); }

  // The game's time at this time of the board's.
  uint64_t game(uint64_t real) const {
    if (!on_) return real;
    if (frozen_ || held_ || real <= base_real_) return base_game_;
    const uint64_t run = real - base_real_;
    if (slow_to_ <= base_game_ || slow_to_ <= slow_from_) return base_game_ + run;
    const uint64_t from = std::max(base_game_, slow_from_), before = from - base_game_, slow = (slow_to_ - from) * 2;
    if (run <= before) return base_game_ + run;
    if (run - before <= slow) return from + (run - before) / 2;
    return slow_to_ + (run - before - slow);
  }

  // When on the board's clock the game's reaches this time: never, while it stands still.
  uint64_t real(uint64_t game) const {
    if (!on_ || game == Board::never) return game;
    if (frozen_ || held_) return Board::never;
    if (game <= base_game_) return base_real_;
    if (slow_to_ <= base_game_ || slow_to_ <= slow_from_) return base_real_ + (game - base_game_);
    const uint64_t from = std::max(base_game_, slow_from_), before = from - base_game_;
    if (game <= from) return base_real_ + (game - base_game_);
    if (game <= slow_to_) return base_real_ + before + (game - from) * 2;
    return base_real_ + before + (slow_to_ - from) * 2 + (game - slow_to_);
  }

  void freeze(uint64_t real) { rebase(real), frozen_ = true; }
  void thaw(uint64_t real) { base_real_ = real, frozen_ = false; }
  // The menu's pause (Engine::pause()), which a freeze neither makes nor ends: the clock
  // goes on only when it is neither frozen nor held.
  void hold(uint64_t real) {
    if (!on_) start(real);
    if (!frozen_) rebase(real);
    held_ = true;
  }
  void release(uint64_t real) {
    if (!frozen_) base_real_ = real;
    held_ = false;
  }
  // Between these two of the game's times it goes at half speed. Two the same is no such time.
  void slow(uint64_t real, uint64_t from, uint64_t to) {
    if (!frozen_) rebase(real);
    slow_from_ = from, slow_to_ = to;
  }

 private:
  void rebase(uint64_t real) { base_game_ = game(real), base_real_ = real; }

  bool on_ = false, frozen_ = false, held_ = false;
  uint64_t base_real_ = 0, base_game_ = 0;  // The game's time was this at this time of the board's.
  uint64_t slow_from_ = 0, slow_to_ = 0;
};

struct Practice {
  enum class Stage { off, asking, on, over };
  // How the game that starts next is to start: asked about, or as the answer to "what next".
  enum class Next { ask, real, again };
  static constexpr int real = 0, again = 1, leave = 2;  // The answers to "what next", in order.
  static constexpr size_t longest_coach = 160;           // In bytes: what the dial has room for.
  static constexpr char kept_path[] = "state/console/practised";  // The games that have had one, a line each.

  Stage stage = Stage::off;
  int choice = 0;           // Asking: 1 for yes. Over: one of the three above.
  std::string coach;        // What the knob is saying now, until "Got it". Empty for nothing.
  std::string film;         // The help film that goes with it, as console.pack names it, if any.
  uint64_t film_from = Board::never;  // When that began to play, while it does.
  std::set<std::string, std::less<>> coached;  // What has been said in this practice.
  // What the game last asked for, in its own time, which is put back after "Got it": its
  // go-ahead and its countdown.
  std::string what;
  bool everyone = false, back = false;
  uint64_t begins = 0, ends = 0;
  bool ready = false;
  PracticeClock clock;

  bool on() const { return stage == Stage::on || stage == Stage::over; }
  // Whether one of the practice's own screens is up, which takes the knob from the game.
  bool screen() const { return stage == Stage::asking || stage == Stage::over || !coach.empty(); }

  std::string json() const {
    if (stage == Stage::off) return "{\"practice\":null}";
    if (stage == Stage::asking) return std::string("{\"practice\":{\"stage\":\"ask\",\"yes\":") + (choice ? "true" : "false") + "}}";
    if (stage == Stage::over) return "{\"practice\":{\"stage\":\"over\",\"choice\":" + std::to_string(choice) + "}}";
    return "{\"practice\":{\"stage\":\"on\"" + (coach.empty() ? "" : ",\"coach\":" + engine::quoted(coach)) + "}}";
  }

  // Whether this game has had a practice on this knob, which is when the question starts on No.
  static bool had(Board &board, std::string_view game) {
    std::vector<uint8_t> bytes;
    board.read(kept_path, 0, 4096, bytes);
    return ("\n" + std::string(bytes.begin(), bytes.end())).find("\n" + std::string(game) + "\n") != std::string::npos;
  }
  static void have(Board &board, std::string_view game) {
    if (had(board, game)) return;
    std::vector<uint8_t> bytes;
    board.read(kept_path, 0, 4096, bytes);
    if (!board.write(kept_path, std::string(bytes.begin(), bytes.end()) + std::string(game) + "\n")) board.log("That the game was practised couldn't be kept on the card, so the knob will offer it first again");
  }
};

namespace practice {

inline constexpr int middle = screen_size / 2;
inline const Colour ground = rgb(10, 22, 58), dim = rgb(120, 132, 176);  // The navigator's blue, as the engine's other screens are.

// Words broken into lines no wider than `room`.
inline std::string wrapped(const Font &font, std::string_view words, int room) {
  std::string lines, line;
  for (size_t at = 0; at < words.size();) {
    const size_t end = std::min(words.find(' ', at), words.size());
    const std::string word(words.substr(at, end - at));
    at = end + 1;
    if (word.empty()) continue;
    if (!line.empty() && Canvas::width(font, line + " " + word) > room) lines += line + "\n", line.clear();
    line += (line.empty() ? "" : " ") + word;
  }
  return lines + line;
}

// What comes after a practice round: three answers as chips, all on the screen (wheel.h).
constexpr Wheel over_wheel{168, 52, 300, false, rgb(10, 22, 58)};

// "Practice" at the top of a game's screen, on a plate so that it reads over anything.
inline void draw_tag(Canvas &canvas) {
  const int wide = Canvas::width(note_font, "Practice") + 24, left = middle - wide / 2, top = 6, tall = 22;
  canvas.rect(left + tall / 2, top, wide - tall, tall, ground);
  canvas.disc({left + tall / 2, top + tall / 2}, tall / 2, ground);
  canvas.disc({left + wide - tall / 2 - 1, top + tall / 2}, tall / 2, ground);
  canvas.text(note_font, "Practice", middle, top + 17, leaderboard::gold);
}

inline void draw_asking(Canvas &canvas, bool yes) { draw_choice(canvas, "Practice round first?", "No, play for real", "Yes, show us how", yes); }

// What the knob says of a step, in the largest of two fonts that it fits the glass in.
inline void draw_coach(Canvas &canvas, std::string_view words) {
  canvas.fill(ground);
  canvas.text(small_font, "Practice", middle, 50, leaderboard::gold);
  const Font *font = &plain_font;
  std::string lines = wrapped(*font, words, 290);
  if (std::count(lines.begin(), lines.end(), '\n') >= 6) font = &note_font, lines = wrapped(*font, words, 290);
  const int count = 1 + static_cast<int>(std::count(lines.begin(), lines.end(), '\n'));
  canvas.text(*font, lines, middle, 172 - count * font->line() / 2 + font->ascent, white);
  Chip{middle, 312, 20, 284, 0, leaderboard::gold}.draw(canvas, "Got it");
}

inline void draw_over(Canvas &canvas, int choice) {
  canvas.fill(ground);
  canvas.text(body_font, "That was\nthe practice", middle, 70, white);
  over_wheel.all(canvas, {"Play for real", "Practise again", "Leave"}, choice, leaderboard::gold);
}

}  // namespace practice

}  // namespace engine
