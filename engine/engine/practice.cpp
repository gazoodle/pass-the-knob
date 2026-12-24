// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The engine's part in a practice round (practice.h, which says what one is): asking for it,
// what the knob says of each step, the game's clock meanwhile, and what comes after.
#include "../engine.h"

namespace engine {

void Engine::tell_practice() {
  table_.everyone(practice_.json());
  stale_ = true;
}

void Engine::begin() {
  const Practice::Next next = std::exchange(practice_next_, Practice::Next::ask);
  if (!loaded_->practises() || !board_.offers_practice() || next == Practice::Next::real) return loaded_->start(*this);
  if (next == Practice::Next::again) return practise();

  // The question starts on Yes the first time a game is played on this knob, and on No after.
  practice_.stage = Practice::Stage::asking;
  practice_.choice = !Practice::had(board_, playing_.name);
  board_.log("Asking whether " + playing_.title + " is to be practised first");
  tell_practice();
}

void Engine::practise() {
  board_.log(playing_.title + " is being practised, so nothing in it counts");
  Practice::have(board_, playing_.name);
  practice_ = {};
  practice_.stage = Practice::Stage::on;
  practice_.clock.start(board_.now());
  if (paused_) practice_.clock.hold(board_.now());
  tell_practice();
  loaded_->practise();
  loaded_->start(*this);
}

// The game's countdown is said on the board's clock. In a practice its own goes at half
// speed while the countdown runs. There is none while the knob is saying something, or
// while the menu is over the game.
void Engine::time_practice() {
  if (practice_.clock.frozen()) return count(0, 0, false);
  const bool timed = practice_.ends > practice_.begins, slow = timed && practice_.on();
  practice_.clock.slow(board_.now(), slow ? practice_.begins : 0, slow ? practice_.ends : 0);
  count(timed ? practice_.clock.real(practice_.begins) : 0, timed ? practice_.clock.real(practice_.ends) : 0, practice_.ready);
  arm();
}

// Everything pauses under the menu (docs/style/knob.md, "Hold"; owner, 2026-12-23): the
// game's clock stands still, with its countdown and whatever it has asked to be woken for,
// and every page says so over the play. Why here: the clock is the one a practice stops.
void Engine::pause(bool paused) {
  if (!loaded_ || paused == paused_) return;
  paused_ = paused;
  board_.log(paused ? playing_.title + " is paused while the menu is open" : playing_.title + " carries on");
  if (paused) practice_.clock.hold(board_.now());
  else practice_.clock.release(board_.now());
  time_practice();
  table_.everyone(paused ? "{\"paused\":true}" : "{\"paused\":false}");
  arm();
}

void Engine::coach(std::string_view said, std::string_view film) {
  if (practice_.stage != Practice::Stage::on || said.empty() || said == practice_.coach || practice_.coached.count(said)) return;
  // A game arrives over the air, so what it asks the dial and the phones to show is checked.
  if (said.size() > Practice::longest_coach || !words::utf8(said)) return board_.log("The knob can't say what a step of the practice is: the words are too long, or are not words");

  board_.log("The knob says: " + std::string(said));
  practice_.coach = said;
  practice_.clock.freeze(board_.now());
  time_practice();
  waiting_ = nudged_ = false;
  table_.go_ahead("", false, false);

  // One of the console's help films goes before the words, if the card has it.
  practice_.film_from = Board::never;
  const bool known = film == "hold" || film == "twist" || film == "tap" || film == "swipe" || film == "pass" || film == "palm";
  if (known && practice_.film != film) practice_.film = film, coach_film_ = ReadyFilm(("help-" + practice_.film + ".bin").c_str(), "practice");
  if (known && coach_film_.ms(board_, card_)) practice_.film_from = board_.now();
  tell_practice();
  arm();
}

void Engine::got_it() {
  board_.click(Click::tap);
  practice_.coached.insert(std::exchange(practice_.coach, {}));
  practice_.film_from = Board::never;
  practice_.clock.thaw(board_.now());
  time_practice();
  table_.go_ahead(practice_.what, practice_.everyone, practice_.back);
  tell_practice();
  arm();
}

void Engine::practised() {
  if (practice_.stage != Practice::Stage::on) return;
  board_.log(playing_.title + "'s practice is over");
  practice_.stage = Practice::Stage::over;
  practice_.choice = Practice::real;
  practice_.coach.clear();
  practice_.film_from = Board::never;
  practice_.clock.freeze(board_.now());
  time_practice();
  table_.go_ahead("", false, false);
  passing_ = Table::nobody;
  tell_practice();
}

// An answer to whichever of the practice's questions is up, from the knob or the marshal's phone.
void Engine::practice_answer(std::string_view answer) {
  const Practice::Stage stage = practice_.stage;
  if (stage == Practice::Stage::asking && (answer == "yes" || answer == "no")) {
    board_.click(Click::tap);
    if (answer == "yes") return practise();
    practice_ = {};
    if (paused_) practice_.clock.hold(board_.now());
    tell_practice();
    board_.log(playing_.title + " is played for real, with no practice");
    return loaded_->start(*this);
  }
  if (stage == Practice::Stage::on && answer == "got" && !practice_.coach.empty()) return got_it();
  if (stage != Practice::Stage::over) return;
  board_.click(Click::tap);
  if (answer == "leave") return quit("");
  if (answer != "real" && answer != "again") return;
  practice_next_ = answer == "real" ? Practice::Next::real : Practice::Next::again;
  next_ = playing_, leaving_ = true;
}

void Engine::practice_turned(int detents) {
  board_.click(Click::tick);
  if (practice_.stage == Practice::Stage::asking) practice_.choice = detents > 0;
  else if (practice_.stage == Practice::Stage::over) practice_.choice = std::clamp(practice_.choice + (detents > 0 ? 1 : -1), 0, 2);
  else return;
  tell_practice();
}

void Engine::practice_touched(const Touch &touch) {
  // A hold asks whether to stop the game, as one that a game has no use for does.
  if (touch.gesture == Gesture::hold) {
    return open_menu();
  }
  if (touch.gesture != Gesture::tap && touch.gesture != Gesture::double_tap) return;
  // A tap on the film goes to the words, and a tap on the words is "Got it".
  if (practice_.film_from != Board::never) return practice_.film_from = Board::never, stale_ = true, arm();
  static constexpr const char *const next[] = {"real", "again", "leave"};
  // An answer is a chip, a tap on one takes that one, and a tap on none takes nothing.
  if (practice_.stage == Practice::Stage::asking || practice_.stage == Practice::Stage::over) {
    const int on = practice_.stage == Practice::Stage::asking ? choice_wheel.all_at(touch.down.y, 2) : practice::over_wheel.all_at(touch.down.y, 3);
    if (on < 0) return board_.click(Click::buzz);
    practice_.choice = on;
  }
  practice_answer(practice_.stage == Practice::Stage::asking ? (practice_.choice ? "yes" : "no") : practice_.stage == Practice::Stage::over ? next[practice_.choice] : "got");
}

}  // namespace engine
