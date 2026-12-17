// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the games level does: a page for each game on the card, played on the fake board through the engine. Prints nothing and
// exits 0 when it passes. Run it with tools/test.
#include "test_knob.h"

using namespace engine;

namespace {

void the_games_open_from_their_page_and_a_hold_goes_back() {
  InGames knob({{"games/alpha.pack", game_pack("Alpha")},
                {"games/beta.pack", game_pack("Beta", {{"description", bytes_of("A game for the test,\nwith a line to wrap\n")}})}});
  assert(knob.logged("Showing Alpha's page, because the games were opened"));
  knob.fits_the_round_screen();

  // A twist moves between the games and never out of them.
  knob.board->turn(-1);
  assert(knob.navigator.page() == Page::game && knob.board->shown == 4);
  knob.board->turn(1);
  assert(knob.logged("Showing Beta's page, because the knob was turned") && knob.board->shown == 5);
  knob.fits_the_round_screen();
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::game && knob.board->shown == 5);

  // A hold goes back up to the round, where a twist moves on, and the games open where they were left.
  knob.hold();
  assert(knob.navigator.page() == Page::directory);
  knob.board->tap(180, 180);
  assert(knob.board->logged.back() == "Showing Beta's page, because the games were opened");
  knob.hold();
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::settings);

  // Someone sitting down while a game's page shows only changes the count on it.
  knob.board->turn(-1);
  knob.board->tap(180, 180);
  const Frame before = *knob.board->frame;
  knob.player("Rowan");
  assert(knob.navigator.page() == Page::game && *knob.board->frame != before);
}

void the_games_follow_the_card() {
  InGames knob({{"games/alpha.pack", game_pack("Alpha")}, {"games/beta.pack", game_pack("Beta")}});
  knob.board->turn(1);

  // A game that arrives ahead of the one showing leaves the page on the same game.
  knob.board->put("games/aardvark.pack", game_pack("Aardvark"));
  assert(knob.navigator.page() == Page::game);
  knob.board->turn(1);
  assert(knob.board->shown == 6);  // Beta is still the last: the twist drew nothing.
  knob.board->turn(-1);
  assert(knob.board->logged.back() == "Showing Alpha's page, because the knob was turned");
}

void the_knob_objects_when_the_table_is_the_wrong_size() {
  InGames knob({{"games/alone.pack", game_pack("Alone", {{"players", bytes_of("0\n")}})},
                {"games/beta.pack", game_pack("Beta", {{"players", bytes_of("2-3\n")}})},
                {"games/vague.pack", game_pack("Vague", {{"players", bytes_of("lots")}})}});
  assert(knob.logged("games/vague.pack says who it is for in a way the knob can't read: lots"));
  const auto started = [&](const char *title) { return knob.logged(std::string("Starting ") + title + ", because its page was tapped"); };

  // Too few: the knob says so before the game starts, and a twist goes back to the game's page.
  knob.board->turn(1);
  knob.board->tap(180, 180);
  assert(knob.navigator.page() == Page::objection && !started("Beta"));
  assert(knob.logged("Objecting to Beta: For 2 to 3 players, and nobody is at the table"));
  knob.fits_the_round_screen();
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::game && knob.board->logged.back() == "Showing Beta's page, because the knob was turned");

  // So does a hold. Someone sitting down changes what the objection says, and once the table
  // is the right size there is nothing left to object to.
  knob.board->tap(180, 180);
  knob.hold();
  assert(knob.navigator.page() == Page::game);
  knob.board->tap(180, 180);
  knob.player("Rowan");
  assert(knob.navigator.page() == Page::objection);
  knob.player("Hazel");
  assert(knob.navigator.page() == Page::game && !started("Beta"));

  // Too many, and the knob objects again. It doesn't prevent: a second tap plays all the same.
  knob.player("Ash");
  knob.player("Bramble");
  knob.board->tap(180, 180);
  assert(knob.logged("Objecting to Beta: For 2 to 3 players, and 4 are at the table") && !started("Beta"));
  knob.board->tap(180, 180);
  assert(started("Beta"));

  // A game for the knob alone suits any table: the rest watch, or take turns. So does one
  // that says nothing the knob can read.
  knob.board->turn(-1);
  knob.board->tap(180, 180);
  assert(started("Alone") && knob.navigator.page() != Page::objection);
  knob.board->turn(1), knob.board->turn(1), knob.board->turn(1);
  knob.board->tap(180, 180);
  assert(started("Vague"));
}

void a_page_with_no_picture_is_given_one() {
  // A picture that is all one green, one that is not a whole screen, and none.
  InGames knob({{"games/art.pack", game_pack("Art", {{"art", std::vector<uint8_t>(picture_bytes / 2 * 2, 0)}})},
                {"games/bad.pack", game_pack("Bad", {{"art", bytes_of("too short")}})},
                {"games/none.pack", game_pack("None")}});
  const uint16_t ground = knob.pixel(0, 0);

  // The pack's picture is behind the page, darkened for the words: black stays black.
  assert(knob.pixel(180, 20) == 0);
  knob.board->turn(1);
  assert(knob.logged("The picture in games/bad.pack is not a whole screen, and is left out"));
  assert(knob.pixel(180, 20) != 0 && knob.pixel(180, 20) != ground);
  knob.fits_the_round_screen();
  knob.board->turn(1);
  assert(knob.pixel(180, 20) != 0 && knob.pixel(180, 20) != ground);

  // The games' own page has one too, and the console's pack can supply it.
  knob.hold();
  assert(knob.pixel(180, 20) != 0 && knob.pixel(180, 20) != ground);
  std::vector<uint8_t> green(picture_bytes);
  for (size_t at = 0; at < green.size(); at += 2) green[at] = 0xE0, green[at + 1] = 0x07;
  knob.board->put("console.pack", make_pack({{"art", green}}));
  assert(knob.pixel(180, 20) == 49 << 5 || knob.pixel(180, 20) == 50 << 5);  // 200 parts in 256 of its 63.
  knob.fits_the_round_screen();
}

void the_games_are_marked_by_dots_in_one_row_then_two_and_then_a_ring() {
  const auto card = [](int games) {
    Knob::Card card;
    for (int game = 0; game < games; ++game) card["games/game" + std::to_string(game) + ".pack"] = game_pack("Game " + std::to_string(game));
    return card;
  };

  // Seven fit as dots, and the first is lit.
  InGames few(card(7));
  assert(few.pixel(180 - 6 * 8, 332) == white && few.pixel(180, 10) != white);

  // Eight are five over three, never an even grid, and read as writing is: the sixth is the
  // first of the lower row.
  InGames eight(card(8));
  assert(eight.pixel(180 - 4 * 8, 326) == white && eight.pixel(180 - 2 * 8, 340) != white && eight.pixel(180, 10) != white);
  for (int twist = 0; twist < 5; ++twist) eight.board->turn(1);
  assert(eight.pixel(180 - 4 * 8, 326) != white && eight.pixel(180 - 2 * 8, 340) == white);
  eight.fits_the_round_screen();

  // Ten are six over four, and twelve seven over five.
  InGames ten(card(10));
  assert(ten.pixel(180 - 5 * 8, 326) == white);
  for (int twist = 0; twist < 6; ++twist) ten.board->turn(1);
  assert(ten.pixel(180 - 5 * 8, 326) != white && ten.pixel(180 - 3 * 8, 340) == white);
  InGames twelve(card(12));
  assert(twelve.pixel(180 - 6 * 8, 326) == white);
  for (int twist = 0; twist < 7; ++twist) twelve.board->turn(1);
  assert(twelve.pixel(180 - 6 * 8, 326) != white && twelve.pixel(180 - 4 * 8, 340) == white);

  // Eleven are six over five, and the last is at the end of the lower row.
  InGames eleven(card(11));
  assert(eleven.pixel(180 - 5 * 8, 326) == white && eleven.pixel(180 + 5 * 8, 326) != white && eleven.pixel(180 + 4 * 8, 340) != white);
  for (int twist = 0; twist < 10; ++twist) eleven.board->turn(1);
  assert(eleven.pixel(180 - 5 * 8, 326) != white && eleven.pixel(180 + 4 * 8, 340) == white);
  eleven.fits_the_round_screen();

  // Fourteen still fit, as eight over six. With fifteen the solid part of a ring starts at
  // the top, and goes round with the page.
  InGames fourteen(card(14));
  assert(fourteen.pixel(180 - 7 * 8, 326) == white && fourteen.pixel(180, 10) != white);
  InGames many(card(15));
  assert(many.pixel(180, 10) == white && many.pixel(180, 350) != white && many.pixel(180 - 7 * 8, 326) != white);
  many.fits_the_round_screen();
  for (int twist = 0; twist < 7; ++twist) many.board->turn(1);
  assert(many.pixel(180, 10) != white && many.pixel(180, 350) == white);
  many.fits_the_round_screen();
}

}  // namespace

int main() {
  the_games_open_from_their_page_and_a_hold_goes_back();
  the_games_follow_the_card();
  the_knob_objects_when_the_table_is_the_wrong_size();
  a_page_with_no_picture_is_given_one();
  the_games_are_marked_by_dots_in_one_row_then_two_and_then_a_ring();
}
