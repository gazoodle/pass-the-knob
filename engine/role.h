// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The marshal's role: who has it, who asks for it, and who decides.
//
// With no marshal, a phone asks and a tap on the knob agrees, so being first to the page gets
// nobody anything. Once there is a marshal the role is theirs to give up (owner, 2026-12-15):
//   - The marshal hands it to another seat, and that is done at once.
//   - Anyone else's asking goes to the marshal's phone, where the marshal may hand it over.
//     The knob plays no part: whoever asks may be the one holding it, and until 2026-12-15 a
//     tap of their own took the role from the marshal.
//   - A marshal who won't is overruled by the table. Every other phone may back whoever asks,
//     and with more than half of the people who have a page open, whoever asks among them, the
//     role is theirs. At a table of two that can never be, and the hold that leaves the game
//     is the way out.
//   - A marshal with no page open for a minute has gone, and the knob decides, as with no
//     marshal. Not at once: an iPhone's page closes whenever its screen locks.
// An asking that the marshal and the table leave alone lapses after a minute, and whoever
// asked rests before asking again, as after the knob's refusal.
//
// This layer says what changed and tells nobody: Table tells the phones.
#pragma once

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "board.h"
#include "seats.h"

namespace engine {

class Role : public Seats {
 public:
  static constexpr uint64_t ask_rest_ms = 20000;   // Before a seat that was turned down may ask again.
  static constexpr uint64_t gone_ms = 60000;       // A marshal with no page open this long has gone. To be tuned.
  static constexpr uint64_t ask_lasts_ms = 60000;  // How long the marshal and the table have to answer.

  explicit Role(Board &board) : board_(board) {}

  // Whether a seat has a phone with its page open now.
  bool present(int seat) const {
    return has(seat) && std::any_of(phones_.begin(), phones_.end(), [seat](const auto &phone) { return phone.second == seat; });
  }
  int marshal() const { return marshal_; }
  int asking() const { return asking_; }
  // Whether the marshal is there to give a go-ahead: there is one, with their page open.
  bool marshalled() const { return present(marshal_); }

  // Whether the knob is to ask whoever holds it: someone asks, and there is no marshal or the
  // marshal has gone.
  bool knob_decides() const { return has(asking_) && (!has(marshal_) || (!present(marshal_) && board_.now() >= marshal_left_at_ + gone_ms)); }

  // How many more must back whoever asks for the table to overrule the marshal.
  int short_of() const {
    int here = 0, backing = 0;
    for (int seat = 0; seat < seats(); ++seat)
      if (present(seat)) ++here, backing += seat == asking_ || backs(seat);
    return here / 2 + 1 - backing;
  }

  // When the time alone next changes who decides, for the engine to wake at: the asking
  // lapses, or the marshal has been gone long enough for the knob to decide.
  uint64_t due() const {
    if (!has(asking_) || !has(marshal_)) return Board::never;
    if (present(marshal_)) return asked_at_ + ask_lasts_ms;
    const uint64_t gone = marshal_left_at_ + gone_ms;
    return board_.now() < gone ? gone : Board::never;
  }

 protected:
  bool backs(int seat) const { return std::find(backers_.begin(), backers_.end(), seat) != backers_.end(); }

  // Each of these is true if the phones are to be told.

  // The knob's answer to whoever is asking, when it is the knob's to give. A seat turned down
  // rests before it may ask again, so that asking can't be used to keep the knob's screen
  // from a game.
  bool answer(bool agreed) {
    if (!knob_decides()) return false;
    board_.log(agreed ? seats_[asking_].name + " is the marshal now" : seats_[asking_].name + " was not made the marshal: whoever holds the knob refused");
    settle(agreed);
    return true;
  }

  // Someone asks to be the marshal, or the marshal hands the role to a seat. One asks at a
  // time. A seat with no phone can't be the marshal: it couldn't do anything.
  bool ask(int from, int seat) {
    if (!has(from) || (seat != from && from != marshal_)) return board_.log("Only the marshal hands the role on"), false;
    if (!present(seat) || seat == marshal_ || has(asking_)) return board_.log(name(seat) + " was not put forward as marshal"), false;
    if (seat == from && board_.now() < seats_[seat].ask_rested_at) return board_.log(name(seat) + " asked to be the marshal again too soon"), false;

    asking_ = seat, asked_at_ = board_.now();
    board_.log(seat == from ? name(seat) + " asks to be the marshal" : name(from) + " hands the marshal's role to " + name(seat));
    if (seat != from) settle(true);
    return true;
  }

  // A phone is for whoever asks: the marshal's hands the role over, and another's backs them.
  bool support(int from) {
    if (!has(asking_) || !has(marshal_) || !present(from) || from == asking_ || backs(from)) return false;
    if (from == marshal_) {
      board_.log(name(from) + " hands the marshal's role to " + name(asking_));
      settle(true);
      return true;
    }
    backers_.push_back(from);
    board_.log(name(from) + " backs " + name(asking_) + " as marshal");
    overrule();
    return true;
  }

  // The table has the numbers to overrule the marshal, which may come of someone leaving.
  bool overrule() {
    if (!has(asking_) || !has(marshal_) || short_of() > 0) return false;
    board_.log("The table made " + name(asking_) + " the marshal");
    settle(true);
    return true;
  }

  // The time in due() has come.
  void time_passed() {
    if (!has(asking_) || !has(marshal_) || !present(marshal_) || board_.now() < asked_at_ + ask_lasts_ms) return;
    board_.log(name(asking_) + " was not made the marshal: nobody agreed in time");
    settle(false);
  }

  // The marshal's last page has closed.
  void marshal_left() { marshal_left_at_ = board_.now(); }

  // Nobody has the role or asks for it.
  void forget_role() {
    marshal_ = asking_ = nobody;
    backers_.clear();
  }
  // A seat was taken away, and those after it moved down. Whoever backed an asking backs again.
  void role_moved(int seat) {
    for (int *its : {&marshal_, &asking_}) *its = *its == seat ? nobody : *its > seat ? *its - 1 : *its;
    backers_.clear();
  }

  Board &board_;
  std::map<int, int> phones_;  // The seat each connected phone is in, or one of Table's kinds of nobody.
  int marshal_ = nobody;       // The marshal's seat.
  int asking_ = nobody;        // The seat that asks to be the marshal.

 private:
  void settle(bool agreed) {
    const int seat = std::exchange(asking_, nobody);
    backers_.clear();
    if (agreed) marshal_ = seat;
    else seats_[seat].ask_rested_at = board_.now() + ask_rest_ms;
  }

  uint64_t asked_at_ = 0;         // When the asking began.
  uint64_t marshal_left_at_ = 0;  // When the marshal's last page closed.
  std::vector<int> backers_;      // The seats that back whoever asks.
};

}  // namespace engine
