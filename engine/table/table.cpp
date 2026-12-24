// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The table's longer workings (table.h, which says what each does): what a phone says, and
// joining, seating, the marshal's changes, selfies, shouts, nudges and what each phone is told.
#include "../table.h"

namespace engine {

void Table::said(int phone, std::string_view message, Game &game) {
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
  } else if (word == "leave") {
    if (has(found->second)) unseat(found->second, game, phone);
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
  } else if (word == "voices") {
    if (found->second != display || !has(marshal_) || rest.size() > 48 * 1024 || !words::utf8(rest)) return;
    for (const auto &[other, seat] : phones_)
      if (seat == marshal_) board_.send(other, "{\"screen\":" + std::to_string(phone) + ",\"voices\":" + quoted(rest) + "}");
  } else if (word == "knob" || word == "seat" || word == "rename" || word == "unseat" || word == "codes" || word == "abandon" || word == "resume" || word == "steam" || word == "go" || word == "back" || word == "pad" || word == "records" || word == "voice" || word == "practice") {
    // What only the marshal may say.
    if (!has(found->second) || found->second != marshal_) return board_.log("Only the marshal may say \"" + std::string(word) + "\"");
    if (word == "knob") name_knob(rest);
    else if (word == "seat") seat_someone(phone, rest, game);
    else if (word == "rename") rename(phone, rest);
    else if (word == "unseat") unseat(words::number(rest, nobody), game);
    else if (word == "codes") codes_ = true;
    else if (word == "steam") steam_ = true;
    else if (word == "abandon") abandon_ = true;
    else if (word == "resume") resume_ = true;
    else if (word == "practice") practice_ = rest.substr(0, 8);
    else if (word == "pad") give_pad(rest);
    else if (word == "records") records_ = {phone, std::max(0, words::number(rest, 0))};
    else if (word == "voice") {
      if (rest.empty()) return tell_screens("{\"voice\":\"list\"}");
      const auto screen = phones_.find(words::number(rest, -1));
      const auto split = rest.find(' ');
      if (screen != phones_.end() && screen->second == display && split != rest.npos && rest.size() <= 1024 && words::utf8(rest))
        board_.send(screen->first, "{\"voice\":" + quoted(rest.substr(split + 1)) + "}");
    }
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

void Table::join(int phone, std::string_view name, Game &game) {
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

int Table::sit(std::string_view name, Game &game, const char *&why) {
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

void Table::name_knob(std::string_view name) {
  name = words::trimmed(name);
  if (words::letters(name) > longest_name || !words::utf8(name)) return board_.log("The knob's holder was not named: the table won't have that name");

  knob_name_ = name.empty() ? std::string(unnamed_knob) : std::string(name);
  board_.log(seats_[marshal_].name + " says " + knob_name_ + " is holding the knob");
  tell_tables();
}

void Table::seat_someone(int phone, std::string_view name, Game &game) {
  name = words::trimmed(name);
  if (taken(name, nobody)) return refuse(phone, name, "that name is at the table already");

  const char *why = "";
  const int seat = sit(name, game, why);
  if (seat == nobody) return refuse(phone, name, why);
  board_.log(seats_[marshal_].name + " gave " + seats_[seat].name + " seat " + std::to_string(seat) + ", with no phone");
  tell_tables();
}

void Table::rename(int phone, std::string_view said) {
  const int seat = words::number(said, nobody);
  const std::string_view name = words::trimmed(said.substr(std::min(said.find(' '), said.size())));
  if (!has(seat) || name.empty() || words::letters(name) > longest_name || !words::utf8(name) || taken(name, seat)) return refuse(phone, name, "the table won't have that name for a seat");

  board_.log(seats_[marshal_].name + " renamed " + seats_[seat].name + " as " + std::string(name));
  seats_[seat].name = name;
  renamed_ = seat;
  tell_tables();
}

// A seat goes, taken away by the marshal or given up by its own phone, which is `leaver`
// and is told if the game won't have it.
void Table::unseat(int seat, Game &game, int leaver) {
  if (!has(seat)) return board_.log("No seat was taken away: there is no such seat");
  if (!game.unseated(seat)) {
    if (leaver != nobody) board_.send(leaver, "{\"refused\":true}");
    return board_.log(seats_[seat].name + " keeps their seat: the game won't give one up now");
  }

  board_.log(leaver != nobody ? seats_[seat].name + " left the table" : seats_[marshal_].name + " took " + seats_[seat].name + "'s seat away");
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

void Table::give_pad(std::string_view said) {
  int seat = nobody, controller = nobody;
  words::numbers(said, seat, controller);
  if (!has(seat) || controller < nobody || controller >= pads) return board_.log("No controller was given: " + std::string(said.substr(0, 20)));
  for (Seat &other : seats_)
    if (other.pad == controller) other.pad = nobody;
  seats_[seat].pad = controller;
  board_.log(controller == nobody ? seats_[seat].name + " has no controller now" : seats_[seat].name + " has controller " + std::to_string(controller + 1));
  tell_tables();
}

void Table::selfie(int phone, int from, std::string_view said) {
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

void Table::shout(int seat, bool thought, std::string_view said) {
  std::string_view words = words::trimmed(said);
  if (!has(seat) || words.empty() || !words::utf8(words) || board_.now() < seats_[seat].shout_rested_at) return;
  // Cut at the start of the character after the last that fits.
  size_t letters = 0, fits = 0;
  while (fits < words.size() && (letters += (words[fits] & 0xC0) != 0x80) <= longest_shout) ++fits;
  words = words.substr(0, fits);

  seats_[seat].shout_rested_at = board_.now() + nudge_rest_ms;
  tell_screens("{\"said\":{\"seat\":" + std::to_string(seat) + ",\"think\":" + (thought ? "true" : "false") + ",\"words\":" + quoted(words) + "}}");
}

void Table::set_age(int from, std::string_view said) {
  int seat = nobody, years = -1;
  words::numbers(said, seat, years);
  if (!has(seat) || (from != seat && from != marshal_) || !has(from) || years < 0 || years > oldest) return board_.log("An age was not taken: " + std::string(said.substr(0, 20)));

  seats_[seat].age = years;
  board_.log(seats_[seat].name + (years ? " is " + std::to_string(years) : " has no age now"));
  tell_tables();
}

void Table::tell_tables() {
  for (const auto &[phone, its] : phones_) tell_table(phone);
  // And the card, if who is at the table has changed.
  std::string now = knob_name_ + "\n" + kept();
  if (now == kept_) return;
  if (!board_.write(kept_path, now)) board_.log("The table couldn't be kept on the card: a restart would lose everyone's seat");
  kept_ = std::move(now);
}

void Table::nudged(int seat, int from, int line) {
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

void Table::tell_table(int phone) {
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
  std::string phoneless;
  for (int other = 0; other < seats(); ++other)
    if (seats_[other].token == 0) phoneless += (phoneless.empty() ? "" : ",") + std::to_string(other);
  if (!phoneless.empty()) json += ",\"phoneless\":[" + phoneless + "]";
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

}  // namespace engine
