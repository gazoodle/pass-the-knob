// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Which pages are in the navigator's round as people arrive, sit down and leave, the game the
// first at the table may pick, and the welcome the knob was given, played on the fake board
// through the engine. Prints nothing and exits 0 when it passes. Run it with tools/test.
#include "test_knob.h"

using namespace engine;

namespace {

using Round = std::vector<Page>;

// The pages of the round, found by twisting to the start and then on to the end. Leaves the
// knob on the last page.
Round round_of(Knob &knob) {
  for (int twist = 0; twist < 12; ++twist) knob.board->turn(-1);
  Round pages{knob.navigator.page()};
  for (knob.board->turn(1); knob.navigator.page() != pages.back(); knob.board->turn(1)) pages.push_back(knob.navigator.page());
  return pages;
}

// A phone with the knob's page open, without a seat.
int watcher(Knob &knob) {
  const int phone = knob.board->connect();
  knob.board->say(phone, "hello");
  return phone;
}

constexpr uint64_t ten_minutes = 10 * 60 * 1000;

void the_round_follows_who_is_about() {
  // Resting: nobody at the table and no page open.
  Knob knob(clean);
  assert((round_of(knob) == Round{Page::welcome, Page::wifi, Page::joined, Page::page, Page::directory, Page::settings, Page::reset, Page::about}));

  // Arriving: a page is open, so the settings and the reset go.
  const int phone = watcher(knob);
  assert((round_of(knob) == Round{Page::welcome, Page::wifi, Page::joined, Page::page, Page::directory}));

  // Gathering: someone is at the table, so the welcome goes too.
  knob.board->say(phone, "join Rowan");
  assert((round_of(knob) == Round{Page::wifi, Page::joined, Page::page, Page::directory}));

  // Their phone's page closing, as it does when its screen locks, brings nothing back.
  knob.board->disconnect(phone);
  assert((round_of(knob) == Round{Page::wifi, Page::joined, Page::page, Page::directory}));

  // On a home network the same, without the knob's own Wi-Fi.
  Knob home(at_home);
  assert((round_of(home) == Round{Page::welcome, Page::page, Page::directory, Page::settings, Page::reset, Page::about}));
  home.player("Rowan");
  assert((round_of(home) == Round{Page::page, Page::directory}));
}

void the_dev_page_shows_the_cards_dev_pictures() {
  // A card with pictures in dev/ has a page for them, the last, whoever is about. A tap goes
  // to the next picture, and round again.
  Knob knob(at_home);
  assert(round_of(knob).back() == Page::about);
  std::vector<uint8_t> red(picture_bytes, 0), short_one(100, 0);
  red[0] = 0x00, red[1] = 0xF8;
  knob.board->put("dev/a-fonts", std::vector<uint8_t>(picture_bytes, 0xFF));
  knob.board->put("dev/b-red", red);
  knob.board->put("dev/c-short", short_one);
  assert(round_of(knob).back() == Page::dev);
  assert((*knob.board->frame)[0] == 0xFFFF);

  knob.board->tap(180, 180);
  assert((*knob.board->frame)[0] == 0xF800 && knob.logged("Showing b-red on the dev page, because it was tapped"));
  knob.board->tap(180, 180);  // Not a whole screen: said, not shown.
  assert(knob.logged("The picture in dev/c-short is not a whole screen, and is left out"));
  knob.board->tap(180, 180);
  assert((*knob.board->frame)[0] == 0xFFFF);

  // It stays while someone is at the table.
  watcher(knob);
  assert(round_of(knob).back() == Page::dev);

  // A picture is taken away by putting nothing in its place, and the page goes with the last.
  for (const char *name : {"dev/a-fonts", "dev/b-red", "dev/c-short"}) knob.board->put(name, {});
  assert(round_of(knob).back() != Page::dev);
}

void the_settings_and_the_reset_go_when_a_page_opens() {
  // The settings code is showing when a phone opens the page: the knob shows the page's code.
  Knob knob(at_home);
  for (int twist = 0; twist < 3; ++twist) knob.board->turn(1);
  assert(knob.navigator.page() == Page::settings);
  const int phone = watcher(knob);
  assert(knob.navigator.page() == Page::page && knob.board->logged.back() == "Showing the page's code, because the phones at the table changed");
  knob.fits_the_round_screen();

  // Once the page closes they are back, and the page showing stays.
  knob.board->disconnect(phone);
  assert(knob.navigator.page() == Page::page);
  assert((round_of(knob) == Round{Page::welcome, Page::page, Page::directory, Page::settings, Page::reset, Page::about}));

  // A factory reset under way is cancelled, not carried on later.
  knob.board->turn(-1);  // Back from the About page, which is last.
  knob.board->tap(180, 180);
  watcher(knob);
  assert(knob.logged("Factory reset cancelled: its page went, because the phones at the table changed"));
  assert(knob.navigator.page() == Page::page);
}

void someone_sitting_down_moves_the_knob_on() {
  // From the welcome, which is no longer in the round, to the page's code.
  Knob knob(at_home);
  knob.player("Rowan");
  assert(knob.navigator.page() == Page::page && knob.logged("Showing the page's code, because Rowan took a seat"));

  // While the knob goes round, the pass-on page, and from it the first joining page.
  Knob own(clean);
  own.board->turn(1);
  own.player("Rowan");
  assert(own.navigator.page() == Page::passed);
  own.board->turn(1);
  assert(own.navigator.page() == Page::wifi);
}

void the_table_empties_when_nobody_has_had_a_page_open_for_ten_minutes() {
  Knob knob(clean);
  const int rowan = knob.player("Rowan");
  knob.board->disconnect(rowan);

  // A phone that comes back in time stops the clock, and it starts again when it goes.
  knob.board->advance(ten_minutes - 1);
  const int again = watcher(knob);
  knob.board->advance(ten_minutes);
  knob.board->disconnect(again);
  knob.board->advance(ten_minutes - 1);
  assert(!knob.logged("The table is emptied: nobody has had a page open for ten minutes"));

  // Then the table is empty and the knob is resting again, at its welcome.
  knob.board->advance(1);
  assert(knob.logged("The table is emptied: nobody has had a page open for ten minutes"));
  assert(knob.navigator.page() == Page::welcome && knob.board->logged.back() == "Showing the welcome, because the table emptied");
  assert((round_of(knob) == Round{Page::welcome, Page::wifi, Page::joined, Page::page, Page::directory, Page::settings, Page::reset, Page::about}));

  // Nobody sitting down, nothing to empty.
  Knob idle(clean);
  watcher(idle);
  idle.board->disconnect(1);
  idle.board->advance(ten_minutes);
  assert(!idle.logged("The table is emptied: nobody has had a page open for ten minutes"));
}

void a_big_screen_counts_for_nothing() {
  // The settings code is showing when a big screen opens: it stays, and the round is whole.
  Knob knob(at_home);
  for (int twist = 0; twist < 3; ++twist) knob.board->turn(1);
  const int screen = knob.board->connect();
  knob.board->say(screen, "display");
  assert(knob.navigator.page() == Page::settings);
  assert((round_of(knob) == Round{Page::welcome, Page::page, Page::directory, Page::settings, Page::reset, Page::about}));
  assert(knob.board->sent.at(screen).back() == R"({"game":{"picked":null}})");

  // It is told who sits down, but the table still empties with only it left, and it is told so.
  const int rowan = knob.player("Rowan");
  knob.board->disconnect(rowan);
  knob.board->advance(ten_minutes);
  assert(knob.logged("The table is emptied: nobody has had a page open for ten minutes"));
  const std::vector<std::string> &sent = knob.board->sent.at(screen);
  assert(sent[sent.size() - 2] == R"({"table":{"page":"","count":0,"you":-1,"name":"","table":[]}})");
}

// The last thing the game told this phone.
std::string told(Knob &knob, int phone) {
  const std::vector<std::string> &sent = knob.board->sent.at(phone);
  for (auto message = sent.rbegin(); message != sent.rend(); ++message)
    if (message->rfind("{\"game\":", 0) == 0) return *message;
  return "";
}

void the_first_at_the_table_picks_the_game() {
  Knob knob(at_home, {{"games/alpha.pack", game_pack("Alpha")}, {"games/beta.pack", game_pack("Beta", {{"players", bytes_of("2\n")}})}});
  const int rowan = knob.player("Rowan"), hazel = knob.player("Hazel");

  // Only the first is told what may be picked.
  assert(told(knob, rowan) == R"({"game":{"picked":null,"games":[{"name":"alpha","title":"Alpha","description":""},{"name":"beta","title":"Beta","description":""}]}})");
  assert(told(knob, hazel) == R"({"game":{"picked":null}})");

  // And only the first may pick, and only what is on the card.
  knob.board->say(hazel, "game pick alpha");
  assert(knob.logged("Hazel can't pick the game: only Rowan can"));
  knob.board->say(rowan, "game pick gamma");
  assert(knob.logged("Rowan picked a game that isn't on the card: gamma"));
  assert(told(knob, hazel) == R"({"game":{"picked":null}})");

  // The games are showing when Rowan picks: the picked game's page takes their place. The
  // first twist leaves the pass-on page that Hazel sitting down brought up.
  knob.board->turn(1), knob.board->turn(1);
  assert(knob.navigator.page() == Page::directory);
  knob.board->say(rowan, "game pick beta");
  assert(knob.logged("Rowan picked Beta") && knob.navigator.page() == Page::picked && knob.navigator.code().empty());
  assert(told(knob, hazel) == R"({"game":{"picked":{"name":"beta","title":"Beta"}}})");
  assert((round_of(knob) == Round{Page::page, Page::picked}));
  knob.fits_the_round_screen();

  // Taking it back brings the games back.
  knob.board->say(rowan, "game pick");
  assert(knob.logged("Rowan took back the pick") && knob.navigator.page() == Page::directory);
  assert(told(knob, hazel) == R"({"game":{"picked":null}})");

  // Picked, its page objects as a game's page does, and a twist or a hold goes back to it.
  knob.board->say(rowan, "game pick alpha");
  knob.player("Ash");
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::picked);
  knob.board->say(rowan, "game pick beta");
  knob.board->tap(180, 180);
  assert(knob.navigator.page() == Page::objection && knob.logged("Objecting to Beta: For 2 players, and 3 are at the table"));
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::picked);
  knob.board->tap(180, 180);
  knob.hold();
  assert(knob.navigator.page() == Page::picked);

  // A second tap plays it, and the pick is used up: the games are back when the knob is.
  knob.board->tap(180, 180);
  knob.board->tap(180, 180);
  assert(knob.logged("Starting Beta, because its page was tapped"));
  assert(knob.navigator.page() == Page::directory);
  assert(told(knob, hazel) == R"({"game":{"picked":null}})");

  // A picked game that leaves the card takes the pick with it.
  knob.board->say(rowan, "game pick alpha");
  knob.board->files.erase("games/alpha.pack");
  knob.board->put("games/beta.pack", game_pack("Beta"));
  assert(knob.navigator.page() == Page::directory && told(knob, hazel) == R"({"game":{"picked":null}})");
}

void the_welcome_is_the_one_the_knob_was_given() {
  Knob plain(clean);
  const Frame own = *plain.board->frame;

  // Words: drawn in place of the knob's name.
  Knob given(clean, {{"welcome/words", bytes_of("Happy Christmas,\nAnn and Bob!\n")}});
  assert(given.navigator.page() == Page::welcome && *given.board->frame != own);
  given.fits_the_round_screen();
  const std::string long_words = "Happy Christmas to Ann and Bob, with love from all of us at number twelve. Pass it round, and enjoy!";
  assert(long_words.size() <= longest_welcome);
  Knob wordy(clean, {{"welcome/words", bytes_of(long_words)}});
  wordy.fits_the_round_screen();

  // A picture: behind the words, darkened for them only towards the bottom.
  std::vector<uint8_t> green(picture_bytes);
  for (size_t at = 0; at < green.size(); at += 2) green[at] = 0xE0, green[at + 1] = 0x07;
  Knob pictured(clean, {{"welcome/art", green}});
  const auto green_at_the_top = [](const Knob &knob) { return knob.pixel(180, 20) == 49 << 5 || knob.pixel(180, 20) == 50 << 5; };
  assert(green_at_the_top(pictured));
  pictured.fits_the_round_screen();

  // An empty picture is none, and says nothing. One that is not a whole screen is left out.
  Knob empty(clean, {{"welcome/art", {}}});
  assert(*empty.board->frame == own && !empty.logged("The picture in welcome/art is not a whole screen, and is left out"));
  Knob short_one(clean, {{"welcome/art", bytes_of("too short")}});
  assert(*short_one.board->frame == own && short_one.logged("The picture in welcome/art is not a whole screen, and is left out"));

  // A welcome that arrives is shown at once, and so is one taken away.
  plain.board->put("welcome/art", green);
  assert(green_at_the_top(plain));
  plain.board->put("welcome/art", {});
  assert(*plain.board->frame == own);
}

}  // namespace

int main() {
  the_round_follows_who_is_about();
  the_settings_and_the_reset_go_when_a_page_opens();
  the_dev_page_shows_the_cards_dev_pictures();
  someone_sitting_down_moves_the_knob_on();
  the_table_empties_when_nobody_has_had_a_page_open_for_ten_minutes();
  a_big_screen_counts_for_nothing();
  the_first_at_the_table_picks_the_game();
  the_welcome_is_the_one_the_knob_was_given();
}
