// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The table: who is sitting at it, and which phones are theirs. It belongs to the console, not
// to a game, so the same people stay in their seats from one game to the next.
//
// A phone's connection is new every time its page loads, so a connection says nothing about
// who it is. A seat has a token, which the phone keeps and says when it connects. A name that
// is already at the table takes its seat back, with a new token, and the phones that had the
// seat are signed out: that is how someone who lost their page gets back in. On 2026-12-11
// such a player came back as a second player and their old seat was dealt the bluffer.
//
// A phone may instead be a big screen: a television, a cast tab or an iPad for the room to
// watch. It has no seat and never takes one, and it doesn't count among the phones with a
// page open, so a screen left on doesn't keep the table full. It is shown what the phones
// with no seat are shown until the game tells the big screens something of their own.
//
// One seat may be the marshal's: whoever keeps the session in order, usually the one who got
// the evening going. A phone asks for the role, and nobody has it until a tap on the knob
// agrees (engine.h shows the question), so being first to the page gets nobody anything. The
// marshal may hand the role to another seat, and anyone may ask for it again, and the same tap
// decides. It is a maintenance role: everything the marshal may do is in this file, and none
// of it reaches the scores or what a game tells a seat.
//
// A game that is waiting to move on asks for a go-ahead (Console::go_ahead()), and the table
// keeps it: what it is for, whether everyone is to say they are ready first, and whether the
// marshal may take the game back a step. The marshal gives it, on their phone, if there is
// one with their page open. Otherwise a tap on the knob does, as it did before there was a
// marshal (engine.h). Given before everyone is ready, it names and nudges those who are not,
// and goes only when given again. Why: on 2026-12-14 whoever held the knob tapped games on
// before the table was ready.
//
// What a phone says, as text:
//   hello <token>        Said first. The token is the one it was given, or nothing.
//   display              Said first, in place of hello, by a big screen.
//   join <name>          Takes a seat, or takes back the seat with that name.
//   nudge <seat> <line>  Nudges that seat. The line is a number the pages give meaning to:
//                        which taunt goes with it.
//   game <anything>      For the game, which hears it with the seat it came from.
//   marshal              Asks to be the marshal. The knob asks whoever holds it to agree.
//   marshal <seat>       From the marshal: hands the role to that seat, if the knob agrees.
//   knob <name>          From the marshal: who is holding the knob, who has a place in the
//                        games though they have no phone. No name takes it back.
//   seat <name>          From the marshal: gives a seat to someone with no phone. A phone
//                        that joins with that name later takes the seat, as any does.
//   age <seat> <years>   From the seat itself or the marshal: how old whoever is in it is,
//                        for a game that goes easier on a child. 0 takes it back.
//   rename <seat> <name> From the marshal: puts a name right.
//   unseat <seat>        From the marshal: takes a seat away, if the game will give it up
//                        (Game::unseated()). The seats after it move down by one.
//   codes                From the marshal: the knob shows its joining codes again, over a game.
//   ready <0 or 1>       From a seat: it is ready for what the game waits to do, or is not.
//   go                   From the marshal: the go-ahead the game waits for.
//   back                 From the marshal: takes the game back a step, if it can go.
// What a phone is told, as JSON:
//   {"table": {...}}     Its place at the table: see tell_table().
//   {"token": "..."}     Its seat's token, after a join that worked.
//   {"refused": true}    After a join that didn't.
//   {"game": {...}}      What the game last said its seat should show.
//   {"leaderboard": {...}}  The scores, whenever they change (scores.h).
// web/table.js is the other end of this.
#pragma once
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdio>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "board.h"
#include "game.h"

namespace engine {

class Table {
 public:
  static constexpr int capacity = 12;  // The knob's own Wi-Fi is set to take as many phones.
  static constexpr int nobody = -1;   // Console::tell() for the phones with no seat.
  static constexpr int display = -2;  // And for the big screens.
  static constexpr size_t longest_name = 32;
  static constexpr int oldest = 120;
  static constexpr char unnamed_knob[] = "The Knob";  // Whoever holds the knob, until they are named.
  // One nudge in this long for each victim, or twelve phones could make it constant.
  static constexpr uint64_t nudge_rest_ms = 2000;
  static constexpr uint64_t ask_rest_ms = 20000;  // Before a seat the knob turned down may ask again.

  explicit Table(Board &board) : board_(board) {}

  int seats() const { return static_cast<int>(seats_.size()); }
  // The phones with a page open that have said who they are, not counting big screens.
  int phones() const {
    return static_cast<int>(std::count_if(phones_.begin(), phones_.end(), [](const auto &phone) { return phone.second != display && phone.second != unknown; }));
  }
  // Gives up every seat. Only for when no phone is counted, so none is left in a seat.
  void empty() {
    seats_.clear();
    watching_.clear();
    displayed_.clear();
    knob_name_ = unnamed_knob;
    marshal_ = asking_ = nobody;
    tell_tables();  // The big screens.
  }
  std::string name(int seat) const { return has(seat) ? seats_[seat].name : ""; }
  // How old whoever is in a seat is, or 0 if nobody has said.
  int age(int seat) const { return has(seat) ? seats_[seat].age : 0; }
  // Whether a phone with its page open is in the seat now. Someone the marshal
  // seated has none, and nor has someone whose phone has locked.
  bool present(int seat) const {
    return has(seat) && std::any_of(phones_.begin(), phones_.end(), [seat](const auto &phone) { return phone.second == seat; });
  }
  const std::string &knob_name() const { return knob_name_; }

  // The marshal's seat, and the seat that has asked to be the marshal and waits for the knob
  // to agree. Either may be nobody.
  int marshal() const { return marshal_; }
  int asking() const { return asking_; }
  // The knob's answer to whoever is asking. A seat turned down rests before it may ask again,
  // so that asking can't be used to keep the knob's screen from a game.
  void answer(bool agreed) {
    if (!has(asking_)) return;
    const int seat = std::exchange(asking_, nobody);
    if (agreed) marshal_ = seat;
    else seats_[seat].ask_rested_at = board_.now() + ask_rest_ms;
    board_.log(agreed ? seats_[seat].name + " is the marshal now" : seats_[seat].name + " was not made the marshal: the knob refused");
    tell_tables();
  }
  // Whether the marshal is there to give a go-ahead: there is one, with their page open.
  bool marshalled() const { return present(marshal_); }

  // Console::go_ahead(). Nothing for `what` is no go-ahead awaited. Everyone starts not ready
  // each time what is awaited changes.
  void go_ahead(std::string_view what, bool everyone, bool back) {
    const bool same = what == gate_.what && everyone == gate_.everyone;
    if (same && back == gate_.back) return;
    if (!same) {
      for (Seat &seat : seats_) seat.ready = false;
      gate_.warned = false;
    }
    gate_.what = what, gate_.everyone = everyone, gate_.back = back;
    tell_tables();
  }
  bool awaited() const { return !gate_.what.empty(); }
  const std::string &awaited_for() const { return gate_.what; }
  // The seats a go-ahead waits for: those with a phone open who have not said they are ready.
  // The marshal is not one, because giving it is their saying so.
  std::vector<int> waiting() const {
    std::vector<int> late;
    for (int seat = 0; gate_.everyone && seat < seats(); ++seat)
      if (!seats_[seat].ready && seat != marshal_ && present(seat)) late.push_back(seat);
    return late;
  }
  // The go-ahead was given too soon: those it waits for are nudged, and everyone is told it
  // takes giving again. False if that has been done, or it waits for nobody.
  bool warn() {
    const std::vector<int> late = waiting();
    if (gate_.warned || late.empty()) return false;
    gate_.warned = true;
    for (const int seat : late) nudge(seat);
    tell_tables();
    return true;
  }
  // The warning is over without the go-ahead being given again.
  void relent() {
    if (std::exchange(gate_.warned, false)) tell_tables();
  }
  // The marshal gave the go-ahead, or asked for a step back, since this was last asked.
  bool take_go() { return std::exchange(go_, false); }
  bool take_back() { return std::exchange(back_, false); }

  // The marshal asked for the joining codes since this was last asked.
  bool take_codes() { return std::exchange(codes_, false); }
  // The seat the marshal took away since this was last asked, or nobody.
  int take_unseated() { return std::exchange(unseated_, nobody); }
  int take_renamed() { return std::exchange(renamed_, nobody); }  // And the seat it renamed.

  // The scores have changed (scores.h). Every phone and big screen is told, and so is one
  // that says hello later.
  void leaderboard(std::string json) {
    leaderboard_ = std::move(json);
    for (const auto &[phone, seat] : phones_)
      if (seat != unknown) tell_leaderboard(phone);
  }

  // The page the phones should be showing: a game's name, or nothing for the console's own.
  // A phone showing another loads its page again. What the last game told the seats is
  // forgotten with it.
  void page(std::string_view name) {
    page_ = name;
    watching_.clear();
    displayed_.clear();
    for (Seat &seat : seats_) seat.told.clear(), seat.ready = false;
    gate_ = {};
    tell_tables();
  }

  // Console::tell().
  void tell(int seat, std::string_view state) {
    if (seat != nobody && seat != display && !has(seat)) return;
    std::string &told = seat == nobody ? watching_ : seat == display ? displayed_ : seats_[seat].told;
    if (told == state) return;
    told = state;
    // The big screens see what the phones with no seat see, until they are told otherwise.
    const bool screens_too = seat == nobody && displayed_.empty();
    for (const auto &[phone, its] : phones_)
      if (its == seat || (its == unknown && seat == nobody) || (its == display && screens_too)) tell_game(phone);
  }

  // Console::nudge(): from whoever holds the knob, who may nudge as often as they like.
  void nudge(int seat) {
    if (has(seat)) nudged(seat, nobody, static_cast<int>(board_.random() % 64));
  }

  // Events::joined(), said() and gone(), with the game that is running.
  void joined(int phone) { phones_[phone] = unknown; }

  void gone(int phone) {
    phones_.erase(phone);
    if (awaited()) tell_tables();  // Who a go-ahead waits for, or who gives it, may have changed.
  }

  void said(int phone, std::string_view message, Game &game) {
    const auto found = phones_.find(phone);
    if (found == phones_.end()) return;
    const size_t space = std::min(message.find(' '), message.size());
    const std::string_view word = message.substr(0, space), rest = message.substr(std::min(space + 1, message.size()));

    if (word == "hello" || word == "display") {
      found->second = word == "display" ? display : seat_with(rest);
      if (awaited()) tell_tables();  // Who a go-ahead waits for, or who gives it, may have changed.
      else tell_table(phone);
      tell_game(phone);
      tell_leaderboard(phone);
    } else if (word == "ready") {
      if (!has(found->second) || seats_[found->second].ready == (rest == "1")) return;
      seats_[found->second].ready = rest == "1";
      tell_tables();
    } else if (word == "join") {
      join(phone, rest, game);
    } else if (word == "marshal") {
      ask(found->second, rest);
    } else if (word == "age") {
      set_age(found->second, rest);
    } else if (word == "knob" || word == "seat" || word == "rename" || word == "unseat" || word == "codes" || word == "go" || word == "back") {
      // What only the marshal may say.
      if (!has(found->second) || found->second != marshal_) return board_.log("Only the marshal may say \"" + std::string(word) + "\"");
      if (word == "knob") name_knob(rest);
      else if (word == "seat") seat_someone(phone, rest, game);
      else if (word == "rename") rename(phone, rest);
      else if (word == "unseat") unseat(rest, game);
      else if (word == "codes") codes_ = true;
      else (word == "go" ? go_ : back_) = true;
    } else if (word == "nudge") {
      int to = nobody, line = 0;
      numbers(rest, to, line);
      const int from = found->second;
      if (has(from) && has(to) && to != from && board_.now() >= seats_[to].rested_at) nudged(to, from, line);
    } else if (word == "game") {
      if (has(found->second)) game.said(found->second, rest);
    } else {
      board_.log("A phone said something the table doesn't know: " + std::string(message.substr(0, 40)));
    }
  }

  // A browser closes a connection that is sent text which isn't UTF-8, so a name that isn't
  // would shut every phone out when it was told to them.
  static bool utf8(std::string_view text) {
    for (size_t at = 0; at < text.size();) {
      const unsigned char lead = text[at];
      const int more = lead < 0x80 ? 0 : (lead & 0xE0) == 0xC0 ? 1 : (lead & 0xF0) == 0xE0 ? 2 : (lead & 0xF8) == 0xF0 ? 3 : -1;
      if (more < 0 || at + more >= text.size()) return false;
      for (int byte = 1; byte <= more; ++byte)
        if ((static_cast<unsigned char>(text[at + byte]) & 0xC0) != 0x80) return false;
      at += more + 1;
    }
    return true;
  }

 private:
  struct Seat {
    std::string name;
    int age = 0;           // In years, or 0 if nobody has said.
    uint32_t token = 0;    // None for someone seated with no phone, until a phone takes the seat.
    int nudges = 0;        // How many it has been sent. Its page makes its noise when this goes up.
    int nudger = nobody;   // The seat that sent the last, or nobody for whoever holds the knob.
    int line = 0;          // The number that came with the last.
    uint64_t rested_at = 0;  // When it may be nudged by a phone again.
    uint64_t ask_rested_at = 0;  // When it may ask to be the marshal again.
    bool ready = false;    // It has said it is ready for the go-ahead that is awaited.
    std::string told;      // What the game last told it.
  };

  static constexpr int unknown = -3;  // A phone that hasn't said hello yet.

  // The go-ahead a game waits for, and whether it can be taken back a step.
  struct Gate {
    std::string what;       // What it is for, as the marshal's button says it. Empty if none is awaited.
    bool everyone = false;  // Everyone is asked to say they are ready first.
    bool back = false;      // The game can go back a step from here.
    bool warned = false;    // It was given too soon once, so the next giving goes.
  };

  bool has(int seat) const { return seat >= 0 && seat < seats(); }

  int seat_with(std::string_view token_text) const {
    uint32_t token = 0;
    std::from_chars(token_text.data(), token_text.data() + token_text.size(), token, 16);
    for (int seat = 0; token != 0 && seat < seats(); ++seat)
      if (seats_[seat].token == token) return seat;
    return nobody;
  }

  void join(int phone, std::string_view name, Game &game) {
    if (phones_.at(phone) == display) return refuse(phone, name, "a big screen takes no seat");
    int seat = nobody;
    for (int other = 0; other < seats(); ++other)
      if (same(seats_[other].name, name)) seat = other;

    std::vector<int> ousted;
    if (seat == nobody) {
      const char *why = "";
      if ((seat = sit(name, game, why)) == nobody) return refuse(phone, name, why);
      board_.log(seats_[seat].name + " took seat " + std::to_string(seat));
    } else {
      // ponytail: anyone can take a seat by typing its name. Fine among friends at one table.
      for (auto &[other, its] : phones_)
        if (its == seat && other != phone) {
          its = nobody;
          ousted.push_back(other);
        }
      board_.log(seats_[seat].name + " took seat " + std::to_string(seat) + " back");
      // The role is not to be had by typing the marshal's name: it is asked for again.
      if (seat == marshal_ && !ousted.empty()) {
        marshal_ = nobody;
        board_.log("Nobody is the marshal now: the marshal's seat was taken back from another phone");
      }
    }

    seats_[seat].token = board_.random() | 1;  // Never zero, which means no token.
    phones_[phone] = seat;
    char token[24];
    std::snprintf(token, sizeof token, "{\"token\":\"%08x\"}", static_cast<unsigned>(seats_[seat].token));
    board_.send(phone, token);

    // Everyone sees who is at the table, and the ones signed out are shown what a phone with
    // no seat is shown.
    tell_tables();
    tell_game(phone);
    for (const int other : ousted) tell_game(other);
  }

  // A new seat, the last, for this name. `nobody`, with `why` and nothing changed, if the
  // table or the game won't have it.
  int sit(std::string_view name, Game &game, const char *&why) {
    if (name.empty() || name.size() > longest_name || !utf8(name) || seats() == capacity) {
      why = "the table won't have that name, or is full";
      return nobody;
    }
    seats_.emplace_back();
    seats_.back().name = name;
    // The game hears of the seat before a phone is in it, so whatever it tells the seat is
    // kept, and sent when one is.
    if (!game.seated(seats() - 1)) {
      seats_.pop_back();
      why = "the game is not taking players now";
      return nobody;
    }
    return seats() - 1;
  }

  // Someone asks to be the marshal, or the marshal hands the role to a seat. One is asked of
  // the knob at a time. A seat with no phone can't be the marshal: it couldn't do anything.
  void ask(int from, std::string_view said) {
    const int seat = number(said, from);
    if (!has(from) || (seat != from && from != marshal_)) return board_.log("Only the marshal hands the role on");
    if (!present(seat) || seat == marshal_ || has(asking_)) return board_.log(name(seat) + " was not put to the knob as marshal");
    if (seat == from && board_.now() < seats_[seat].ask_rested_at) return board_.log(name(seat) + " asked to be the marshal again too soon");

    asking_ = seat;
    board_.log(seat == from ? name(seat) + " asks to be the marshal" : name(from) + " hands the marshal's role to " + name(seat));
    tell_tables();
  }

  void name_knob(std::string_view name) {
    name = trimmed(name);
    if (name.size() > longest_name || !utf8(name)) return board_.log("The knob's holder was not named: the table won't have that name");

    knob_name_ = name.empty() ? std::string(unnamed_knob) : std::string(name);
    board_.log(seats_[marshal_].name + " says " + knob_name_ + " is holding the knob");
    tell_tables();
  }

  void seat_someone(int phone, std::string_view name, Game &game) {
    name = trimmed(name);
    if (taken(name, nobody)) return refuse(phone, name, "that name is at the table already");

    const char *why = "";
    const int seat = sit(name, game, why);
    if (seat == nobody) return refuse(phone, name, why);
    board_.log(seats_[marshal_].name + " gave " + seats_[seat].name + " seat " + std::to_string(seat) + ", with no phone");
    tell_tables();
  }

  void rename(int phone, std::string_view said) {
    const int seat = number(said, nobody);
    const std::string_view name = trimmed(said.substr(std::min(said.find(' '), said.size())));
    if (!has(seat) || name.empty() || name.size() > longest_name || !utf8(name) || taken(name, seat)) return refuse(phone, name, "the table won't have that name for a seat");

    board_.log(seats_[marshal_].name + " renamed " + seats_[seat].name + " as " + std::string(name));
    seats_[seat].name = name;
    renamed_ = seat;
    tell_tables();
  }

  // Takes a seat away. The seats after it move down by one, and so do the phones in them,
  // which is why the game is asked: one that is running has the old numbers.
  void unseat(std::string_view said, Game &game) {
    const int seat = number(said, nobody);
    if (!has(seat)) return board_.log("No seat was taken away: there is no such seat");
    if (!game.unseated(seat)) return board_.log(seats_[seat].name + " keeps their seat: the game won't give one up now");

    board_.log(seats_[marshal_].name + " took " + seats_[seat].name + "'s seat away");
    seats_.erase(seats_.begin() + seat);
    const auto moved = [seat](int &its) { its = its == seat ? nobody : its > seat ? its - 1 : its; };
    std::vector<int> ousted;
    for (auto &[phone, its] : phones_) {
      if (its == seat) ousted.push_back(phone);
      moved(its);
    }
    moved(marshal_);
    moved(asking_);
    unseated_ = seat;
    tell_tables();
    for (const int phone : ousted) tell_game(phone);  // What a phone with no seat is shown.
  }

  // Whether a name is at the table already, in a seat other than this one.
  bool taken(std::string_view name, int but) const {
    for (int seat = 0; seat < seats(); ++seat)
      if (seat != but && same(seats_[seat].name, name)) return true;
    return false;
  }

  // Someone says how old they are, or the marshal says it for them.
  void set_age(int from, std::string_view said) {
    int seat = nobody, years = -1;
    numbers(said, seat, years);
    if (!has(seat) || (from != seat && from != marshal_) || !has(from) || years < 0 || years > oldest) return board_.log("An age was not taken: " + std::string(said.substr(0, 20)));

    seats_[seat].age = years;
    board_.log(seats_[seat].name + (years ? " is " + std::to_string(years) : " has no age now"));
    tell_tables();
  }

  // Up to two numbers with a space between. One that isn't there is left as it was.
  static void numbers(std::string_view text, int &first, int &second) {
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), first);
    if (error == std::errc() && end != text.data() + text.size()) std::from_chars(end + 1, text.data() + text.size(), second);
  }

  // The number a text starts with, or `otherwise`.
  static int number(std::string_view text, int otherwise) {
    std::from_chars(text.data(), text.data() + text.size(), otherwise);
    return otherwise;
  }

  static std::string_view trimmed(std::string_view name) {
    name = name.substr(std::min(name.find_first_not_of(' '), name.size()));
    return name.substr(0, name.find_last_not_of(' ') + 1);
  }

  void tell_tables() {
    for (const auto &[phone, its] : phones_) tell_table(phone);
  }

  void refuse(int phone, std::string_view name, const char *why) {
    board_.log("\"" + std::string(name.substr(0, 40)) + "\" was not seated: " + why);
    board_.send(phone, "{\"refused\":true}");
  }

  void nudged(int seat, int from, int line) {
    Seat &victim = seats_[seat];
    ++victim.nudges;
    victim.nudger = from;
    victim.line = line;
    victim.rested_at = board_.now() + nudge_rest_ms;
    for (const auto &[phone, its] : phones_)
      if (its == seat) tell_table(phone);
  }

  // A phone's place at the table. The names are these because the Yule page was written to them.
  //   page    the page it should be showing
  //   count   how many seats are taken, and `table` their names in seat order
  //   you     its seat, or -1, and `name` its name
  //   knob    the name of whoever holds the knob
  //   marshal the marshal's seat, and `asking` the seat waiting for the knob to agree. -1 if nobody.
  //   ages    each seat's age in seat order, 0 where nobody has said. Only if someone has.
  //   gate    the go-ahead the game waits for, if it waits for one or can go back: what it is
  //           for, whether everyone is asked to be ready, the seats still waited for, whether
  //           it was given too soon and takes giving again, whether a tap on the knob gives it
  //           because no marshal is there to, and whether the game can go back a step.
  //   nudge   how many nudges its seat has had, `nudger` who sent the last, and `taunt` the
  //           number that came with it. Only for a phone with a seat.
  void tell_table(int phone) {
    const int seat = std::max(phones_.at(phone), nobody);  // A big screen is told it has no seat.
    std::string json = "{\"table\":{\"page\":" + quoted(page_) + ",\"count\":" + std::to_string(seats()) + ",\"you\":" +
                       std::to_string(seat) + ",\"name\":" + quoted(name(seat)) + ",\"knob\":" + quoted(knob_name_) + ",\"marshal\":" + std::to_string(marshal_) +
                       ",\"asking\":" + std::to_string(asking_) + ",\"table\":[";
    for (int other = 0; other < seats(); ++other) json += (other ? "," : "") + quoted(seats_[other].name);
    json += "]";
    if (std::any_of(seats_.begin(), seats_.end(), [](const Seat &one) { return one.age != 0; })) {
      json += ",\"ages\":[";
      for (int other = 0; other < seats(); ++other) json += (other ? "," : "") + std::to_string(seats_[other].age);
      json += "]";
    }
    if (awaited() || gate_.back) {
      json += ",\"gate\":{\"what\":" + quoted(gate_.what) + ",\"everyone\":" + (gate_.everyone ? "true" : "false") + ",\"waiting\":[";
      for (const int late : waiting()) json += (json.back() == '[' ? "" : ",") + std::to_string(late);
      json += std::string("],\"warned\":") + (gate_.warned ? "true" : "false") + ",\"knob\":" + (marshalled() ? "false" : "true") +
              ",\"back\":" + (gate_.back ? "true" : "false") + "}";
    }
    if (has(seat)) {
      const Seat &mine = seats_[seat];
      json += ",\"nudge\":" + std::to_string(mine.nudges) + ",\"nudger\":" +
              quoted(mine.nudger == nobody ? "The quizmaster" : name(mine.nudger)) + ",\"taunt\":" + std::to_string(mine.line);
    }
    board_.send(phone, json + "}}");
  }

  void tell_game(int phone) {
    const int seat = phones_.at(phone);
    const std::string &told = has(seat) ? seats_[seat].told : seat == display && !displayed_.empty() ? displayed_ : watching_;
    if (!told.empty()) board_.send(phone, "{\"game\":" + told + "}");
  }

  void tell_leaderboard(int phone) {
    if (!leaderboard_.empty()) board_.send(phone, "{\"leaderboard\":" + leaderboard_ + "}");
  }

  static bool same(std::string_view one, std::string_view other) {
    return std::equal(one.begin(), one.end(), other.begin(), other.end(), [](unsigned char a, unsigned char b) {
      return std::tolower(a) == std::tolower(b);
    });
  }

  Board &board_;
  std::vector<Seat> seats_;
  std::map<int, int> phones_;  // The seat each connected phone is in, nobody, display or unknown.
  std::string page_;
  std::string watching_;       // What the game last told the phones with no seat.
  std::string displayed_;      // And the big screens, if anything.
  std::string knob_name_ = unnamed_knob;
  int marshal_ = nobody;       // The marshal's seat.
  int asking_ = nobody;        // The seat that waits for the knob to agree it is the marshal.
  bool codes_ = false;         // The marshal asked for the joining codes.
  int unseated_ = nobody;      // The seat the marshal took away, until the engine has heard.
  int renamed_ = nobody;       // And the seat it renamed.
  Gate gate_;
  bool go_ = false, back_ = false;  // The marshal gave the go-ahead, or asked for a step back.
  std::string leaderboard_;    // The scores as the phones were last told them, or nothing yet.
};

}  // namespace engine
