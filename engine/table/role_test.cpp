// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The marshal at the table (table.h, role.h): who gets the role, who may say what with it,
// and what it does to the seats, with phones played on the fake board. The rest of the
// table has its own test (table_test.cpp). Prints nothing and exits 0 when it passes. Run it
// with tools/test.
#undef NDEBUG
#include <cassert>
#include "fake_board.h"
#include "table.h"

using namespace engine;

namespace {

#include "room.h"

void the_marshal_names_whoever_holds_the_knob() {
  Room room;
  const int rowan = room.marshal("Rowan"), hazel = room.player("Hazel");
  assert(room.table.knob_name() == "The Knob");

  // Only the marshal may, and everyone is told.
  room.board.say(hazel, "knob Pip");
  assert(room.table.knob_name() == "The Knob");
  room.board.say(rowan, "knob   Pip  ");
  assert(room.table.knob_name() == "Pip" && room.last(hazel).find(R"("name":"Hazel","knob":"Pip")") != std::string::npos);
  // A name the table wouldn't seat is not taken, and no name takes the naming back.
  room.board.say(rowan, "knob \xff");
  room.board.say(rowan, "knob " + std::string(Table::longest_name + 1, 'x'));
  assert(room.table.knob_name() == "Pip");
  room.board.say(rowan, "knob");
  assert(room.table.knob_name() == "The Knob");

  // The name goes when the table empties.
  room.board.say(rowan, "knob Pip");
  room.table.empty();
  assert(room.table.knob_name() == "The Knob");
}

void the_marshal_seats_people_with_no_phone() {
  Room room;
  const int rowan = room.marshal("Rowan"), hazel = room.player("Hazel");

  // Only the marshal may. The game hears of the seat as of any other.
  room.board.say(hazel, "seat Pip");
  assert(room.table.seats() == 2);
  room.game.heard.clear();
  room.board.say(rowan, "seat   Pip ");
  assert(room.table.seats() == 3 && room.table.name(2) == "Pip" && room.game.heard == "seated2 ");
  assert(room.last(hazel).find(R"("table":["Rowan","Hazel","Pip"])") != std::string::npos);
  assert(room.table.present(0) && !room.table.present(2) && !room.table.present(9));

  // A name already at the table, one the table won't have and one the game won't are refused.
  room.game.refuses = "Nope";
  for (const char *name : {"pip", "", "Nope"}) {
    room.board.say(rowan, std::string("seat ") + name);
    assert(room.table.seats() == 3 && room.last(rowan) == R"({"refused":true})");
  }

  // A phone that joins with the name takes the seat, as it takes any.
  const int pip = room.player("Pip");
  assert(room.table.seats() == 3 && room.table.present(2));
  assert(room.sent(pip, R"({"game":{"hello":2}})"));
}

void the_knob_decides_who_is_the_marshal() {
  Room room;
  const int rowan = room.player("Rowan"), hazel = room.player("Hazel");
  const auto told = [&](int phone, int marshal, int asking) {
    return room.last(phone).find("\"marshal\":" + std::to_string(marshal) + ",\"asking\":" + std::to_string(asking)) != std::string::npos;
  };

  // Being first gets nobody the role. Hazel asks, everyone is told she waits, and one is put
  // to the knob at a time.
  assert(room.table.marshal() == Table::nobody && told(rowan, -1, -1));
  room.board.say(hazel, "marshal");
  assert(room.table.asking() == 1 && room.table.marshal() == Table::nobody && told(rowan, -1, 1));
  room.board.say(rowan, "marshal");
  assert(room.table.asking() == 1);

  // The knob refuses her, and she rests before she may ask again.
  room.table.answer(false);
  assert(room.table.asking() == Table::nobody && room.table.marshal() == Table::nobody && told(hazel, -1, -1));
  room.board.say(hazel, "marshal");
  assert(room.table.asking() == Table::nobody);
  room.board.advance(Table::ask_rest_ms);
  room.board.say(hazel, "marshal");
  room.table.answer(true);
  assert(room.table.marshal() == 1 && told(rowan, 1, -1));

  // Once there is a marshal the role is theirs to give up (role.h). Only the marshal hands
  // it on, only to a seat with a phone in it, and it is done at once with no tap on the knob.
  room.board.say(hazel, "seat Pip");
  room.board.say(rowan, "marshal 1");
  room.board.say(hazel, "marshal 2");
  room.board.say(hazel, "marshal 1");
  room.board.say(hazel, "marshal 9");
  assert(room.table.asking() == Table::nobody && room.table.marshal() == 1);
  room.board.say(hazel, "marshal 0");
  assert(room.table.asking() == Table::nobody && room.table.marshal() == 0 && told(hazel, 0, -1));

  // Anyone may ask for it for themselves, and that goes to the marshal's phone and not to the
  // knob: whoever asks may be the one holding it. The marshal hands it over.
  room.board.say(hazel, "marshal");
  assert(room.table.asking() == 1 && !room.table.knob_decides());
  room.table.answer(true);
  assert(room.table.marshal() == 0 && room.last(rowan).find(R"("ask":{"by":"marshal","short":1,"backed":false})") != std::string::npos);
  room.board.say(rowan, "support");
  assert(room.table.marshal() == 1 && told(rowan, 1, -1) && room.last(rowan).find("\"ask\"") == std::string::npos);

  // Her own page loaded again is still the marshal's. Another phone that takes her seat by
  // typing her name is not: the role is asked for again.
  room.board.say(hazel, "join Hazel");
  assert(room.table.marshal() == 1);
  const int cuckoo = room.phone();
  room.board.say(cuckoo, "join hazel");
  assert(room.table.marshal() == Table::nobody && told(rowan, -1, -1));

  // The role goes when the table empties.
  room.board.say(cuckoo, "marshal");
  room.table.answer(true);
  room.table.empty();
  assert(room.table.marshal() == Table::nobody);
}

void a_marshal_who_wont_is_overruled_and_one_who_has_gone_is_passed_by() {
  Room room;
  const int rowan = room.player("Rowan"), hazel = room.marshal("Hazel"), ash = room.player("Ash"), fern = room.player("Fern");
  const auto told = [&](int phone, const std::string &part) { return room.last(phone).find(part) != std::string::npos; };

  // The table overrules a marshal who won't hand the role over: more than half of the people
  // with a page open, whoever asks among them. Here that is three of four. Nobody counts twice.
  room.board.say(rowan, "marshal");
  room.board.say(rowan, "support");
  room.board.say(ash, "support");
  room.board.say(ash, "support");
  assert(room.table.marshal() == 1 && room.table.asking() == 0);
  assert(told(fern, R"("ask":{"by":"marshal","short":1,"backed":false})") && told(ash, R"("short":1,"backed":true})"));
  room.board.say(fern, "support");
  assert(room.table.marshal() == 0 && room.table.asking() == Table::nobody);

  // An asking that the marshal and the table leave alone lapses after a minute, and whoever
  // asked rests before asking again.
  room.board.say(hazel, "marshal");
  assert(room.table.due() == room.board.now() + Table::ask_lasts_ms);
  room.board.advance(Table::ask_lasts_ms);
  room.table.time_passed();
  assert(room.table.asking() == Table::nobody && room.table.marshal() == 0 && room.table.due() == Board::never);
  room.board.say(hazel, "marshal");
  assert(room.table.asking() == Table::nobody);
  room.board.advance(Table::ask_rest_ms);

  // A marshal whose page has closed has not gone yet: an iPhone's closes when its screen
  // locks. After a minute they have, and the knob decides as it does with no marshal.
  room.board.disconnect(rowan);
  room.board.say(hazel, "marshal");
  assert(room.table.asking() == 1 && !room.table.knob_decides() && told(ash, R"("by":"wait")"));
  room.table.answer(true);
  assert(room.table.marshal() == 0);
  room.board.advance(Table::gone_ms);
  room.table.time_passed();
  assert(room.table.knob_decides() && told(ash, R"("by":"knob")") && room.table.due() == Board::never);
  room.table.answer(true);
  assert(room.table.marshal() == 1);

  // Someone leaving may leave the table with the numbers. Of Hazel, Ash and Fern, two are
  // more than half, and Ash asking with Fern's backing is two.
  room.board.advance(Table::ask_rest_ms);
  const int oak = room.player("Oak");
  room.board.say(ash, "marshal");
  room.board.say(fern, "support");
  assert(room.table.marshal() == 1);
  room.board.disconnect(oak);
  assert(room.table.marshal() == 2);
}

void the_marshal_puts_the_table_right() {
  Room room;
  const int rowan = room.player("Rowan"), hazel = room.marshal("Hazel"), ash = room.player("Ash");

  // A name is put right, by the marshal alone, and not to one that is at the table.
  room.board.say(rowan, "rename 2 Oak");
  room.board.say(hazel, "rename 2 rowan");
  room.board.say(hazel, "rename 2");
  room.board.say(hazel, "rename 7 Oak");
  assert(room.table.name(2) == "Ash" && room.table.take_renamed() == Table::nobody);
  room.board.say(hazel, "rename 2  Ashley ");
  assert(room.table.name(2) == "Ashley" && room.table.take_renamed() == 2);
  assert(room.last(rowan).find(R"("table":["Rowan","Hazel","Ashley"])") != std::string::npos);
  room.board.say(hazel, "rename 1 hazel");  // Its own name, in other letters.
  assert(room.table.name(1) == "hazel");

  // A seat is taken away only if the game gives it up. The seats after it move down, with
  // their phones, and so does the marshal's.
  room.board.say(hazel, "unseat 0");
  assert(room.table.seats() == 3 && room.game.heard.find("unseated0") != std::string::npos);
  room.game.gives_up = true;
  room.board.say(rowan, "unseat 1");
  room.board.say(hazel, "unseat 5");
  assert(room.table.seats() == 3 && room.table.take_unseated() == Table::nobody);
  room.board.say(hazel, "unseat 0");
  assert(room.table.seats() == 2 && room.table.name(0) == "hazel" && room.table.marshal() == 0 && room.table.take_unseated() == 0);
  assert(room.last(rowan).find(R"("you":-1)") != std::string::npos && room.last(ash).find(R"("you":1)") != std::string::npos);
  assert(room.table.present(1) && room.table.phones() == 3);

  // The marshal's own seat may go too, and then nobody is the marshal.
  room.board.say(hazel, "unseat 0");
  assert(room.table.seats() == 1 && room.table.marshal() == Table::nobody && room.table.name(0) == "Ashley");

  // Anyone gives up their own seat, with no marshal needed, unless the game keeps it.
  room.game.gives_up = false;
  room.board.say(ash, "leave");
  assert(room.table.seats() == 1 && room.last(ash) == R"({"refused":true})");
  room.game.gives_up = true;
  room.board.say(rowan, "leave");  // Rowan has no seat to give up.
  assert(room.table.seats() == 1);
  room.board.say(ash, "leave");
  assert(room.table.seats() == 0 && room.table.take_unseated() == 0 && room.board.logged.back() == "Ashley left the table");
  assert(room.last(ash).find(R"("you":-1)") != std::string::npos);
  room.board.say(ash, "join Ashley");
  assert(room.table.seats() == 1);

  // The joining codes are asked for by the marshal alone.
  room.board.say(ash, "codes");
  assert(!room.table.take_codes());
  room.board.say(ash, "marshal");
  room.table.answer(true);
  room.board.say(ash, "codes");
  assert(room.table.take_codes() && !room.table.take_codes());
}

void the_marshal_gives_a_seat_a_controller() {
  Room room;
  const int rowan = room.player("Rowan"), hazel = room.marshal("Hazel");
  room.board.say(hazel, "seat Oak");
  assert(room.last(rowan).find("pads") == std::string::npos);  // Nothing of them until there are any.

  // By the marshal alone, and to one seat at a time.
  room.table.pad_seen(1, true);
  assert(room.last(rowan).find(R"("controllers":[false,true,false,false])") != std::string::npos);
  room.board.say(rowan, "pad 2 1");
  room.board.say(hazel, "pad 7 1");
  room.board.say(hazel, "pad 2 4");
  assert(room.table.seat_with_pad(1) == Table::nobody);
  room.board.say(hazel, "pad 2 1");
  assert(room.table.seat_with_pad(1) == 2);
  room.board.say(hazel, "pad 0 1");
  assert(room.table.seat_with_pad(1) == 0 && room.last(rowan).find(R"("pads":[1,-1,-1])") != std::string::npos);

  // It stays given while it is off, moves down with its seat, and goes back with -1.
  room.table.pad_seen(1, false);
  assert(room.table.seat_with_pad(1) == 0);
  room.game.gives_up = true;
  room.board.say(hazel, "pad 2 3");
  room.board.say(hazel, "unseat 0");
  assert(room.table.seat_with_pad(3) == 1 && room.table.seat_with_pad(1) == Table::nobody);
  room.board.say(hazel, "pad 1 -1");
  assert(room.table.seat_with_pad(3) == Table::nobody);
}

}  // namespace

int main() {
  the_marshal_names_whoever_holds_the_knob();
  the_marshal_seats_people_with_no_phone();
  the_knob_decides_who_is_the_marshal();
  a_marshal_who_wont_is_overruled_and_one_who_has_gone_is_passed_by();
  the_marshal_puts_the_table_right();
  the_marshal_gives_a_seat_a_controller();
}
