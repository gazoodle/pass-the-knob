// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The engine's longer workings (engine.h, which says what each does): a touch and the clock,
// the table's news, go-aheads, settling after a game and changing to another.
#include "../engine.h"

namespace engine {

bool Engine::steam_allowed() {
  return !loaded_ && !leaving_ && next_.name.empty() && !stopping_ && !low_shown() && !returned_ && !asked() &&
         codes_ == Codes::none && !waiting_ && !nudged_ && passing_ == Table::nobody &&
         !table_.awaited() && navigator_.allows_steam() && board_.steam_available();
}

bool Engine::steam_turn(int detents) {
  if (board_.steaming()) {
    board_.wipe(detents);
    return true;
  }
  if (combination_ < 0) return false;
  while (detents) {
    const int direction = combination_ >= 3 && combination_ < 6 ? -1 : 1;
    if (combination_ >= 9 || (detents > 0) != (direction > 0)) {
      combination_ = 10;
      break;
    }
    detents -= direction;
    if (++combination_ % 3 == 0) board_.click(Click::tick);
  }
  return true;
}

bool Engine::steam_touch(const Touch &touch) {
  if (board_.steaming()) {
    if (touch.gesture == Gesture::long_hold) board_.stop_steam();
    return true;
  }
  if (touch.gesture == Gesture::hold && steam_allowed()) {
    if (navigator_.emit_at(touch.down)) return combination_ = emit_held, true;
    const int x = touch.down.x - screen_size/2, y = touch.down.y - screen_size/2;
    if (x*x + y*y <= 48*48) return combination_ = 0, true;
  }
  if (combination_ < 0) return false;
  if (touch.gesture == Gesture::released || touch.gesture == Gesture::hold_drag) {
    const int steps = std::exchange(combination_, -1);
    if (!steam_allowed()) return true;
    if (steps == 9 && touch.gesture == Gesture::released) board_.start_steam(*frame_);
    else if (steps == emit_held && touch.gesture == Gesture::released &&
             navigator_.emit_at(touch.down) && board_.start_emit(*frame_)) return true;
    else if (!steps || steps == emit_held) {
      // A plain centre hold opens the menu, as a hold anywhere else does.
      open_menu();
      settle();
    }
  }
  return true;
}

void Engine::touched(const Touch &touch) {
  // A finger going down starts the ring of a hold (stopping.h), and is told to nobody.
  if (touch.gesture == Gesture::pressed) return pressed();
  const bool hold = touch.gesture == Gesture::hold || touch.gesture == Gesture::long_hold;
  if (hold && hold_off_) return;  // A twist took this finger's hold away.
  if (touch.gesture == Gesture::released) hold_off_ = false;
  if (press_at_ != Board::never) {
    if (hold_ring() > 0) stale_ = true;
    // A game that keeps a hold for itself is left with the long hold, and the ring starts
    // again for that. Anything else the finger did was not a hold, and the ring goes.
    if (touch.gesture == Gesture::hold && loaded_) press_at_ = board_.now() - hold_dwell_ms, press_until_ = board_.now() + Gestures::long_hold_ms - Gestures::hold_ms;
    else press_at_ = Board::never;
  }
  if (steam_touch(touch)) return;
  const bool tap = touch.gesture == Gesture::tap || touch.gesture == Gesture::double_tap;
  // A finger that lets go, or is dragged off, before a passed knob's ring has filled has not
  // taken it (passing.h). No game is told of a finger letting go. One still held after
  // taking the knob is not a long hold, which would ask whether to stop the game.
  if ((touch.gesture == Gesture::released || touch.gesture == Gesture::hold_drag) && take_at_ != Board::never) take_at_ = Board::never, stale_ = true, arm();
  if (touch.gesture == Gesture::released) return took_ = held_open_ = false, settle();
  // The hold that asked whether to stop the game is not, a moment later, a long hold that answers.
  if (touch.gesture == Gesture::long_hold && std::exchange(held_open_, false)) return;
  if (touch.gesture == Gesture::long_hold && std::exchange(took_, false)) return;
  if (touch.gesture != Gesture::moving) took_ = false;
  if (touch.gesture != Gesture::moving && touch.gesture != Gesture::long_hold) held_open_ = false;  // Only the very next long hold is that finger's.
  // Stopping the game comes before everything (stopping.h): a long hold asks, on any screen
  // of a game from the card, and then only a tap on "Abandon it" stops it. No game is
  // told a long hold.
  if (stopping_ || touch.gesture == Gesture::long_hold) {
    if (touch.gesture == Gesture::moving) return;
    if (stopping_) menu_touched(touch, tap);
    else if (loaded_) open_menu();
    return settle();
  }
  // The battery's warning goes with a tap, and the question of a table that came back is
  // answered with one (stopping.h). Nothing else does anything to either.
  if (low_shown() || returned_) {
    if (!tap) return;
    // The question's answers are chips, and a tap on neither answers nothing.
    const int on = low_shown() ? 0 : choice_wheel.all_at(touch.down.y, 2);
    if (on < 0) return board_.click(Click::buzz);
    board_.click(Click::tap);
    stale_ = true;
    if (low_shown()) {
      low_ = false;
    } else if (returned_ = clear_ = false; on == 1) {
      board_.log("The table that came back was cleared on the knob");
      table_.empty();
      scores_.forget_evening();
      navigator_.table_changed();
    }
    return settle();
  }
  // The engine's own screens come first. A drag's movements are not an answer: the swipe
  // that ends it is.
  if (asked() || codes_ != Codes::none || waiting_ || nudged_) {
    if (touch.gesture == Gesture::moving) return;
    if (asked()) answer(tap);
    else if (nudged_) nudged_ = false, stale_ = true;
    else if (codes_ != Codes::none && tap) codes_ = Codes::none, stale_ = true, board_.click(Click::tap);
    else if (waiting_ && tap) give_go(true);
    else if (waiting_) wait_on();
    return settle();
  }
  // A break is a safe time to show the same codes the marshal can request.
  if (touch.gesture == Gesture::hold && loaded_ && table_.paused() && table_.awaited() && passing_ == Table::nobody) {
    codes_ = Codes::first;
    board_.click(Click::tap);
    stale_ = true;
    return settle();
  }
  // The practice's own screens take the knob from the game (practice.h).
  if (practice_.screen()) return practice_touched(touch), settle();
  // A tap while the game waits for a go-ahead is the knob giving it, if no marshal is there
  // to, and is nothing if one is. The game hears of neither.
  if (tap && table_.awaited() && passing_ == Table::nobody) {
    if (table_.marshalled()) board_.click(Click::tick), board_.log("The knob was tapped, and the go-ahead is the marshal's to give");
    else give_go(true);
    return settle();
  }
  // While the knob is changing hands it is locked: nothing reaches the game, and only a
  // hold does anything, which starts the ring that takes it (passing.h, woke()).
  if (passing_ == Table::nobody) {
    // A swipe to the right undoes what was just chosen, where the game can (back.h).
    if (touch.gesture == Gesture::east && loaded_ && loaded_->undoable()) {
      loaded_->undo();
      board_.click(Click::tap);
      board_.log("A swipe to the right took the game back a choice");
      stale_ = true;
      return settle();
    }
    // On the knob's own pages every hold opens the menu (engine/menu.cpp). The navigator is
    // told of it too, because a hold part way through a factory reset must cancel it.
    if (touch.gesture == Gesture::hold && !loaded_) return open_menu(), game().touched(touch), settle();
    stirred_ = false;
    game().touched(touch);
    // A hold that a game from the card had no use for asks whether to stop it (owner,
    // 2026-12-22: "hold needs to work everywhere", and nobody knew of the long hold). A game
    // that leaves on a hold, or pauses on one, has done so by now.
    if (touch.gesture == Gesture::hold && loaded_ && !stirred_) open_menu();
  } else if (touch.gesture != Gesture::hold) {
    if (touch.gesture == Gesture::tap || touch.gesture == Gesture::double_tap || (touch.gesture >= Gesture::north && touch.gesture <= Gesture::west)) show_how_to_take();
  } else if (take_at_ == Board::never) {
    help_from_ = Board::never;
    take_at_ = board_.now() + take_ms;
    board_.click(Click::tick);
    stale_ = true;
    arm();
  }
  settle();
}

bool Engine::start(const Choice &game) {
  const std::string path = Card::pack_path(game.name);
  std::vector<uint8_t> module;
  std::string detail;  // More for the log than the knob's screen has room for.
  const Pack::File *file = card_.open(path, pack_) ? pack_.find("game.wasm") : nullptr;
  if (!file || !board_.read(path, file->offset, file->size, module) || module.size() != file->size) {
    fault_ = "its pack has no game in it";
  } else {
    fault_.clear();
    const auto sum = [](const std::vector<uint8_t> &bytes) { return static_cast<unsigned>(faces::sum({reinterpret_cast<const char *>(bytes.data()), bytes.size()})); };
    unsigned size = module.size(), summed = sum(module);
    loaded_ = load_game(std::move(module), fault_);
    // A module that won't load is read from the card and tried again, twice at most (owner,
    // 2026-12-24). It was built for the runtime refusing a module whose bytes were right,
    // which was the runtime's memory and is mended there (runtime_memory.h). It stays for a
    // card that reads wrongly once. Each refusal is logged with the sum of the bytes refused
    // and of those read next, which says whether the card gave the same bytes twice: on
    // 2026-12-16 a game was refused twice and started at the third tap, with nothing to say
    // whether the card or the memory was at fault.
    for (int tries = 0; !loaded_ && tries < 2; ++tries) {
      std::vector<uint8_t> again;
      if (!board_.read(path, file->offset, file->size, again)) break;
      const unsigned again_size = again.size(), again_summed = sum(again);
      char sums[112];
      std::snprintf(sums, sizeof sums, ". Its %u bytes summed to %08x, and read again %u summed to %08x", size, summed, again_size, again_summed);
      detail = sums;
      size = again_size, summed = again_summed;

      const std::string refusal = fault_;
      loaded_ = load_game(std::move(again), fault_);
      if (!loaded_) continue;
      board_.fault(game.title + " was refused and then loaded when it was tried again: " + refusal + detail);
      fault_.clear();
    }
  }
  if (!loaded_) {
    board_.fault(game.title + " couldn't be started: " + fault_ + detail);
    return false;
  }

  playing_ = game;
  board_.log(game.title + " is starting");
  table_.page(game.name);
  board_.serve(path);
  begin();
  return true;
}

void Engine::table_heard(int marshal, int asking) {
  const int unseated = table_.take_unseated();
  if (unseated != Table::nobody) scores_.unseated(unseated);
  const int renamed = table_.take_renamed();
  if (renamed != Table::nobody) scores_.renamed(renamed, table_.name(renamed));
  if (table_.take_go() && table_.awaited()) give_go(false);
  if (table_.take_back()) {
    const bool went = game().back();
    board_.log(went ? "The marshal took the game back a step" : "The marshal asked for a step back, and the game can't go back from here");
    stale_ = true;
  }
  if (table_.awaited()) stale_ = true;  // Whose go-ahead it is may have changed, which the game's screen says.
  if (waited_for().empty()) nudged_ = false;
  if (const auto [phone, skip] = table_.take_records(); phone != Table::nobody) board_.send(phone, records::told(board_, skip));
  // The marshal abandons the game from their phone (owner, 2026-12-15), as a long hold on
  // the knob stops it. Why: a game the table has had enough of must not need the knob.
  if (const std::string answer = table_.take_practice(); !answer.empty()) practice_answer(answer);
  // The marshal's "Carry on" shuts the menu over a game (docs/style/knob.md, "Hold"), so
  // that whoever holds the knob can't keep a game stopped.
  if (table_.take_resume() && paused_) stopping_ = false, stale_ = true, pause(false), board_.log("The marshal shut the menu");
  if (table_.take_abandon() && loaded_ != nullptr) {
    board_.log(playing_.title + " was abandoned by the marshal");
    stopping_ = false;
    quit("");
  }
  if (table_.take_steam() && !board_.steaming() && steam_allowed()) {
    combination_ = -1;
    board_.start_steam(*frame_);
  }
  const bool codes = table_.take_codes();
  if (codes) {
    codes_ = Codes::first;
    board_.log("Showing the joining codes, because the marshal asked for them");
  }
  if (!codes && unseated == Table::nobody && marshal == table_.marshal() && asking == table_.asking()) return;

  stale_ = true;
  // The navigator tells the marshal what may be picked, and counts the seats.
  if (!loaded_) navigator_.table_changed();
}

void Engine::woke() {
  const uint64_t now = board_.now();
  if (empty_at_ <= now) {
    empty_at_ = Board::never;
    empty_table();
  }
  if (tick_at_ <= now) tick();
  if (pulse_at_ <= now) pulse();
  if (back_at_ <= now) stale_ = true;
  if (frame_at_ <= now) frame();
  // By the time it was set for, not by due(), which has moved on once that time has come.
  if (role_due_ <= now) table_.time_passed(), stale_ = true;
  if (practice_.film_from != Board::never) {
    stale_ = true;
    if (now - practice_.film_from >= coach_film_.ms(board_, card_)) practice_.film_from = Board::never;
  }
  if (practice_.clock.real(game_wake_) <= now && !busy_installing()) {
    game_wake_ = Board::never;
    game().woke();
  }
  // The help film is drawn as it plays, and the pass's own screen is back when it is over.
  if (help_from_ != Board::never) {
    stale_ = true;
    if (now - help_from_ >= help_.ms(board_, card_)) help_from_ = Board::never;
  }
  // A passed knob's ring is drawn as it fills, and the knob is taken when it is full.
  if (take_at_ != Board::never) {
    stale_ = true;
    if (take_at_ <= now) {
      take_at_ = Board::never;
      took_ = true;
      const int seat = std::exchange(passing_, Table::nobody);
      board_.click(Click::tap);
      board_.log(seat == on ? "The knob has been passed on" : table_.name(seat) + " has the knob");
      game().passed(seat);
    }
  }
  // The ring of a hold being made is drawn on as it fills. One whose hold never came is wiped.
  if (press_at_ != Board::never) {
    if (now > press_until_ + 300) press_at_ = Board::never, stale_ = true;
    else if (hold_ring() > 0) ring_due_ = true;
  }
  arm();
  settle();
}

void Engine::change_game() {
  if (loaded_) {
    board_.log(playing_.title + " has ended");
    loaded_.reset();
    passing_ = Table::nobody;
    take_at_ = help_from_ = Board::never;
    codes_ = Codes::none;
    waiting_ = nudged_ = stopping_ = false;
    gated_ = false;
    if (std::exchange(practice_, {}).stage != Practice::Stage::off) table_.everyone(practice_.json());
    if (std::exchange(paused_, false)) table_.everyone("{\"paused\":false}");
    scores_.forget_game();
    game_wake_ = Board::never;  // Its wake is not the navigator's.
    felt_ = true;  // The next game's time is felt unless it says not.
    count(0, 0, false);  // Not countdown(), which sees no change: `practice_` has gone, above.
    arm();
  }
  leaving_ = false;
  const Choice game = std::move(next_);
  next_ = {};
  stale_ = true;
  if (!game.name.empty() && start(game)) return;

  table_.page("");
  board_.serve(Card::own_pages);
  // The table may have changed while the game ran, and the phones were told only the game's.
  count_down();
  navigator_.table_changed();
}

void Engine::settle() {
  // A game's module is not left, or thrown away, while it is still running: that is why
  // quit() and play() only ask.
  if ((combination_ >= 0 || board_.steaming()) && !steam_allowed()) {
    combination_ = -1;
    if (board_.steaming()) board_.stop_steam();
  }
  while (leaving_ || !next_.name.empty()) change_game();
  if (scores_.take_changed()) table_.leaderboard(scores_.json());
  // An asking for the marshal's role has times of its own to be woken at (role.h).
  if (std::exchange(role_due_, table_.due()) != table_.due()) arm();
  // The ring of a hold goes on over the screen as it is, which is not drawn again for it.
  if (!stale_ && std::exchange(ring_due_, false) && hold_ring() > 0) return draw_hold_ring(canvas_, hold_ring()), board_.show(*frame_);
  if (!stale_) return;
  stale_ = ring_due_ = false;
  bool games = false;  // The screen is the game's own, or the Get Ready before its time.
  if (busy_installing()) draw_installing(canvas_);
  else if (stopping_ && menu_ == Menu::help) draw_menu_help(canvas_, loaded_ != nullptr);
  else if (stopping_) draw_menu(canvas_, menu_ == Menu::system ? "System" : loaded_ ? playing_.title : "Pass the Knob", menu_lines(), menu_at_, sure_);
  else if (low_shown()) draw_low(canvas_, power_);
  else if (returned_) draw_returned(canvas_, table_.seats(), clear_);
  else if (asked()) draw_asking(canvas_, table_.name(table_.asking()));
  else if (codes_ != Codes::none) {
    const bool second = codes_ == Codes::second || !board_.network().own;
    draw_joining(canvas_, board_.network(), second, second ? "Tap when they are in" : "Twist for the next code");
  }
  else if (waiting_ || nudged_) draw_waiting(canvas_, waited_for(), waiting_);
  else if (practice_.stage == Practice::Stage::asking) practice::draw_asking(canvas_, practice_.choice != 0);
  else if (practice_.stage == Practice::Stage::over) practice::draw_over(canvas_, practice_.choice);
  else if (!practice_.coach.empty()) {
    if (practice_.film_from == Board::never || !coach_film_.draw(board_, card_, *frame_, board_.now() - practice_.film_from)) practice::draw_coach(canvas_, practice_.coach);
  }
  else if (const uint64_t now = board_.now(); (games = true, countdown_.count(now) || countdown_.go(now))) {
    // The number is at its largest for the first fifth of each of its seconds.
    const bool pulse = countdown_.count(now) && countdown_.next(now) - now > 800;
    if (!film_.draw(board_, card_, *frame_, countdown_.film_ms(now))) draw_ready(canvas_, countdown_.count(now), countdown_.left(now), pulse);
  }
  else if (passing_ == Table::nobody) game().draw(canvas_);
  else if (help_from_ != Board::never && help_.draw(board_, card_, *frame_, board_.now() - help_from_)) {}
  else draw_passing(canvas_, table_.name(passing_), passing_words_, take_at_ == Board::never ? 0 : ring_filled(take_at_ - std::min(take_at_, board_.now())));
  // What the game shows can be undone: the "<" pulses until it can't (back.h).
  const bool back = games && passing_ == Table::nobody && loaded_ && loaded_->undoable();
  if (back) draw_back(canvas_, board_.now() / back_pulse_ms % 2 == 0);
  if (std::exchange(back_at_, back ? (board_.now() / back_pulse_ms + 1) * back_pulse_ms : Board::never) != back_at_) arm();
  if (practice_.stage == Practice::Stage::on && practice_.coach.empty()) practice::draw_tag(canvas_);
  // The warning's own page says it already (power.h).
  if (!low_shown() && marked(power_, loaded_ != nullptr)) draw_mark(canvas_, power_);
  if (hold_ring() > 0) draw_hold_ring(canvas_, hold_ring());
  board_.show(*frame_);
}

void Engine::give_go(bool by_knob) {
  if (table_.warn()) {
    waiting_ = by_knob, nudged_ = !by_knob;
    stale_ = true;
    board_.click(Click::tick);
    return board_.log("\"" + table_.awaited_for() + "\" was asked for before everyone was ready, so they were nudged");
  }
  waiting_ = nudged_ = false;
  stale_ = true;
  board_.click(Click::tap);
  board_.log("\"" + table_.awaited_for() + "\": the go-ahead was given by " + (by_knob ? "a tap on the knob" : "the marshal"));
  codes_ = Codes::none;
  table_.resume();  // A break that was asked for is over.
  game().go();
}

void Engine::phones_changed() {
  const int phones = table_.phones(), big_screens = table_.big_screens();
  const bool screens = std::exchange(big_screens_, big_screens) != big_screens;
  if (std::exchange(phones_, phones) != phones) {
    empty_at_ = Board::never;
    count_down();
    arm();
  } else if (!screens) {
    return;
  }
  if (!loaded_) navigator_.table_changed();
}

}  // namespace engine
