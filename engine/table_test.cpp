// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the table does (table.h), with phones played on the fake board and a game that only
// writes down what it is told. Prints nothing and exits 0 when it passes. Run it with
// tools/test.
#undef NDEBUG
#include <cassert>
#include "fake_board.h"
#include "table.h"

using namespace engine;

namespace {

#include "table/room.h"

void a_phone_with_no_seat_is_told_who_is_at_the_table() {
  Room room;
  const int phone = room.phone();
  assert(room.count(phone) == 1);
  assert(room.last(phone) == R"({"table":{"page":"","count":0,"you":-1,"name":"","knob":"The Knob","marshal":-1,"asking":-1,"table":[]}})");
}

void joining_takes_a_seat_and_tells_everyone() {
  Room room;
  const int watcher = room.phone();
  const int rowan = room.player("Rowan");

  // The joiner gets its token, its place, and what the game told its seat.
  assert(room.table.seats() == 1 && room.table.name(0) == "Rowan" && room.game.heard == "seated0 ");
  const auto &sent = room.board.sent.at(rowan);
  assert(sent.size() == 4);
  assert(sent[1] == R"({"token":"00000001"})");
  assert(sent[2] == R"({"table":{"page":"","count":1,"you":0,"name":"Rowan","knob":"The Knob","marshal":-1,"asking":-1,"table":["Rowan"],"nudge":0,"nudger":"The quizmaster","taunt":0}})");
  assert(sent[3] == R"({"game":{"hello":0}})");

  // The phone with no seat sees the table change, and is told nothing by the game.
  assert(room.count(watcher) == 2);
  assert(room.last(watcher) == R"({"table":{"page":"","count":1,"you":-1,"name":"","knob":"The Knob","marshal":-1,"asking":-1,"table":["Rowan"]}})");

  // A name with a quote and a backslash in it is still good JSON.
  const int awkward = room.player("Ann \"A\\B\" Lee");
  assert(room.sent(awkward, R"({"table":{"page":"","count":2,"you":1,"name":"Ann \"A\\B\" Lee","knob":"The Knob","marshal":-1,"asking":-1,"table":["Rowan","Ann \"A\\B\" Lee"],"nudge":0,"nudger":"The quizmaster","taunt":0}})"));
}

void a_page_loaded_again_is_the_same_player() {
  Room room;
  const int first = room.player("Rowan");
  room.board.disconnect(first);

  // The new connection says its token, and has its seat and what the game last told it.
  const int again = room.phone("00000001");
  assert(room.count(again) == 2 && room.table.seats() == 1);
  assert(room.sent(again, R"({"game":{"hello":0}})"));
  assert(room.last(again).empty() == false && room.board.sent.at(again)[0].find("\"you\":0") != std::string::npos);

  // Two pages open with one token are both that player, as two tabs were in the prototype.
  const int second = room.phone("00000001");
  room.table.tell(0, "{\"turn\":1}");
  assert(room.last(again) == R"({"game":{"turn":1}})" && room.last(second) == R"({"game":{"turn":1}})");

  // A token nobody has is nobody.
  const int stranger = room.phone("deadbeef");
  assert(room.board.sent.at(stranger)[0].find("\"you\":-1") != std::string::npos);
  assert(room.game.heard == "seated0 ");
}

void a_name_at_the_table_takes_its_seat_back() {
  Room room;
  const int lost = room.player("Rowan");
  room.player("Hazel");
  room.game.heard.clear();

  // Typed differently, on a phone that has never been here. It is not a new player.
  const size_t before = room.count(lost);
  const int back = room.player("rowan");
  assert(room.table.seats() == 2 && room.table.name(0) == "Rowan" && room.game.heard.empty());
  assert(room.sent(back, R"({"token":"00000003"})"));
  assert(room.sent(back, R"({"game":{"hello":0}})"));

  // The phone that had the seat is signed out, and its old token is nobody's.
  assert(room.sent(lost, R"({"table":{"page":"","count":2,"you":-1,"name":"","knob":"The Knob","marshal":-1,"asking":-1,"table":["Rowan","Hazel"]}})", before));
  const int old = room.phone("00000001");
  assert(room.board.sent.at(old)[0].find("\"you\":-1") != std::string::npos);

  // What the game says to the seat now reaches the phone that took it back, and only that one.
  const size_t lost_count = room.count(lost);
  room.table.tell(0, "{\"turn\":2}");
  assert(room.last(back) == R"({"game":{"turn":2}})" && room.count(lost) == lost_count);
}

void a_join_can_be_refused() {
  Room room;
  const auto refused = [&](const std::string &name) {
    const int phone = room.player(name);
    return room.last(phone) == R"({"refused":true})";
  };
  assert(refused(""));
  assert(refused(std::string(Table::longest_name + 1, 'x')));
  assert(refused("Bad\xff"));          // Not UTF-8.
  assert(refused("Cut \xe2\x82"));     // UTF-8 that breaks off.
  assert(room.table.seats() == 0 && room.game.heard.empty());

  // The game has the last word, and a seat it refuses is not left behind.
  room.game.refuses = "Latecomer";
  assert(refused("Latecomer") && room.table.seats() == 0);

  // Twelve seats, with names of the longest length, and no thirteenth. The length is in
  // characters: sixteen accented letters are thirty-two bytes, and are seated.
  std::string accented;
  for (size_t letter = 0; letter < Table::longest_name; ++letter) accented += "\xc3\xab";
  assert(!refused(accented) && refused(accented + "\xc3\xab"));
  for (int seat = 1; seat < Table::capacity; ++seat) assert(!refused(std::string(Table::longest_name - 1, 'x') + static_cast<char>('a' + seat)));
  assert(room.table.seats() == 12 && refused("Thirteenth") && room.table.seats() == 12);
}

void a_nudge_reaches_its_victim_and_then_rests() {
  Room room;
  const int rowan = room.player("Rowan"), hazel = room.player("Hazel"), watcher = room.phone();
  const size_t before = room.count(hazel);

  room.board.say(rowan, "nudge 1 7");
  assert(room.count(hazel) == before + 1);
  assert(room.last(hazel) == R"({"table":{"page":"","count":2,"you":1,"name":"Hazel","knob":"The Knob","marshal":-1,"asking":-1,"table":["Rowan","Hazel"],"nudge":1,"nudger":"Rowan","taunt":7}})");

  // One nudge in two seconds for each victim, from the phones.
  room.board.say(rowan, "nudge 1 8");
  room.board.advance(Table::nudge_rest_ms - 1);
  room.board.say(rowan, "nudge 1 8");
  assert(room.count(hazel) == before + 1);
  room.board.advance(1);
  room.board.say(rowan, "nudge 1 8");
  assert(room.count(hazel) == before + 2 && room.last(hazel).find("\"nudge\":2,\"nudger\":\"Rowan\",\"taunt\":8") != std::string::npos);

  // Nobody nudges themselves, a seat that isn't there, or anyone at all without a seat.
  room.board.advance(5000);
  const size_t rowans = room.count(rowan);
  room.board.say(rowan, "nudge 0 1");
  room.board.say(rowan, "nudge 5 1");
  room.board.say(rowan, "nudge");
  room.board.say(watcher, "nudge 1 1");
  assert(room.count(rowan) == rowans && room.count(hazel) == before + 2);

  // Whoever holds the knob nudges through the game, as often as they like.
  room.table.nudge(1);
  room.table.nudge(1);
  assert(room.count(hazel) == before + 4 && room.last(hazel).find("\"nudge\":4,\"nudger\":\"The quizmaster\"") != std::string::npos);
}

void the_game_tells_seats_and_hears_from_them() {
  Room room;
  const int rowan = room.player("Rowan"), watcher = room.phone();
  room.game.heard.clear();

  // A phone is not told the same thing twice.
  const size_t before = room.count(rowan);
  room.table.tell(0, "{\"phase\":\"lobby\"}");
  room.table.tell(0, "{\"phase\":\"lobby\"}");
  assert(room.count(rowan) == before + 1 && room.last(rowan) == R"({"game":{"phase":"lobby"}})");

  // Seat -1 is every phone with no seat, and one that connects later is told too.
  room.table.tell(Table::nobody, "{\"phase\":\"watching\"}");
  assert(room.last(watcher) == R"({"game":{"phase":"watching"}})" && room.count(rowan) == before + 1);
  const int late = room.phone();
  assert(room.last(late) == R"({"game":{"phase":"watching"}})");
  room.table.tell(5, "{}");  // No such seat: nothing happens.

  // What a seated phone says to the game arrives with its seat. A phone with no seat is not heard.
  room.board.say(rowan, "game vote 2");
  room.board.say(rowan, "game");
  room.board.say(watcher, "game vote 0");
  room.board.say(rowan, "gibberish");
  assert(room.game.heard == "0:vote 2 0: ");
  assert(room.board.logged.back() == "A phone said something the table doesn't know: gibberish");

  // A phone that has gone is not sent to, and one that never said hello is nobody.
  room.board.disconnect(rowan);
  room.table.tell(0, "{\"phase\":\"gone\"}");
  const int silent = room.board.connect();
  room.board.say(silent, "game vote 1");
  assert(room.game.heard == "0:vote 2 0: " && room.count(silent) == 0);
}

void a_change_of_page_is_told_and_starts_afresh() {
  Room room;
  const int rowan = room.player("Rowan"), watcher = room.phone();
  room.table.tell(Table::nobody, "{\"old\":true}");

  room.table.page("yule");
  assert(room.last(rowan).find("{\"table\":{\"page\":\"yule\",") == 0 && room.last(watcher).find("{\"table\":{\"page\":\"yule\",") == 0);

  // What the last game said is not passed on to a phone that connects to the new one.
  const int again = room.phone("00000001"), late = room.phone();
  assert(room.count(again) == 1 && room.count(late) == 1);
  assert(room.table.seats() == 1);  // The table keeps its seats.
}

void a_big_screen_watches_and_is_nobody() {
  Room room;
  const int rowan = room.player("Rowan");
  room.table.tell(Table::nobody, R"({"for":"watchers"})");

  // It is told the table, with no seat, and what the phones with no seat are told.
  const int screen = room.board.connect();
  room.board.say(screen, "display");
  assert(room.board.sent.at(screen)[0] == R"({"table":{"page":"","count":1,"you":-1,"name":"","knob":"The Knob","marshal":-1,"asking":-1,"table":["Rowan"],"screens":1}})");
  assert(room.last(screen) == R"({"game":{"for":"watchers"}})");
  room.table.tell(Table::nobody, R"({"for":"watchers still"})");
  assert(room.last(screen) == R"({"game":{"for":"watchers still"}})");

  // It is not one of the phones with a page open, and nor is a phone that hasn't said hello.
  room.board.connect();
  assert(room.table.phones() == 1);

  // It takes no seat, nudges nobody, and the game doesn't hear it.
  room.board.say(screen, "join Telly");
  assert(room.last(screen) == R"({"refused":true})" && room.table.seats() == 1);
  const size_t before = room.count(rowan);
  room.board.say(screen, "nudge 0 1");
  room.board.say(screen, "game hello");
  assert(room.count(rowan) == before && room.game.heard == "seated0 ");

  // Once the game tells the big screens something, that is theirs, and the watchers' isn't.
  const int watcher = room.phone();
  room.table.tell(Table::display, R"({"for":"screens"})");
  assert(room.last(screen) == R"({"game":{"for":"screens"}})" && room.last(watcher) == R"({"game":{"for":"watchers still"}})");
  room.table.tell(Table::nobody, R"({"for":"watchers again"})");
  assert(room.last(screen) == R"({"game":{"for":"screens"}})" && room.last(watcher) == R"({"game":{"for":"watchers again"}})");

  // A big screen that connects later is told the same, and is told when someone sits down.
  const int second = room.board.connect();
  room.board.say(second, "display");
  assert(room.last(second) == R"({"game":{"for":"screens"}})");
  room.player("Hazel");
  assert(room.sent(second, R"({"table":{"page":"","count":2,"you":-1,"name":"","knob":"The Knob","marshal":-1,"asking":-1,"table":["Rowan","Hazel"],"screens":2}})"));

  // A new page starts the big screens afresh, with the watchers'.
  room.table.page("yule");
  room.table.tell(Table::nobody, R"({"for":"the new page"})");
  assert(room.last(screen) == R"({"game":{"for":"the new page"}})");
}

void the_table_says_whose_page_is_closed() {
  Room room;
  const int rowan = room.marshal("Rowan"), hazel = room.player("Hazel");
  room.board.say(rowan, "seat Pip");
  assert(!room.table.away(0) && !room.table.away(1) && !room.table.away(2) && room.table.unnamed() == 0);
  assert(room.last(rowan).find("\"away\"") == std::string::npos && room.last(rowan).find("\"phoneless\":[2]") != std::string::npos);

  // A page open with no name given is counted, and is nobody's seat.
  const int looking = room.board.connect();
  room.board.say(looking, "hello");
  assert(room.table.unnamed() == 1);

  // Hazel's phone locks: everyone is told her page is closed. Pip never had a phone, so is
  // not away.
  room.board.disconnect(hazel);
  assert(room.table.away(1) && !room.table.away(2) && !room.table.away(9));
  assert(room.last(rowan).find(R"("away":[1])") != std::string::npos);

  // She comes back, and everyone is told that too.
  room.player("Hazel");
  assert(!room.table.away(1) && room.last(rowan).find("\"away\"") == std::string::npos);
}

void a_seat_may_have_an_age() {
  Room room;
  const int rowan = room.marshal("Rowan"), hazel = room.player("Hazel");
  assert(room.table.age(1) == 0 && room.last(hazel).find("ages") == std::string::npos);

  // Someone says their own, and the marshal may say anyone's. Everyone is told.
  room.board.say(hazel, "age 1 9");
  assert(room.table.age(1) == 9 && room.last(rowan).find(R"("table":["Rowan","Hazel"],"ages":[0,9])") != std::string::npos);
  room.board.say(hazel, "age 0 40");
  room.board.say(hazel, "age 1 121");
  room.board.say(hazel, "age 1 -3");
  room.board.say(hazel, "age 5 9");
  room.board.say(hazel, "age 1");
  assert(room.table.age(0) == 0 && room.table.age(1) == 9);
  room.board.say(rowan, "age 1 0");
  assert(room.table.age(1) == 0 && room.last(hazel).find("ages") == std::string::npos);
}

void the_table_comes_back_after_a_restart() {
  Room room;
  const int rowan = room.player("Rowan"), hazel = room.marshal("Hazel");
  room.board.say(hazel, "seat Pip");
  room.board.say(hazel, "knob Grandma Jo");
  room.board.say(rowan, "age 0 9");

  // The knob restarts: a new table on the same card. Everyone has their seat, name and age,
  // whoever holds the knob is still named, and nobody is the marshal until the knob agrees.
  Table again(room.board);
  assert(again.seats() == 3 && again.name(0) == "Rowan" && again.name(1) == "Hazel" && again.name(2) == "Pip" && again.age(0) == 9);
  assert(again.knob_name() == "Grandma Jo" && again.marshal() == Table::nobody && again.away(0) && !again.away(2));

  // A table that has emptied stays empty, and a file cut short by the power going gives the
  // seats that were whole.
  room.table.empty();
  assert(Table(room.board).seats() == 0);
  const std::string cut = "The Knob\n0000002a 0 - Ash\n0000002b 7 - Fe";
  room.board.files[Table::kept_path] = std::vector<uint8_t>(cut.begin(), cut.end());
  Table torn(room.board);
  assert(torn.seats() == 1 && torn.name(0) == "Ash");
}

// The smallest thing the table takes for a JPEG, as base64, and the name its file is given.
const char jpeg[] = "/9j/4AAQ", other_jpeg[] = "/9j/2wBD";

// A phone may send the same picture larger, for a big screen's lobby. It is kept beside the
// selfie, under its name, and goes when the selfie goes.
void a_selfie_may_come_with_a_larger_one() {
  Room room;
  const int ash = room.player("Ash");
  room.board.say(ash, std::string("selfie 0 ") + jpeg + " " + other_jpeg);
  std::vector<std::string> kept = room.board.list(faces_folder);
  if (kept.size() == 2 && kept[0].size() > kept[1].size()) std::swap(kept[0], kept[1]);  // The list is alphabetical.
  assert(kept.size() == 2 && kept[1] == "big-" + kept[0]);
  assert(room.last(ash).find("\"faces\":[\"" + kept[0] + "\"]") != std::string::npos);
  assert(room.board.files.at(std::string(faces_folder) + "/" + kept[1]) == (std::vector<uint8_t>{0xFF, 0xD8, 0xFF, 0xDB, 0x00, 0x43}));

  // A larger one that can't be kept is done without, and the selfie stands.
  room.board.say(ash, std::string("selfie 0 ") + other_jpeg + " aGVsbG8h");
  kept = room.board.list(faces_folder);
  assert(kept.size() == 1 && kept[0].size() == 12);
  assert(room.board.sent.at(ash)[room.count(ash) - 2] == R"({"selfie":true})");

  room.board.say(ash, std::string("selfie 0 ") + jpeg + " " + other_jpeg);
  room.board.say(ash, "selfie 0");
  assert(room.board.list(faces_folder).empty());
}

// A shout or a thought goes to the big screens as it comes, and to nobody else. Pages are
// told a big screen is there, so that they can offer it.
void only_the_marshal_controls_a_screens_voice() {
  Room room;
  const int ash = room.marshal("Ash"), bryn = room.player("Bryn");
  const int screen = room.board.connect(), other = room.board.connect();
  room.board.say(screen, "display");
  room.board.say(other, "display");
  const auto id = std::to_string(screen);
  const auto before = room.count(screen);
  room.board.say(bryn, "voice " + id + " test");
  assert(room.count(screen) == before);
  room.board.say(ash, "voice");
  assert(room.last(screen) == R"({"voice":"list"})" && room.last(other) == room.last(screen));
  const auto replies = room.count(ash), player = room.count(bryn);
  room.board.say(bryn, "voices fake");
  assert(room.count(ash) == replies);
  room.board.say(screen, "voices []");
  assert(room.last(ash) == "{\"screen\":" + id + ",\"voices\":\"[]\"}");
  room.board.say(ash, "voice " + id + " set Alex");
  assert(room.last(screen) == R"({"voice":"set Alex"})" && room.last(other) == R"({"voice":"list"})");
  room.board.say(ash, "voice " + std::to_string(bryn) + " test");
  assert(room.count(bryn) == player);
}

void a_shout_reaches_the_big_screens_and_then_rests() {
  Room room;
  const int ash = room.player("Ash"), bryn = room.player("Bryn");
  assert(room.last(ash).find("\"screens\"") == std::string::npos);
  const int screen = room.board.connect();
  room.board.say(screen, "display");
  assert(room.last(ash).find("\"screens\":1") != std::string::npos);

  const size_t before = room.count(ash);
  room.board.say(bryn, "shout  Whose turn is it? ");
  assert(room.last(screen) == R"({"said":{"seat":1,"think":false,"words":"Whose turn is it?"}})");
  assert(room.count(ash) == before);

  // One in two seconds from a seat, and never more than 40 characters, counted as people count.
  room.board.say(bryn, "think again");
  assert(room.last(screen).find("Whose") != std::string::npos);
  room.board.advance(Table::nudge_rest_ms);
  room.board.say(bryn, "think " + std::string(39, 'a') + "\xC3\xA9" + "bc");
  assert(room.last(screen) == R"({"said":{"seat":1,"think":true,"words":")" + std::string(39, 'a') + "\xC3\xA9" + R"("}})");

  // Someone with no seat says nothing, and a nudge is shown to the room as its giver's.
  const int nobody = room.phone();
  room.board.say(nobody, "shout Hello");
  assert(room.last(screen).find("\"think\":true") != std::string::npos);
  room.board.say(ash, "nudge 1 5");
  assert(room.last(screen) == R"({"said":{"seat":0,"nudged":1,"line":5}})");

  room.board.disconnect(screen);
  assert(room.last(ash).find("\"screens\"") == std::string::npos);
}

void a_seat_may_have_a_selfie() {
  Room room;
  const int ash = room.marshal("Ash"), bryn = room.player("Bryn"), cass = room.player("Cass");
  assert(room.last(bryn).find("\"faces\"") == std::string::npos);  // Nobody has one yet.

  // The phone is told it was kept, and then everyone is told whose it is. It is on the card.
  const size_t before = room.count(bryn);
  room.board.say(bryn, std::string("selfie 1 ") + jpeg);
  assert(room.board.sent.at(bryn)[before] == R"({"selfie":true})");
  const std::vector<std::string> kept = room.board.list(faces_folder);
  assert(kept.size() == 1 && kept[0].size() == 12 && kept[0].substr(8) == ".jpg");
  assert(room.last(ash).find("\"faces\":[\"\",\"" + kept[0] + "\",\"\"]") != std::string::npos);
  assert(room.board.files.at(std::string(faces_folder) + "/" + kept[0]) == (std::vector<uint8_t>{0xFF, 0xD8, 0xFF, 0xE0, 0x00, 0x10}));

  // Only the seat itself or the marshal sends one, and only a JPEG that is not too long.
  room.board.say(cass, std::string("selfie 1 ") + other_jpeg);
  room.board.say(cass, "selfie 1");
  room.board.say(cass, "selfie 2 aGVsbG8h");  // "hello!"
  assert(room.last(cass) == R"({"selfie":false})");
  room.board.say(cass, "selfie 2 not base64!");
  room.board.say(cass, "selfie 2 /9j/" + std::string(faces::longest * 4 / 3 + 8, 'A'));
  assert(room.last(cass) == R"({"selfie":false})" && room.board.list(faces_folder) == kept);

  // A new one takes the old one's place on the card. The marshal may send anyone's, and two
  // seats with the same picture share the file until neither has it.
  room.board.say(bryn, std::string("selfie 1 ") + other_jpeg);
  assert(room.board.list(faces_folder).size() == 1 && room.board.list(faces_folder) != kept);
  room.board.say(ash, std::string("selfie 2 ") + other_jpeg);
  room.board.say(ash, "selfie 1");  // And may take one away.
  assert(room.board.list(faces_folder).size() == 1);
  assert(room.last(bryn).find("\"faces\":[\"\",\"\",\"") != std::string::npos);

  // A seat taken away takes its picture with it, and the seats after it keep theirs.
  room.board.say(ash, std::string("selfie 1 ") + jpeg);
  room.game.gives_up = true;
  room.board.say(ash, "unseat 1");
  assert(room.board.list(faces_folder).size() == 1);
  assert(room.last(ash).find("\"faces\":[\"\",\"") != std::string::npos);

  // A card that can't be written to keeps nothing, and the phone is told.
  room.board.writable = false;
  room.board.say(ash, std::string("selfie 0 ") + jpeg);
  assert(room.last(ash) == R"({"selfie":false})");
  room.board.writable = true;

  // An emptied table leaves no pictures on the card.
  room.table.empty();
  assert(room.board.list(faces_folder).empty());
}

void every_phone_is_told_the_scores() {
  Room room;
  const int rowan = room.player("Rowan");
  const int screen = room.board.connect();
  room.board.say(screen, "display");
  const int silent = room.board.connect();  // It hasn't said hello, so it is told nothing yet.
  const size_t before = room.count(silent);

  room.table.leaderboard(R"({"board":[]})");
  assert(room.last(rowan) == R"({"leaderboard":{"board":[]}})" && room.last(screen) == room.last(rowan) && room.count(silent) == before);
  // A phone that says hello later is told too.
  assert(room.last(room.phone()) == R"({"leaderboard":{"board":[]}})");
}

}  // namespace

int main() {
  the_table_comes_back_after_a_restart();
  the_table_says_whose_page_is_closed();
  a_seat_may_have_an_age();
  a_seat_may_have_a_selfie();
  a_selfie_may_come_with_a_larger_one();
  a_shout_reaches_the_big_screens_and_then_rests();
  only_the_marshal_controls_a_screens_voice();
  every_phone_is_told_the_scores();
  a_phone_with_no_seat_is_told_who_is_at_the_table();
  joining_takes_a_seat_and_tells_everyone();
  a_page_loaded_again_is_the_same_player();
  a_name_at_the_table_takes_its_seat_back();
  a_join_can_be_refused();
  a_nudge_reaches_its_victim_and_then_rests();
  the_game_tells_seats_and_hears_from_them();
  a_change_of_page_is_told_and_starts_afresh();
  a_big_screen_watches_and_is_nobody();
}
