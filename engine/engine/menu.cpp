// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The menu a hold opens, the same wherever the knob is (docs/style/knob.md, "Hold" and
// "Getting about"; owner, 2026-12-23 and 24): Carry on, Back, Home, Help, Joining codes and
// System, with Abandon game in Home's place while a game is played. System has the settings
// code, Look for an update, About, Restart and the factory reset, which are in no other
// place. It is a choice, so it is worked as any choice on the knob is: a twist moves the
// highlight, a tap on a line takes that line, and a tap on none takes nothing. What can't
// be undone turns to "Sure?" and takes a second tap.
#include "../engine.h"

namespace engine {

std::vector<std::string> Engine::menu_lines() const {
  // The pages System leads to are the navigator's, which has no screen while a game is played.
  if (menu_ == Menu::system) {
    if (loaded_) return {"Back", "Restart"};
    return {"Back", "Settings code", "Look for an update", "About", "Restart", "Factory reset"};
  }
  return {"Carry on", "Back", loaded_ ? "Abandon game" : "Home", "Help", "Joining codes", "System"};
}

void Engine::open_menu() {
  stopping_ = held_open_ = true, menu_ = Menu::action, menu_at_ = 0, sure_ = false, stale_ = true;
  pause(true);
  press_at_ = Board::never;  // The ring is full, and this is what it was for.
  board_.click(Click::tap);
  board_.log("A hold opened the menu");
}

void Engine::menu_turned(int detents) {
  if (menu_ == Menu::help) return;
  const int next = std::clamp(menu_at_ + detents, 0, static_cast<int>(menu_lines().size()) - 1);
  // The highlight stops at the first and last line, and the hand feels that it went nowhere.
  board_.click(next == menu_at_ ? Click::buzz : Click::tick);
  menu_at_ = next, sure_ = false, stale_ = true;
}

void Engine::menu_touched(const Touch &touch, bool tap) {
  // A swipe to the right goes back, as it does everywhere: out of Help or System to the menu,
  // and out of the menu to whatever was under it.
  if (touch.gesture == Gesture::east) {
    board_.click(Click::tap);
    if (menu_ == Menu::action) stopping_ = false, pause(false);
    else menu_ = Menu::action, menu_at_ = 0;
    sure_ = false, stale_ = true;
    return;
  }
  // A hold always shows the menu from its top, from inside Help or System too.
  if (touch.gesture == Gesture::hold || touch.gesture == Gesture::long_hold) return menu_ = Menu::action, menu_at_ = 0, sure_ = false, stale_ = true, void();
  if (!tap) return;
  if (menu_ == Menu::help) return board_.click(Click::tap), menu_ = Menu::action, stale_ = true, void();

  // A line has the whole of its row, and a tap above or below the five that show is on none.
  const int on = menu_wheel.at(touch.down.y, static_cast<int>(menu_lines().size()), menu_at_);
  if (on < 0) return board_.click(Click::buzz);
  if (on != menu_at_) sure_ = false;
  menu_at_ = on, stale_ = true;
  menu_chosen(menu_lines()[on]);
}

void Engine::menu_chosen(const std::string &line) {
  // What can't be undone asks once more, on the same chip.
  if ((line == "Abandon game" || line == "Restart") && !std::exchange(sure_, true)) return board_.click(Click::tick);
  sure_ = false;
  board_.click(Click::tap);
  board_.log("The menu's \"" + line + "\" was chosen");

  if (line == "System") return menu_ = Menu::system, menu_at_ = 0, void();
  if (line == "Help") return menu_ = Menu::help, void();
  if (line == "Back" && menu_ == Menu::system) return menu_ = Menu::action, menu_at_ = 0, void();
  stopping_ = false;
  pause(false);
  if (line == "Back") {
    // In a game it undoes a choice, where the game can (back.h). On the knob's own pages it
    // goes up from the games, which is what a hold did before it opened this.
    if (loaded_ && loaded_->undoable()) loaded_->undo();
    else if (!loaded_) navigator_.go(Game::Place::up);
  } else if (line == "Abandon game") {
    board_.log(playing_.title + " was stopped from the knob");
    quit("");
  } else if (line == "Home") navigator_.go(Game::Place::home);
  else if (line == "Joining codes") codes_ = Codes::first;
  else if (line == "Restart") board_.restart();
  else if (line == "Look for an update") board_.look_for_update(), navigator_.go(Game::Place::about);
  else if (line == "Settings code") navigator_.go(Game::Place::settings);
  else if (line == "About") navigator_.go(Game::Place::about);
  else if (line == "Factory reset") navigator_.go(Game::Place::reset);
}

}  // namespace engine
