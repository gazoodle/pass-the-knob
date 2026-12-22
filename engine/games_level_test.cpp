// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the games level does: a page for each game on the card, played on the fake board through the engine. Prints nothing and
// exits 0 when it passes. Run it with tools/test.
#include "test_knob.h"
#include "guide.h"

using namespace engine;

namespace {

void the_guide_precedes_the_first_game() {
  auto board = Knob::on(clean, {{accepted_path, {}}, {"games/alpha.pack", game_pack("Alpha")},
                                {"games/trivia.pack", game_pack("Trivia")}});
  Navigator navigator;
  navigator.hold_welcome();
  Engine engine(*board, navigator);
  assert(navigator.page() == Page::what_next);
  engine.intro_finished();
  const Frame first = *board->frame;
  board->turn(-1);
  board->touch(Gesture::hold, {180, 180}, {180, 180});
  board->tap(180, 180);
  board->advance(20000);
  assert(*board->frame == first && board->files.at(accepted_path).empty());
  for (size_t step = 1; step < std::size(what_next); ++step) board->turn(1);
  board->tap(180, 180);
  assert(board->files.at(accepted_path) == bytes_of("1") && navigator.page() == Page::game);
  Knob restarted(clean, {board->files.begin(), board->files.end()});
  assert(restarted.navigator.page() == Page::game && *restarted.board->frame == *board->frame);
  assert(restarted.logged("Showing Trivia's page, because the knob started"));
  restarted.hold();
  for (int i = 0; i < 10 && restarted.navigator.page() != Page::reset; ++i) restarted.board->turn(1);
  assert(restarted.navigator.page() == Page::reset);
  restarted.board->tap(180, 180);
  restarted.board->tap(180, 180);
  restarted.board->turn(-1);
  restarted.board->turn(1);
  assert(restarted.board->resets == 1);
  // The firmware erases state/ on reset, leaving the installed packs in place.
  auto reset = Knob::on(clean, {});
  reset->files = restarted.board->files;
  reset->files.erase(accepted_path);
  Navigator fresh;
  Engine after_reset(*reset, fresh);
  assert(fresh.page() == Page::what_next && *reset->frame == first);
}

void boot_browse_join_and_return() {
  Knob knob(clean, {{"games/alpha.pack", game_pack("Alpha")},
                    {"games/trivia.pack", game_pack("Trivia", {{"players", bytes_of("2-3")}})},
                    {"games/zulu.pack", game_pack("Zulu")}});
  auto &board = *knob.board;
  assert(knob.navigator.page() == Page::game && knob.logged("Showing Trivia's page, because the knob started"));
  knob.fits_the_round_screen();
  board.tap(180, 180);
  assert(knob.logged("Starting Trivia, because its page was tapped"));
  board.turn(7);
  assert(knob.logged("Showing Zulu's page, because the knob was turned"));
  board.turn(1);
  assert(board.logged.back() == "Showing Alpha's page, because the knob was turned");
  board.turn(-1);
  assert(board.logged.back() == "Showing Zulu's page, because the knob was turned");
  board.turn(-1);
  board.change(with_joined(clean, 1));
  assert(knob.navigator.page() == Page::game && knob.navigator.code().empty());
  knob.hold();
  assert(knob.navigator.page() == Page::wifi);
  knob.fits_the_round_screen();
  board.turn(1);
  board.turn(1);
  assert(knob.navigator.code() == "http://knob.test/");
  knob.hold();
  assert(board.logged.back() == "Showing Trivia's page, because the menu was closed");
  board.change(at_home);
  knob.hold();
  assert(knob.navigator.code() == "http://10.0.0.7/");
  knob.player("Rowan");
  assert(knob.navigator.page() == Page::passed);
  knob.hold();
  assert(knob.navigator.page() == Page::game);
  assert(board.logged.back() == "Showing Trivia's page, because the menu was closed");

  // Removing the last pack during first use must not bypass the guide.
  Knob fresh(clean, {{accepted_path, {}}, {"games/only.pack", game_pack("Only")}});
  fresh.board->put("games/only.pack", {});
  assert(fresh.navigator.page() == Page::what_next);
  fresh.board->turn(-1);
  assert(fresh.navigator.page() == Page::welcome);
}

void a_single_cover_survives_connections_and_the_menu() {
  InGames knob({{"games/only.pack", game_pack("Only")}});
  auto &board = *knob.board;
  board.turn(1);
  board.turn(-10);
  assert(board.shown == 1);
  const int tv = board.connect();
  board.say(tv, "display");
  knob.player("Rowan");
  assert(knob.navigator.page() == Page::game);
  knob.hold();
  assert(knob.navigator.page() == Page::directory && knob.navigator.code().empty());
  knob.hold();
  board.disconnect(tv);
  assert(knob.navigator.page() == Page::game);
  knob.hold();
  assert(knob.navigator.page() == Page::page);
  knob.hold();
  assert(knob.navigator.page() == Page::game);
}

Knob::Card with_inspector() {
  std::vector<uint8_t> open(screen_size * screen_size * 2, 0x42);
  open[2 * (169 * screen_size + 179)] = 0;
  return {{"games/only.pack", game_pack("Only")},
          {"console.pack", make_pack({{"inspector", open}, {"squint", std::vector<uint8_t>(open.size(), 0x55)}})}};
}

void an_old_console_pack_keeps_the_cover() {
  InGames knob({{"games/only.pack", game_pack("Only")}, {"console.pack", make_pack({{"inspector", {0}}})}});
  const Frame cover = *knob.board->frame;
  knob.board->advance(16000);
  assert(*knob.board->frame == cover);
  knob.board->tap(180, 180);
  assert(knob.logged("Starting Only, because its page was tapped"));
}

// After the film, a knob that was given a welcome shows it over the games until it is touched.
// One with no welcome of its own shows its games at once, as before.
void a_given_welcome_follows_the_film_until_the_knob_is_touched() {
  const Knob::Card games = {{"games/only.pack", game_pack("Only")}};
  const auto started = [](Knob::Card card, Navigator &navigator) {
    auto board = Knob::on(at_home, std::move(card));
    navigator.hold_welcome();
    return board;
  };

  Navigator plain;
  auto ungiven = started(games, plain);
  Engine first(*ungiven, plain);
  first.intro_finished();
  const Frame cover = *ungiven->frame;
  assert(plain.page() == Page::game);

  Knob::Card given = games;
  given[welcome_words_path] = bytes_of("Merry Christmas");
  for (const bool tapped : {false, true}) {
    Navigator navigator;
    auto board = started(given, navigator);
    Engine engine(*board, navigator);
    engine.intro_finished();
    const Frame welcome = *board->frame;
    assert(welcome != cover && navigator.page() == Page::game);

    if (tapped) board->tap(180, 180); else board->turn(1);
    assert(*board->frame == cover && navigator.page() == Page::game);
  }

  // A picture alone, or the knob's own words left off, is a welcome it was given too.
  for (const char *path : {welcome_art_path, welcome_bare_path}) {
    Knob::Card card = games;
    card[path] = path == std::string(welcome_bare_path) ? bytes_of("1") : std::vector<uint8_t>(screen_size * screen_size * 2, 0x21);
    Navigator navigator;
    auto board = started(card, navigator);
    Engine engine(*board, navigator);
    engine.intro_finished();
    assert(*board->frame != cover);
    board->turn(1);
    assert(*board->frame == cover);
  }
}

void the_eye_waits_for_the_boot_zoom() {
  auto fake = Knob::on(at_home, with_inspector());
  auto &board = *fake;
  Navigator navigator;
  navigator.hold_welcome();
  Engine engine(board, navigator);
  const Frame cover = *board.frame;
  board.advance(16000);
  assert(*board.frame == cover);
  engine.intro_finished();
  board.advance(14999);
  assert(*board.frame == cover);
  board.advance(1001);
  assert(*board.frame != cover);
}

void an_idle_cover_looks_around_then_gives_the_game_back() {
  InGames knob(with_inspector());
  auto &board = *knob.board;
  const Frame cover = *board.frame;
  board.advance(14999);
  assert(*board.frame == cover);
  board.advance(1001);
  const Frame eye = *board.frame;
  assert(eye != cover);
  board.advance(2100);
  assert(knob.pixel(179, 169) == 0x5555 && *board.frame != eye);
  board.tap(180, 180);
  assert(*board.frame == cover && !knob.logged("Starting Only, because its page was tapped"));
  board.advance(21000);
  assert(*board.frame == cover);
  const int shown = board.shown;
  board.advance(60000);
  assert(board.shown == shown);
  knob.hold();
  const Frame code = *board.frame;
  board.advance(16000);
  assert(*board.frame == code);
}

// How a game is played rolls up over its picture after a pause, once, with the rest of the
// page left as it is, and rolls again when the page is come back to. A game with nothing to
// say of itself keeps its page as it is.
void a_games_credits_roll_up_its_page() {
  InGames knob({{"games/alpha.pack", game_pack("Alpha", {{"description", bytes_of("A game of letters.\n")}, {"web/how.txt", bytes_of("Pass the knob round.\nRead it out to everyone, and tap when it is done.\n")}})},
                {"games/beta.pack", game_pack("Beta")}});
  auto &board = *knob.board;
  const Frame cover = *board.frame;
  board.advance(1999);
  assert(*board.frame == cover);
  board.advance(3000);
  const Frame rolling = *board.frame;
  assert(rolling != cover);
  board.advance(1000);
  assert(*board.frame != rolling && *board.frame != cover);

  // Only the picture above the game's name has changed.
  for (int y = 0; y < screen_size; ++y)
    if (y >= 200) assert(std::equal(cover.begin() + y * screen_size, cover.begin() + (y + 1) * screen_size, board.frame->begin() + y * screen_size));

  // It is over in a minute at most, and then nothing more is drawn.
  board.advance(60000);
  assert(*board.frame == cover);
  const int shown = board.shown;
  board.advance(60000);
  assert(board.shown == shown);

  // The next game has none, and coming back rolls this one's again.
  board.turn(1);
  const Frame beta = *board.frame;
  board.advance(5000);
  assert(*board.frame == beta);
  board.turn(-1);
  assert(*board.frame == cover);
  board.advance(2500);
  assert(*board.frame != cover);
}

// A twist while they roll moves them and they wait there. Left alone they roll on, and the
// twist is the games' again.
void a_twist_takes_the_credits_in_hand() {
  InGames knob({{"games/alpha.pack", game_pack("Alpha", {{"description", bytes_of("A game of letters.\n")}, {"web/how.txt", bytes_of("Pass the knob round.\nRead it out to everyone, and tap when it is done.\n")}})},
                {"games/beta.pack", game_pack("Beta")}});
  auto &board = *knob.board;
  const Frame cover = *board.frame;
  // The game's name and what is under it, which the credits leave alone.
  const auto on_alpha = [&] { return std::equal(cover.begin() + 200 * screen_size, cover.end(), board.frame->begin() + 200 * screen_size); };
  board.advance(4000);
  const Frame rolling = *board.frame;
  board.turn(1);
  const Frame moved = *board.frame;
  assert(moved != rolling && on_alpha());
  board.advance(2000);
  assert(*board.frame == moved);
  board.turn(-1);
  assert(*board.frame != moved && on_alpha());

  board.advance(3500);
  assert(*board.frame != moved && on_alpha());
  board.turn(1);
  assert(!on_alpha());
}

// While a firmware is written from the settings page, the knob says so and nothing rolls.
void a_firmware_being_written_stops_the_credits() {
  InGames knob({{"games/alpha.pack", game_pack("Alpha", {{"web/how.txt", bytes_of("Pass the knob round.\n")}})}});
  auto &board = *knob.board;
  const Frame cover = *board.frame;
  Update writing;
  writing.installing = true;
  board.offer(writing);
  const Frame updating = *board.frame;
  assert(updating != cover);
  const int shown = board.shown;
  board.advance(20000);
  assert(*board.frame == updating && board.shown == shown);

  // It failed: the page is back, and its words roll.
  board.offer({});
  board.advance(1);
  assert(*board.frame != updating);
}

// The eye waits for the words to have rolled, and then looks in.
void the_eye_waits_for_the_credits() {
  std::string how;
  for (int line = 0; line < 20; ++line) how += "Pass the knob round the table.\n";  // A minute of reading.
  auto card = with_inspector();
  card["games/only.pack"] = game_pack("Only", {{"web/how.txt", bytes_of(how)}});
  InGames knob(card);
  auto &board = *knob.board;
  const Frame cover = *board.frame;
  const auto below = [&] { return std::equal(cover.begin() + 200 * screen_size, cover.end(), board.frame->begin() + 200 * screen_size); };
  board.advance(30000);
  assert(*board.frame != cover && below());
  bool looked = false;
  for (int tenth = 0; tenth < 600 && !looked; ++tenth) board.advance(100), looked = !below();
  assert(looked && board.now() > 60000);
}

void the_games_follow_the_card() {
  InGames knob({{"games/alpha.pack", game_pack("Alpha")}, {"games/beta.pack", game_pack("Beta")}});
  knob.board->turn(1);

  // A game that arrives ahead of the one showing leaves the page on the same game.
  knob.board->put("games/aardvark.pack", game_pack("Aardvark"));
  assert(knob.navigator.page() == Page::game);
  knob.board->turn(1);
  assert(knob.board->logged.back() == "Showing Aardvark's page, because the knob was turned");
  knob.board->turn(1);
  assert(knob.board->logged.back() == "Showing Alpha's page, because the knob was turned");
}

void the_knob_objects_when_the_table_is_the_wrong_size() {
  InGames knob({{"games/alone.pack", game_pack("Alone", {{"players", bytes_of("0\n")}})},
                {"games/beta.pack", game_pack("Beta", {{"players", bytes_of("2-3\n")}})},
                {"games/vague.pack", game_pack("Vague", {{"players", bytes_of("lots")}})}});
  assert(knob.logged("games/vague.pack says who it is for in a way the knob can't read: lots"));
  const auto started = [&](const char *title) { return knob.logged(std::string("Starting ") + title + ", because its page was tapped"); };

  knob.player("Rowan");
  // Too few: the knob says so before the game starts, and a twist goes back to the game's page.
  knob.board->turn(1);
  knob.board->tap(180, 180);
  assert(knob.navigator.page() == Page::objection && !started("Beta"));
  assert(knob.logged("Objecting to Beta: For 2 to 3 players, and 1 is at the table"));
  knob.fits_the_round_screen();
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::game && knob.board->logged.back() == "Showing Beta's page, because the knob was turned");

  // So does a hold. Someone sitting down changes what the objection says, and once the table
  // is the right size there is nothing left to object to.
  knob.board->tap(180, 180);
  knob.hold();
  assert(knob.navigator.page() == Page::game);
  knob.board->tap(180, 180);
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
  knob.board->turn(-1);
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
  knob.board->turn(1);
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
  the_guide_precedes_the_first_game();
  boot_browse_join_and_return();
  a_single_cover_survives_connections_and_the_menu();
  an_old_console_pack_keeps_the_cover();
  a_given_welcome_follows_the_film_until_the_knob_is_touched();
  the_eye_waits_for_the_boot_zoom();
  an_idle_cover_looks_around_then_gives_the_game_back();
  a_games_credits_roll_up_its_page();
  a_twist_takes_the_credits_in_hand();
  the_eye_waits_for_the_credits();
  a_firmware_being_written_stops_the_credits();
  the_games_follow_the_card();
  the_knob_objects_when_the_table_is_the_wrong_size();
  a_page_with_no_picture_is_given_one();
  the_games_are_marked_by_dots_in_one_row_then_two_and_then_a_ring();
}
