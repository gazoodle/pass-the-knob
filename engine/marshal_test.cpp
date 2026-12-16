// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The marshal on the knob: the question the knob asks, the joining codes shown over a game,
// and what the role does to the pick and the medals, played on the fake board. The table has
// its own test of who may say what (table_test.cpp). Prints nothing and exits 0 when it passes.
#include "test_knob.h"

using namespace engine;

namespace {

constexpr Colour question = rgb(10, 22, 58);  // The colour behind the knob's question.

// What the navigator last told a phone.
std::string told(Knob &knob, int phone) {
  const auto &sent = knob.board->sent.at(phone);
  for (auto message = sent.rbegin(); message != sent.rend(); ++message)
    if (message->rfind("{\"game\"", 0) == 0) return *message;
  return "";
}

void a_tap_on_the_knob_makes_the_marshal() {
  Knob knob(at_home, {{"games/alpha.pack", game_pack("Alpha")}});
  const int rowan = knob.player("Rowan"), hazel = knob.player("Hazel");
  knob.board->tap(180, 180);  // The pass-on page, which Hazel's joining brought.
  const Page before = knob.navigator.page();

  // Rowan was first, and that gets him nothing: nobody is told the games.
  assert(told(knob, rowan) == R"({"game":{"picked":null}})");

  // Hazel asks. The knob asks whoever holds it, and a twist refuses: the page under the
  // question has not moved.
  knob.board->say(hazel, "marshal");
  assert(knob.logged("Hazel asks to be the marshal") && knob.pixel(0, 0) == question);
  knob.fits_the_round_screen();
  knob.board->turn(1);
  assert(knob.logged("Hazel was not made the marshal: whoever holds the knob refused") && knob.navigator.page() == before);

  // Rowan asks, and a tap agrees. The marshal is told what may be picked, and nobody else.
  knob.board->say(rowan, "marshal");
  knob.board->touch(Gesture::moving, {180, 180}, {190, 180});  // A drag's movement is no answer.
  assert(!knob.logged("Rowan is the marshal now"));
  knob.board->tap(180, 180);
  assert(knob.logged("Rowan is the marshal now") && knob.navigator.page() == before);
  assert(told(knob, rowan).find(R"("games":[{"name":"alpha")") != std::string::npos);
  assert(told(knob, hazel) == R"({"game":{"picked":null}})");

  // Hazel asks for it instead. With a marshal that is his to answer, on his phone, and the
  // knob's screen is left as it was: whoever asks may be the one holding it (role.h).
  knob.board->advance(Table::ask_rest_ms);  // She was refused, and may ask again after a rest.
  const Frame shown = *knob.board->frame;
  knob.board->say(hazel, "marshal");
  assert(std::count(knob.board->logged.begin(), knob.board->logged.end(), "Hazel asks to be the marshal") == 2 && *knob.board->frame == shown);
  knob.board->say(hazel, "game pick alpha");
  assert(knob.logged("Hazel can't pick the game: only the marshal can"));

  // He hands it over: the games are Hazel's to pick from now.
  knob.board->say(rowan, "support");
  assert(knob.logged("Rowan hands the marshal's role to Hazel"));
  assert(told(knob, hazel).find(R"("games":[)") != std::string::npos && told(knob, rowan) == R"({"game":{"picked":null}})");
  knob.board->say(hazel, "game pick alpha");
  assert(knob.logged("Hazel picked Alpha"));
}

void the_marshal_shows_the_joining_codes() {
  Knob knob(clean);
  const int rowan = knob.player("Rowan"), hazel = knob.player("Hazel");
  knob.board->tap(180, 180);
  knob.make_marshal(rowan);
  const Page before = knob.navigator.page();
  const Frame page = *knob.board->frame;

  // Only the marshal may ask. The Wi-Fi's code comes first, a twist goes to the page's and
  // back, and nothing under them moves. A tap puts the screen back.
  knob.board->say(hazel, "codes");
  assert(*knob.board->frame == page);
  knob.board->say(rowan, "codes");
  assert(knob.logged("Showing the joining codes, because the marshal asked for them") && *knob.board->frame != page);
  knob.fits_the_round_screen();
  const Frame wifi = *knob.board->frame;
  knob.board->turn(1);
  assert(*knob.board->frame != wifi);
  knob.fits_the_round_screen();
  knob.board->turn(-1);
  assert(*knob.board->frame == wifi);
  knob.hold();
  assert(*knob.board->frame == wifi);
  knob.board->tap(180, 180);
  assert(*knob.board->frame == page && knob.navigator.page() == before);

  // On a home network there is one code, and a twist changes nothing.
  Knob home(at_home);
  home.make_marshal(home.player("Rowan"));
  home.board->say(1, "codes");
  const Frame one = *home.board->frame;
  home.board->turn(1);
  assert(*home.board->frame == one);
}

void a_seat_taken_away_keeps_its_medals() {
  Scores scores;
  scores.score(0, "Rowan", 3), scores.score(1, "Hazel", 2), scores.score(2, "Ash", 1);
  scores.scored(true);
  (void)scores.take_changed();

  // Hazel's name is put right, and then Rowan's seat is taken away: Hazel and Ash move down
  // a seat with their medals, and Rowan's stay under his name with no seat.
  scores.renamed(1, "Hazel Wood");
  scores.unseated(0);
  assert(scores.take_changed());
  assert(scores.json().find(R"("evening":[{"who":-4,"name":"Rowan","gold":1,"silver":0,"bronze":0},{"who":0,"name":"Hazel Wood","gold":0,"silver":1,"bronze":0},{"who":1,"name":"Ash","gold":0,"silver":0,"bronze":1}])") != std::string::npos);
}

void the_marshal_takes_a_seat_away_between_games() {
  Knob knob(at_home);
  const int rowan = knob.player("Rowan"), hazel = knob.player("Hazel");
  knob.board->tap(180, 180);
  knob.make_marshal(hazel);

  // The navigator holds no seat by its number, so it gives one up. Rowan's phone has no seat
  // now, and the last seat gone leaves the table empty of players.
  knob.board->say(hazel, "unseat 0");
  assert(knob.logged("Hazel took Rowan's seat away"));
  assert(knob.board->sent.at(rowan)[knob.board->sent.at(rowan).size() - 2].find(R"("count":1,"you":-1)") != std::string::npos);
  knob.board->say(hazel, "unseat 0");
  assert(knob.logged("Hazel took Hazel's seat away") && knob.navigator.page() != Page::passed);
}

}  // namespace

int main() {
  a_tap_on_the_knob_makes_the_marshal();
  the_marshal_shows_the_joining_codes();
  a_seat_taken_away_keeps_its_medals();
  the_marshal_takes_a_seat_away_between_games();
}
