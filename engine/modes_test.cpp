// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Which pages are in the navigator's round as people arrive, sit down and leave, the game the
// marshal may pick, and the welcome the knob was given, played on the fake board
// through the engine. Prints nothing and exits 0 when it passes. Run it with tools/test.
#include "guide.h"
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
  assert((round_of(knob) == Round{Page::welcome, Page::wifi, Page::joined, Page::page, Page::directory, Page::about}));

  // Gathering: someone is at the table, so the welcome goes too.
  knob.board->say(phone, "join Rowan");
  assert((round_of(knob) == Round{Page::wifi, Page::joined, Page::page, Page::directory, Page::about}));

  // Their phone's page closing, as it does when its screen locks, brings nothing back.
  knob.board->disconnect(phone);
  assert((round_of(knob) == Round{Page::wifi, Page::joined, Page::page, Page::directory, Page::about}));

  // On a home network the same, without the knob's own Wi-Fi.
  Knob home(at_home);
  assert((round_of(home) == Round{Page::welcome, Page::page, Page::directory, Page::settings, Page::reset, Page::about}));
  home.player("Rowan");
  assert((round_of(home) == Round{Page::page, Page::directory, Page::about}));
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

  // A big screen that opens while the knob is being passed on takes the codes, so the next
  // tap goes to the games.
  Knob passing(clean);
  passing.board->turn(1);
  passing.player("Rowan");
  passing.board->say(passing.board->connect(), "display");
  assert(passing.navigator.page() == Page::passed);
  passing.board->tap(180, 180);
  assert(passing.navigator.page() == Page::directory);

  // With a big screen showing the codes there is no passing on: the knob stays on the games,
  // and from its welcome goes to them.
  Knob room(clean);
  room.board->say(room.board->connect(), "display");
  room.board->turn(1);
  assert(room.navigator.page() == Page::directory);
  room.player("Rowan");
  assert(room.navigator.page() == Page::directory);
  Knob welcome(at_home);
  welcome.board->say(welcome.board->connect(), "display");
  welcome.player("Rowan");
  assert(welcome.navigator.page() == Page::directory && welcome.logged("Showing the games, because Rowan took a seat"));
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

std::string told(Knob &knob, int phone);

void a_big_screen_counts_for_nothing() {
  // The settings code is showing when a big screen opens: it stays, and the settings and the
  // reset stay in the round, because the big screen is nobody. The page's code goes, because
  // the big screen shows it.
  Knob knob(at_home);
  for (int twist = 0; twist < 3; ++twist) knob.board->turn(1);
  const int screen = knob.board->connect();
  knob.board->say(screen, "display");
  assert(knob.navigator.page() == Page::settings);
  assert((round_of(knob) == Round{Page::welcome, Page::directory, Page::settings, Page::reset, Page::about}));
  // It is told the code for the knob's page as well, to draw where the whole room can scan it:
  // a square of modules. A home network is not named.
  const std::string &shown = knob.board->sent.at(screen).back();
  const std::string start = R"({"game":{"picked":null,"codes":[{"step":"Open the page","wifi":"","rows":[")";
  const size_t side = shown.find('"', start.size()) - start.size();
  assert(shown.rfind(start, 0) == 0 && side >= 21 && std::count(shown.begin(), shown.end(), ',') == static_cast<long>(side) + 2);

  // On the knob's own Wi-Fi it is told both codes, and the Wi-Fi's name with each.
  Knob own(clean);
  const int other = own.board->connect();
  own.board->say(other, "display");
  const std::string &both = own.board->sent.at(other).back();
  assert(both.rfind(R"({"game":{"picked":null,"codes":[{"step":"Join the Wi-Fi","wifi":"Fake Knob","rows":[")", 0) == 0);
  assert(both.find(R"(]},{"step":"Open the page","wifi":"Fake Knob","rows":[")") != std::string::npos);
  // A phone is not told them: it is on the page already.
  assert(told(own, watcher(own)) == R"({"game":{"picked":null}})");

  // It is told who sits down, but the table still empties with only it left, and it is told so.
  const int rowan = knob.player("Rowan");
  knob.board->disconnect(rowan);
  knob.board->advance(ten_minutes);
  assert(knob.logged("The table is emptied: nobody has had a page open for ten minutes"));
  const std::vector<std::string> &sent = knob.board->sent.at(screen);
  assert(sent[sent.size() - 2] == R"({"table":{"page":"","count":0,"you":-1,"name":"","knob":"The Knob","marshal":-1,"asking":-1,"table":[],"screens":1}})");
}

// The last thing the game told this phone.
std::string told(Knob &knob, int phone) {
  const std::vector<std::string> &sent = knob.board->sent.at(phone);
  for (auto message = sent.rbegin(); message != sent.rend(); ++message)
    if (message->rfind("{\"game\":", 0) == 0) return *message;
  return "";
}

void a_big_screen_takes_the_joining_codes_off_the_knob() {
  // The Wi-Fi code is showing when a big screen opens: the codes and the instruction leave
  // the round, and the knob shows the games.
  Knob knob(clean);
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::wifi);
  const int screen = knob.board->connect();
  knob.board->say(screen, "display");
  assert(knob.navigator.page() == Page::directory);
  assert((round_of(knob) == Round{Page::welcome, Page::directory, Page::settings, Page::reset, Page::about}));

  // A phone joining the Wi-Fi doesn't pull the knob to the instruction, which isn't there.
  for (int twist = 0; twist < 5; ++twist) knob.board->turn(-1);
  knob.board->change(with_joined(clean, 1));
  assert(knob.navigator.page() == Page::welcome);

  // When the big screen's connection goes, the codes are back, and the page showing stays.
  knob.board->turn(1);
  knob.board->disconnect(screen);
  assert(knob.navigator.page() == Page::directory);
  assert((round_of(knob) == Round{Page::welcome, Page::wifi, Page::joined, Page::page, Page::directory, Page::settings, Page::reset, Page::about}));

  // A second big screen keeps them off until the last one goes.
  const int one = knob.board->connect(), two = knob.board->connect();
  knob.board->say(one, "display");
  knob.board->say(two, "display");
  knob.board->disconnect(one);
  assert((round_of(knob) == Round{Page::welcome, Page::directory, Page::settings, Page::reset, Page::about}));
  knob.board->disconnect(two);
  assert(round_of(knob)[1] == Page::wifi);
}

void the_marshal_picks_the_game() {
  Knob knob(at_home, {{"games/alpha.pack", game_pack("Alpha")}, {"games/beta.pack", game_pack("Beta", {{"players", bytes_of("2\n")}})}});
  const int rowan = knob.player("Rowan"), hazel = knob.player("Hazel");
  knob.make_marshal(rowan);

  // Only the marshal is told what may be picked.
  assert(told(knob, rowan) == R"({"game":{"picked":null,"games":[{"name":"alpha","title":"Alpha","description":""},{"name":"beta","title":"Beta","description":""}]}})");
  assert(told(knob, hazel) == R"({"game":{"picked":null}})");

  // And only the marshal may pick, and only what is on the card.
  knob.board->say(hazel, "game pick alpha");
  assert(knob.logged("Hazel can't pick the game: only the marshal can"));
  knob.board->say(rowan, "game pick gamma");
  assert(knob.logged("Rowan picked a game that isn't on the card: gamma"));
  assert(told(knob, hazel) == R"({"game":{"picked":null}})");

  assert(knob.navigator.page() == Page::game);
  knob.board->say(rowan, "game pick beta");
  assert(knob.logged("Rowan picked Beta") && knob.navigator.page() == Page::picked && knob.navigator.code().empty());
  assert(told(knob, hazel) == R"({"game":{"picked":{"name":"beta","title":"Beta"}}})");
  assert((round_of(knob) == Round{Page::page, Page::picked, Page::about}));
  knob.board->turn(-1);  // Back from the About page, where going round left it.
  knob.fits_the_round_screen();

  // Taking it back brings the games back.
  knob.board->say(rowan, "game pick");
  assert(knob.logged("Rowan took back the pick") && knob.navigator.page() == Page::directory);
  assert(told(knob, hazel) == R"({"game":{"picked":null}})");

  // A pick made while whoever holds the knob is looking through the games closes them, so
  // the next tap plays what was picked. In a playtest on 2026-12-14 the games stayed open,
  // and a tap started the game being looked at instead.
  knob.board->tap(180, 180);
  assert(knob.navigator.page() == Page::game);
  knob.board->say(rowan, "game pick beta");
  assert(knob.navigator.page() == Page::picked && knob.logged("Showing the picked game, because the pick changed"));
  knob.board->tap(180, 180);
  assert(knob.logged("Starting Beta, because its page was tapped") && !knob.logged("Starting Alpha, because its page was tapped"));
  assert(knob.navigator.page() == Page::game);  // Beta has no game in its pack, so the knob is back.
  // Taking a pick back leaves someone looking through the games where they are.
  knob.board->say(rowan, "game pick");
  knob.board->say(rowan, "game pick beta");
  knob.board->say(rowan, "game pick");
  assert(knob.navigator.page() == Page::directory);
  // And a pick brings the knob to the picked game from a joining page: in the same playtests
  // one sat three twists away for nine minutes.
  knob.board->turn(-1);
  assert(knob.navigator.page() == Page::page);
  knob.board->say(rowan, "game pick beta");
  assert(knob.navigator.page() == Page::picked);
  knob.board->say(rowan, "game pick");
  assert(knob.navigator.page() == Page::directory);

  // Picked, its page objects as a game's page does, and a twist or a hold goes back to it.
  knob.board->say(rowan, "game pick alpha");
  knob.player("Ash");
  assert(knob.navigator.page() == Page::picked);
  knob.board->say(rowan, "game pick beta");
  knob.board->tap(180, 180);
  assert(knob.navigator.page() == Page::objection && knob.logged("Objecting to Beta: For 2 players, and 3 are at the table"));
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::picked);
  knob.board->tap(180, 180);
  knob.board->menu_back();
  assert(knob.navigator.page() == Page::picked);

  // A second tap plays it, and the pick is used up: the games are back when the knob is.
  knob.board->tap(180, 180);
  knob.board->tap(180, 180);
  assert(knob.logged("Starting Beta, because its page was tapped"));
  assert(knob.navigator.page() == Page::game);
  assert(told(knob, hazel) == R"({"game":{"picked":null}})");

  // The marshal starts what they picked from their phone, with no tap on the knob and no
  // objection, though three are at the table. Nobody else does, and nothing isn't started.
  knob.board->say(rowan, "game start");
  assert(knob.logged("Rowan started a game with none picked"));
  knob.board->say(rowan, "game pick beta");
  knob.board->say(hazel, "game start");
  assert(knob.logged("Hazel can't start the game: only the marshal can") && knob.navigator.page() == Page::picked);
  knob.board->say(rowan, "game start");
  assert(knob.logged("Starting Beta, because the marshal started it") && knob.navigator.page() == Page::game);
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

  // With the knob's own words left off, a picture alone is shown exactly as it is, and words
  // are still drawn. An empty file leaves nothing off.
  Knob alone(clean, {{"welcome/art", green}, {"welcome/bare", bytes_of("1")}});
  for (const int y : {60, 180, 250, 303}) assert(alone.pixel(180, y) == 0x07E0);  // Inside the pages' marks.
  Knob worded(clean, {{"welcome/art", green}, {"welcome/bare", bytes_of("1")}, {"welcome/words", bytes_of("Merry Christmas, Ann!")}});
  assert(green_at_the_top(worded) && worded.pixel(180, 303) != 0x07E0);  // Darkened for the words it has.
  // The same words with the knob's own: the two differ only where "Twist for setup" is.
  Knob prompted(clean, {{"welcome/art", green}, {"welcome/words", bytes_of("Merry Christmas, Ann!")}});
  int differing = 0;
  for (int y = 0; y < screen_size; ++y)
    for (int x = 0; x < screen_size; ++x)
      if (worded.pixel(x, y) != prompted.pixel(x, y)) assert(y > 285 && y < 320), ++differing;
  assert(differing > 0);
  Knob unticked(clean, {{"welcome/art", green}, {"welcome/bare", {}}});
  assert(*unticked.board->frame == *pictured.board->frame);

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

// A clean knob has its welcome and its first instructions and nothing else, until they are
// accepted. That is kept on the card, where a factory reset removes it.
void a_clean_knob_shows_what_next_until_it_is_accepted() {
  const int steps = static_cast<int>(std::size(what_next));
  Knob knob(clean, {{accepted_path, {}}});
  assert(knob.navigator.page() == Page::welcome);

  // A twist reads on, a step at a time, and stops at the last. Every step fits the screen.
  knob.board->turn(1);
  for (int step = 0; step < steps; ++step) {
    assert(knob.navigator.page() == Page::what_next);
    knob.fits_the_round_screen();
    const Frame before = *knob.board->frame;
    // A tap accepts only on the last step.
    if (step + 1 < steps) knob.board->tap(180, 180), assert(*knob.board->frame == before);
    knob.board->turn(1);
    assert((*knob.board->frame != before) == (step + 1 < steps));
  }

  // A swipe reads back and on, and a twist back from the top is the welcome.
  knob.board->touch(Gesture::south, {180, 100}, {180, 260});
  const Frame last_but_one = *knob.board->frame;
  for (int step = 0; step < steps; ++step) knob.board->turn(-1);
  assert(knob.navigator.page() == Page::welcome);
  for (int step = 0; step < steps - 1; ++step) knob.board->turn(1);
  assert(*knob.board->frame == last_but_one);
  knob.board->touch(Gesture::north, {180, 260}, {180, 100});

  // Whoever is about, the round is the same two pages.
  knob.board->change(with_joined(clean, 1));
  const int phone = knob.player("Rowan");
  assert(knob.navigator.page() == Page::what_next);
  knob.board->disconnect(phone);

  // Accepted: the usual round, from its first page, and the card says so from then on.
  knob.board->tap(180, 180);
  assert(knob.navigator.page() == Page::wifi && knob.logged("Showing the Wi-Fi code, because the instructions were accepted"));
  assert(knob.board->files.at(accepted_path) == bytes_of("1"));

  // A card that can't be written to: accepted all the same, for this run, and the log says so.
  Knob cardless(at_home, {{accepted_path, {}}});
  cardless.board->writable = false;
  for (int step = 0; step < steps; ++step) cardless.board->turn(1);
  cardless.board->tap(180, 180);
  assert(cardless.navigator.page() == Page::page);
  assert((round_of(cardless) == Round{Page::welcome, Page::page, Page::directory, Page::settings, Page::reset, Page::about}));
  assert(cardless.logged("The card can't be written to, so the instructions are shown again after a restart"));
}

// The welcome has no marks of its own, but is counted in the others': the page after it is the
// second, which shows there is one to twist back to.
void the_welcome_is_not_marked() {
  const auto marked = [](const Knob &knob) {
    for (int x = 100; x < 260; ++x)
      if (knob.pixel(x, 332) != knob.pixel(0, 0)) return true;
    return false;
  };
  Knob knob(clean);
  assert(knob.navigator.page() == Page::welcome && !marked(knob));
  // On a home network there are six pages, so dots, and this page's is the second.
  Knob home(at_home);
  assert(!marked(home));
  home.board->turn(1);
  assert(home.pixel(180 - 5 * 8, 332) != white && home.pixel(180 - 3 * 8, 332) == white && marked(home));
  assert(home.pixel(180 + 5 * 8, 332) != home.pixel(0, 0) && home.pixel(180 + 7 * 8, 332) == home.pixel(0, 0));
}

}  // namespace

int main() {
  the_round_follows_who_is_about();
  the_settings_and_the_reset_go_when_a_page_opens();
  the_dev_page_shows_the_cards_dev_pictures();
  someone_sitting_down_moves_the_knob_on();
  the_table_empties_when_nobody_has_had_a_page_open_for_ten_minutes();
  a_big_screen_counts_for_nothing();
  a_big_screen_takes_the_joining_codes_off_the_knob();
  the_marshal_picks_the_game();
  the_welcome_is_the_one_the_knob_was_given();
  a_clean_knob_shows_what_next_until_it_is_accepted();
  the_welcome_is_not_marked();
}
