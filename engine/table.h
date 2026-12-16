// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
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
// the evening going. role.h says how the role is asked for, handed on and decided.
// It is a maintenance role: everything the marshal may do is in this file, and none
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
//   marshal <seat>       From the marshal: hands the role to that seat.
//   support              For whoever asks to be the marshal: the marshal's hands the role over,
//                        and another seat's backs them against the marshal (role.h).
//   knob <name>          From the marshal: who is holding the knob, who has a place in the
//                        games though they have no phone. No name takes it back.
//   seat <name>          From the marshal: gives a seat to someone with no phone. A phone
//                        that joins with that name later takes the seat, as any does.
//   age <seat> <years>   From the seat itself or the marshal: how old whoever is in it is,
//                        for a game that goes easier on a child. 0 takes it back.
//   selfie <seat> <JPEG> From the seat itself or the marshal: a picture of whoever is in it,
//                        as base64 (faces.h). No picture takes it away. A second JPEG
//                        after it is the same picture larger, for a big screen's lobby.
//   shout <words>        From a seat: something said for the room, which the big screens
//   think <words>        draw as a bubble from whoever said it. It is passed on and never
//                        kept, cut to 40 characters, and one in two seconds from a seat.
//   rename <seat> <name> From the marshal: puts a name right.
//   unseat <seat>        From the marshal: takes a seat away, if the game will give it up
//                        (Game::unseated()). The seats after it move down by one.
//   codes                From the marshal: the knob shows its joining codes again, over a game.
//   abandon              From the marshal: the game is stopped where it is, as a long hold on
//                        the knob stops it (stopping.h), and the knob goes back to its games.
//   pad <seat> <n>       From the marshal: gives the seat controller n, 0 to 3, which then plays
//                        as that seat in a game that takes controllers. -1 takes it back. A
//                        controller is one seat's at a time, and stays its own while it is off.
//   ready <0 or 1>       From a seat: it is ready for what the game waits to do, or is not.
//   pause                From a seat: it wants a break, at the game's next stop (pause()).
//   go                   From the marshal: the go-ahead the game waits for.
//   back                 From the marshal: takes the game back a step, if it can go.
// What a phone is told, as JSON:
//   {"table": {...}}     Its place at the table: see tell_table().
//   {"token": "..."}     Its seat's token, after a join that worked.
//   {"refused": true}    After a join that didn't.
//   {"selfie": true}     After a selfie it sent, whether it was kept.
//   {"said": {...}}      To a big screen only: a seat's shout or thought (`seat`, `think`,
//                        `words`), or a nudge it gave (`seat`, `nudged`, `line`).
//   {"game": {...}}      What the game last said its seat should show.
//   {"leaderboard": {...}}  The scores, whenever they change (scores.h).
// web/table.js is the other end of this.
#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cstdio>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "board.h"
#include "faces.h"
#include "game.h"
#include "role.h"
#include "words.h"

namespace engine {

class Table : public Role {
 public:
  static constexpr int capacity = 12;  // The knob's own Wi-Fi is set to take as many phones.
  static constexpr int display = -2;  // And for the big screens.
  // In characters (words::letters). Sixteen, because the pages and the dial are laid out for
  // that and cut a name that still doesn't fit (docs/look-and-feel.md).
  static constexpr size_t longest_name = 16;
  static constexpr int oldest = 120;
  static constexpr char unnamed_knob[] = "The Knob";  // Whoever holds the knob, until they are named.
  // One nudge in this long for each victim, or twelve phones could make it constant.
  static constexpr uint64_t nudge_rest_ms = 2000;
  // What a shout is cut to, in characters: what fits a bubble beside a portrait.
  static constexpr size_t longest_shout = 40;

  // The table is kept on the card and put back at a start (owner, 2026-12-15), so a phone
  // that connects again after the power went, or after new firmware, is in its seat with
  // nothing typed. Nobody is the marshal until the knob agrees again, and the scores and
  // what a game was doing are not kept (BACKLOG.md, carrying on).
  static constexpr char kept_path[] = "tmp/table";
  explicit Table(Board &board) : Role(board) {
    std::vector<uint8_t> bytes;
    if (!board_.read(kept_path, 0, 4096, bytes)) return;
    kept_.assign(bytes.begin(), bytes.end());
    const size_t line = std::min(kept_.find('\n'), kept_.size());
    if (line > 0) knob_name_ = kept_.substr(0, line);
    restore(std::string_view(kept_).substr(std::min(line + 1, kept_.size())));
    if (seats() > 0) board_.log("The table is as it was before the knob restarted: " + std::to_string(seats()) + " seats");
  }

  // The phones with a page open that have said who they are, not counting big screens.
  int phones() const {
    return static_cast<int>(std::count_if(phones_.begin(), phones_.end(), [](const auto &phone) { return phone.second != display && phone.second != unknown; }));
  }
  // And those of them with no seat: the page is open, and nobody has given a name on it.
  int unnamed() const {
    return static_cast<int>(std::count_if(phones_.begin(), phones_.end(), [](const auto &phone) { return phone.second == nobody; }));
  }
  int big_screens() const { return static_cast<int>(std::count_if(phones_.begin(), phones_.end(), [](const auto &phone) { return phone.second == display; })); }
  // Whether the seat's phone has no page open now: it has locked, or gone home. Not someone
  // the marshal seated, who never had one. The marshal may want to take the seat away before
  // a game is started that would wait for it.
  bool away(int seat) const { return has(seat) && seats_[seat].token != 0 && !present(seat); }
  // Gives up every seat. Only for when no phone is counted, so none is left in a seat.
  void empty() {
    seats_.clear();
    faces::clear(board_);
    watching_.clear();
    displayed_.clear();
    knob_name_ = unnamed_knob;
    forget_role();
    tell_tables();  // The big screens.
  }
  const std::string &knob_name() const { return knob_name_; }

  // Whether a controller is connected now, for the marshal's choice of them.
  void pad_seen(int controller, bool connected) {
    if (controller < 0 || controller >= pads || pads_[controller] == connected) return;
    pads_[controller] = connected;
    tell_tables();
  }

  // The marshal's seat, and the seat that has asked to be the marshal and waits for the knob
  // to agree. Either may be nobody.
  // The knob's answer to whoever is asking (role.h).
  void answer(bool agreed) {
    if (Role::answer(agreed)) tell_tables();
  }
  // The time in Role::due() has come: an asking lapses, or the knob is to decide it.
  void time_passed() {
    Role::time_passed();
    tell_tables();
  }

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

  // A break is asked for, by a seat or, with `nobody`, by whoever holds the knob
  // (Console::pause()). It stands until a go-ahead is given, which is resume().
  void pause(int by) {
    if (paused_) return;
    paused_ = true, pauser_ = by;
    board_.log((has(by) ? seats_[by].name : knob_name_) + " asked for a break");
    tell_tables();
  }
  bool paused() const { return paused_; }
  void resume() {
    if (std::exchange(paused_, false)) tell_tables();
  }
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
  // The marshal asked for the game to be abandoned since this was last asked.
  bool take_abandon() { return std::exchange(abandon_, false); }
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
    paused_ = false;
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

  // Something for every page that is open, whoever it is.
  void everyone(const std::string &json) {
    for (const auto &[phone, seat] : phones_) board_.send(phone, json);
  }

  // Console::nudge(): from whoever holds the knob, who may nudge as often as they like.
  void nudge(int seat) {
    if (has(seat)) nudged(seat, nobody, static_cast<int>(board_.random() % 64));
  }

  // Events::joined(), said() and gone(), with the game that is running.
  void joined(int phone) { phones_[phone] = unknown; }

  void gone(int phone) {
    const auto found = phones_.find(phone);
    if (found == phones_.end()) return;
    const int seat = found->second;
    phones_.erase(found);
    if (seat == marshal_ && !present(seat)) marshal_left();
    overrule();  // Fewer are at the table for an asking to need.
    // Who is away has changed, or who a go-ahead waits for, or who gives it, or whether there
    // is a big screen.
    if (has(seat) || awaited() || seat == display) tell_tables();
  }

  void said(int phone, std::string_view message, Game &game) {
    const auto found = phones_.find(phone);
    if (found == phones_.end()) return;
    const size_t space = std::min(message.find(' '), message.size());
    const std::string_view word = message.substr(0, space), rest = message.substr(std::min(space + 1, message.size()));

    if (word == "hello" || word == "display") {
      found->second = word == "display" ? display : seat_with(rest);
      // Who is away has changed, or who a go-ahead waits for, or who gives it, or whether
      // there is a big screen.
      if (has(found->second) || awaited() || found->second == display) tell_tables();
      else tell_table(phone);
      tell_game(phone);
      tell_leaderboard(phone);
    } else if (word == "ready") {
      if (!has(found->second) || seats_[found->second].ready == (rest == "1")) return;
      seats_[found->second].ready = rest == "1";
      tell_tables();
    } else if (word == "pause") {
      if (has(found->second)) pause(found->second);
    } else if (word == "join") {
      join(phone, rest, game);
    } else if (word == "marshal") {
      if (ask(found->second, words::number(rest, found->second))) tell_tables();
    } else if (word == "support") {
      if (support(found->second)) tell_tables();
    } else if (word == "age") {
      set_age(found->second, rest);
    } else if (word == "selfie") {
      selfie(phone, found->second, rest);
    } else if (word == "shout" || word == "think") {
      shout(found->second, word == "think", rest);
    } else if (word == "knob" || word == "seat" || word == "rename" || word == "unseat" || word == "codes" || word == "abandon" || word == "go" || word == "back" || word == "pad") {
      // What only the marshal may say.
      if (!has(found->second) || found->second != marshal_) return board_.log("Only the marshal may say \"" + std::string(word) + "\"");
      if (word == "knob") name_knob(rest);
      else if (word == "seat") seat_someone(phone, rest, game);
      else if (word == "rename") rename(phone, rest);
      else if (word == "unseat") unseat(rest, game);
      else if (word == "codes") codes_ = true;
      else if (word == "abandon") abandon_ = true;
      else if (word == "pad") give_pad(rest);
      else (word == "go" ? go_ : back_) = true;
    } else if (word == "nudge") {
      int to = nobody, line = 0;
      words::numbers(rest, to, line);
      const int from = found->second;
      if (has(from) && has(to) && to != from && board_.now() >= seats_[to].rested_at) nudged(to, from, line);
    } else if (word == "game") {
      if (has(found->second)) game.said(found->second, rest);
    } else {
      board_.log("A phone said something the table doesn't know: " + std::string(message.substr(0, 40)));
    }
  }

 private:
  static constexpr int unknown = -3;  // A phone that hasn't said hello yet.

  // The go-ahead a game waits for, and whether it can be taken back a step.
  struct Gate {
    std::string what;       // What it is for, as the marshal's button says it. Empty if none is awaited.
    bool everyone = false;  // Everyone is asked to say they are ready first.
    bool back = false;      // The game can go back a step from here.
    bool warned = false;    // It was given too soon once, so the next giving goes.
  };

  void join(int phone, std::string_view name, Game &game) {
    if (phones_.at(phone) == display) return refuse(phone, name, "a big screen takes no seat");
    int seat = nobody;
    for (int other = 0; other < seats(); ++other)
      if (words::same(seats_[other].name, name)) seat = other;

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
    if (name.empty() || words::letters(name) > longest_name || !words::utf8(name) || seats() == capacity) {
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

  void name_knob(std::string_view name) {
    name = words::trimmed(name);
    if (words::letters(name) > longest_name || !words::utf8(name)) return board_.log("The knob's holder was not named: the table won't have that name");

    knob_name_ = name.empty() ? std::string(unnamed_knob) : std::string(name);
    board_.log(seats_[marshal_].name + " says " + knob_name_ + " is holding the knob");
    tell_tables();
  }

  void seat_someone(int phone, std::string_view name, Game &game) {
    name = words::trimmed(name);
    if (taken(name, nobody)) return refuse(phone, name, "that name is at the table already");

    const char *why = "";
    const int seat = sit(name, game, why);
    if (seat == nobody) return refuse(phone, name, why);
    board_.log(seats_[marshal_].name + " gave " + seats_[seat].name + " seat " + std::to_string(seat) + ", with no phone");
    tell_tables();
  }

  void rename(int phone, std::string_view said) {
    const int seat = words::number(said, nobody);
    const std::string_view name = words::trimmed(said.substr(std::min(said.find(' '), said.size())));
    if (!has(seat) || name.empty() || words::letters(name) > longest_name || !words::utf8(name) || taken(name, seat)) return refuse(phone, name, "the table won't have that name for a seat");

    board_.log(seats_[marshal_].name + " renamed " + seats_[seat].name + " as " + std::string(name));
    seats_[seat].name = name;
    renamed_ = seat;
    tell_tables();
  }

  // Takes a seat away. The seats after it move down by one, and so do the phones in them,
  // which is why the game is asked: one that is running has the old numbers.
  void unseat(std::string_view said, Game &game) {
    const int seat = words::number(said, nobody);
    if (!has(seat)) return board_.log("No seat was taken away: there is no such seat");
    if (!game.unseated(seat)) return board_.log(seats_[seat].name + " keeps their seat: the game won't give one up now");

    board_.log(seats_[marshal_].name + " took " + seats_[seat].name + "'s seat away");
    const std::string face = seats_[seat].face;
    seats_.erase(seats_.begin() + seat);
    forget_face(face);
    const auto moved = [seat](int &its) { its = its == seat ? nobody : its > seat ? its - 1 : its; };
    std::vector<int> ousted;
    for (auto &[phone, its] : phones_) {
      if (its == seat) ousted.push_back(phone);
      moved(its);
    }
    role_moved(seat);
    unseated_ = seat;
    tell_tables();
    for (const int phone : ousted) tell_game(phone);  // What a phone with no seat is shown.
  }

  void give_pad(std::string_view said) {
    int seat = nobody, controller = nobody;
    words::numbers(said, seat, controller);
    if (!has(seat) || controller < nobody || controller >= pads) return board_.log("No controller was given: " + std::string(said.substr(0, 20)));
    for (Seat &other : seats_)
      if (other.pad == controller) other.pad = nobody;
    seats_[seat].pad = controller;
    board_.log(controller == nobody ? seats_[seat].name + " has no controller now" : seats_[seat].name + " has controller " + std::to_string(controller + 1));
    tell_tables();
  }

  // Someone sends a picture of themselves, or the marshal sends or takes away anyone's. The
  // phone that sent a picture is told whether it was kept, before everyone is told the table.
  void selfie(int phone, int from, std::string_view said) {
    const int seat = words::number(said, nobody);
    if (!has(seat) || !has(from) || (from != seat && from != marshal_)) return board_.log("A selfie was not taken: it is the seat's own to send, or the marshal's");

    const std::string_view pictures = words::trimmed(said.substr(std::min(said.find(' '), said.size())));
    const std::string_view picture = pictures.substr(0, pictures.find(' '));
    const std::string_view larger = words::trimmed(pictures.substr(picture.size()));
    const std::string face = picture.empty() ? "" : faces::keep(board_, picture);
    if (!picture.empty()) board_.send(phone, face.empty() ? "{\"selfie\":false}" : "{\"selfie\":true}");
    if (face.empty() && !picture.empty()) return;
    // Before anyone is told the selfie's name, so a big screen that asks for the larger finds it.
    if (!larger.empty()) faces::keep_large(board_, face, larger);

    board_.log(seats_[seat].name + (face.empty() ? "'s selfie was taken away" : " has a selfie") + (from == seat ? "" : ", by " + seats_[from].name));
    forget_face(std::exchange(seats_[seat].face, face));
    tell_tables();
  }

  // Someone says or thinks something for the room. It goes to the big screens as it comes and
  // is never kept, so a big screen that loads later doesn't show an old one.
  void shout(int seat, bool thought, std::string_view said) {
    std::string_view words = words::trimmed(said);
    if (!has(seat) || words.empty() || !words::utf8(words) || board_.now() < seats_[seat].shout_rested_at) return;
    // Cut at the start of the character after the last that fits.
    size_t letters = 0, fits = 0;
    while (fits < words.size() && (letters += (words[fits] & 0xC0) != 0x80) <= longest_shout) ++fits;
    words = words.substr(0, fits);

    seats_[seat].shout_rested_at = board_.now() + nudge_rest_ms;
    tell_screens("{\"said\":{\"seat\":" + std::to_string(seat) + ",\"think\":" + (thought ? "true" : "false") + ",\"words\":" + quoted(words) + "}}");
  }

  void tell_screens(const std::string &json) {
    for (const auto &[phone, its] : phones_)
      if (its == display) board_.send(phone, json);
  }

  // Takes a picture off the card once no seat has it. Two seats may have the very same one.
  void forget_face(const std::string &face) {
    if (!face.empty() && std::none_of(seats_.begin(), seats_.end(), [&](const Seat &one) { return one.face == face; })) faces::forget(board_, face);
  }

  // Someone says how old they are, or the marshal says it for them.
  void set_age(int from, std::string_view said) {
    int seat = nobody, years = -1;
    words::numbers(said, seat, years);
    if (!has(seat) || (from != seat && from != marshal_) || !has(from) || years < 0 || years > oldest) return board_.log("An age was not taken: " + std::string(said.substr(0, 20)));

    seats_[seat].age = years;
    board_.log(seats_[seat].name + (years ? " is " + std::to_string(years) : " has no age now"));
    tell_tables();
  }

  void tell_tables() {
    for (const auto &[phone, its] : phones_) tell_table(phone);
    // And the card, if who is at the table has changed.
    std::string now = knob_name_ + "\n" + kept();
    if (now == kept_) return;
    if (!board_.write(kept_path, now)) board_.log("The table couldn't be kept on the card: a restart would lose everyone's seat");
    kept_ = std::move(now);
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
    // The room sees it too: a big screen's lobby draws it as the nudger's shout, in the
    // words of the line (web/kit/Floor.jsx).
    if (has(from)) tell_screens("{\"said\":{\"seat\":" + std::to_string(from) + ",\"nudged\":" + std::to_string(seat) + ",\"line\":" + std::to_string(line) + "}}");
  }

  // A phone's place at the table. The names are these because the Yule page was written to them.
  //   page    the page it should be showing
  //   count   how many seats are taken, and `table` their names in seat order
  //   you     its seat, or -1, and `name` its name
  //   knob    the name of whoever holds the knob
  //   marshal the marshal's seat, and `asking` the seat waiting for the knob to agree. -1 if nobody.
  //   ages, faces, pads   a list for each seat (seats.h), each only if any seat has one.
  //   away    the seats whose phone has no page open now, if there are any.
  //   screens how many big screens there are, if there are any.
  //   controllers  whether each controller is connected, once one has been.
  //   gate    the go-ahead the game waits for, if it waits for one or can go back: what it is
  //           for, whether everyone is asked to be ready, the seats still waited for, whether
  //           it was given too soon and takes giving again, whether a tap on the knob gives it
  //           because no marshal is there to, and whether the game can go back a step.
  //   pause   who asked for a break that the game has yet to take, a seat or -1 for whoever
  //           holds the knob. Only while one is asked for.
  //   nudge   how many nudges its seat has had, `nudger` who sent the last, and `taunt` the
  //           number that came with it. Only for a phone with a seat.
  void tell_table(int phone) {
    const int seat = std::max(phones_.at(phone), nobody);  // A big screen is told it has no seat.
    std::string json = "{\"table\":{\"page\":" + quoted(page_) + ",\"count\":" + std::to_string(seats()) + ",\"you\":" +
                       std::to_string(seat) + ",\"name\":" + quoted(name(seat)) + ",\"knob\":" + quoted(knob_name_) + ",\"marshal\":" + std::to_string(marshal_) +
                       ",\"asking\":" + std::to_string(asking_) + ",\"table\":[";
    // Who decides an asking while there is a marshal (role.h), how many more of the table must
    // back it to overrule them, and whether this seat has.
    const char *by = knob_decides() ? "knob" : present(marshal_) ? "marshal" : "wait";
    const std::string ask = !has(asking_) || !has(marshal_) ? "" : std::string(",\"ask\":{\"by\":\"") + by + "\",\"short\":" + std::to_string(short_of()) + ",\"backed\":" + (backs(seat) ? "true" : "false") + "}";
    for (int other = 0; other < seats(); ++other) json += (other ? "," : "") + quoted(seats_[other].name);
    json += "]" + ask;
    json += lists();
    std::string gone;
    for (int other = 0; other < seats(); ++other)
      if (away(other)) gone += (gone.empty() ? "" : ",") + std::to_string(other);
    if (!gone.empty()) json += ",\"away\":[" + gone + "]";
    if (big_screens() > 0) json += ",\"screens\":" + std::to_string(big_screens());
    if (std::count(pads_.begin(), pads_.end(), true)) {
      json += ",\"controllers\":[";
      for (int pad = 0; pad < pads; ++pad) json += std::string(pad ? "," : "") + (pads_[pad] ? "true" : "false");
      json += "]";
    }
    if (awaited() || gate_.back) {
      json += ",\"gate\":{\"what\":" + quoted(gate_.what) + ",\"everyone\":" + (gate_.everyone ? "true" : "false") + ",\"waiting\":[";
      for (const int late : waiting()) json += (json.back() == '[' ? "" : ",") + std::to_string(late);
      json += std::string("],\"warned\":") + (gate_.warned ? "true" : "false") + ",\"knob\":" + (marshalled() ? "false" : "true") +
              ",\"back\":" + (gate_.back ? "true" : "false") + "}";
    }
    if (paused_) json += ",\"pause\":" + std::to_string(pauser_);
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

  std::string page_;
  std::string watching_;       // What the game last told the phones with no seat.
  std::string displayed_;      // And the big screens, if anything.
  std::string knob_name_ = unnamed_knob;
  bool codes_ = false;         // The marshal asked for the joining codes.
  bool abandon_ = false;       // The marshal asked for the game to be abandoned.
  int unseated_ = nobody;      // The seat the marshal took away, until the engine has heard.
  int renamed_ = nobody;       // And the seat it renamed.
  Gate gate_;
  bool paused_ = false;  // A break is asked for, and `pauser_` asked: a seat, or nobody for the knob's holder.
  int pauser_ = nobody;
  std::array<bool, pads> pads_{};  // The controllers connected now.
  bool go_ = false, back_ = false;  // The marshal gave the go-ahead, or asked for a step back.
  std::string leaderboard_;    // The scores as the phones were last told them, or nothing yet.
  std::string kept_;           // The table as the card has it (kept_path).
};

}  // namespace engine
