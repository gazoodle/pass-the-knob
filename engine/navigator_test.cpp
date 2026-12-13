// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the navigator does, played on the fake board through the engine. Prints nothing and
// exits 0 when it passes. Run it with tools/test.
#undef NDEBUG
#include <cassert>
#include "engine.h"
#include "fake_board.h"
#include "navigator.h"
#include "test_pack.h"

using namespace engine;
using Page = Navigator::Page;

namespace {

// A knob that starts on this network, with the navigator running.
struct Knob {
  using Card = std::map<std::string, std::vector<uint8_t>>;
  explicit Knob(const Network &network, Card card = {}) : board(on(network, std::move(card))), engine(*board, navigator) {}
  static std::unique_ptr<FakeBoard> on(const Network &network, Card card) {
    auto fake = std::make_unique<FakeBoard>();
    fake->net = network;
    for (auto &[path, bytes] : card) fake->files[path] = std::move(bytes);
    return fake;
  }
  void hold() { board->touch(Gesture::hold, {180, 180}, {180, 180}); }
  int player(const std::string &name) {
    const int phone = board->connect();
    board->say(phone, "hello");
    board->say(phone, "join " + name);
    return phone;
  }
  bool logged(const std::string &sentence) const {
    return std::find(board->logged.begin(), board->logged.end(), sentence) != board->logged.end();
  }
  uint16_t pixel(int x, int y) const { return (*board->frame)[y * screen_size + x]; }
  std::unique_ptr<FakeBoard> board;
  Navigator navigator;
  Engine engine;

  // Nothing is drawn outside the round screen: its corners are never lit, so whatever colour
  // is there is the background, and everything further than the glass from the middle is it.
  void fits_the_round_screen() const {
    const Frame &frame = *board->frame;
    for (int y = 0; y < screen_size; ++y)
      for (int x = 0; x < screen_size; ++x) {
        const int dx = 2 * x - (screen_size - 1), dy = 2 * y - (screen_size - 1);
        if (dx * dx + dy * dy > (screen_size - 4) * (screen_size - 4)) assert(frame[y * screen_size + x] == frame[0]);
      }
  }
};

const Network clean{true, "Fake Knob", "http://knob.test", 0, false};
const Network fallen_back{true, "Fake Knob", "http://knob.test", 0, true};
const Network at_home{false, "", "http://10.0.0.7", 0, true};

Network with_joined(Network network, int joined) {
  network.joined = joined;
  return network;
}

void a_clean_knob_brings_a_phone_to_its_page() {
  Knob knob(clean);
  assert(knob.board->shown == 1 && knob.navigator.page() == Page::welcome && knob.navigator.code().empty());
  knob.fits_the_round_screen();

  knob.board->turn(1);
  assert(knob.navigator.page() == Page::wifi && knob.navigator.code() == "WIFI:T:nopass;S:Fake Knob;;");
  assert(knob.board->shown == 2 && knob.board->clicks.size() == 1);
  knob.fits_the_round_screen();

  // The moment a phone joins the Wi-Fi, the screen moves on by itself.
  knob.board->change(with_joined(clean, 1));
  assert(knob.navigator.page() == Page::joined && knob.board->shown == 3);
  assert(knob.board->logged.back() == "Showing the instruction, because a phone joined the knob's Wi-Fi");
  knob.fits_the_round_screen();

  // The knob's page is there without a home network ever being saved. The games follow, which
  // say that a blank card has none and that a tap opens nothing, and then the settings.
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::page && knob.navigator.code() == "http://knob.test/");
  knob.fits_the_round_screen();
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::directory && knob.navigator.code().empty());
  knob.fits_the_round_screen();
  knob.board->tap(180, 180);
  assert(knob.navigator.page() == Page::directory && knob.board->shown == 5);
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::settings && knob.navigator.code() == "http://knob.test/config?k=1");
  knob.fits_the_round_screen();

  // The factory reset is the last page: another twist changes nothing, and draws nothing.
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::reset && knob.navigator.code().empty());
  knob.fits_the_round_screen();
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::reset && knob.board->shown == 7 && knob.board->clicks.size() == 5);

  // A second phone joining doesn't take the screen away from whoever is using it.
  knob.board->change(with_joined(clean, 2));
  assert(knob.navigator.page() == Page::reset);
}

void a_twist_moves_one_page_however_fast() {
  Knob knob(clean);
  knob.board->turn(5);
  assert(knob.navigator.page() == Page::wifi);
  knob.board->turn(-5);
  assert(knob.navigator.page() == Page::welcome);
  knob.board->turn(-1);
  assert(knob.navigator.page() == Page::welcome && knob.board->shown == 3);
}

void the_instruction_says_whether_anyone_has_joined() {
  Knob knob(clean);
  knob.board->turn(1);
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::joined);
  const Frame nobody = *knob.board->frame;
  knob.fits_the_round_screen();

  // Already past the Wi-Fi code, so the page stays, but it is drawn again with the news.
  knob.board->change(with_joined(clean, 1));
  assert(knob.navigator.page() == Page::joined && *knob.board->frame != nobody);
  knob.board->change(with_joined(clean, 12));
  knob.fits_the_round_screen();
}

void the_settings_link_is_asked_for_on_reaching_its_page() {
  Knob knob(with_joined(fallen_back, 1));
  for (const Page expected : {Page::wifi, Page::joined, Page::page, Page::directory, Page::settings}) {
    knob.board->turn(1);
    assert(knob.navigator.page() == expected);
    knob.fits_the_round_screen();
    if (expected == Page::page) assert(knob.navigator.code() == "http://knob.test/");
  }

  // The settings link carries a key. It is asked for once on reaching the page, not each time
  // the page is drawn, because asking ends the link before.
  const std::string link = knob.navigator.code();
  assert(link == "http://knob.test/config?k=1");
  knob.board->change(with_joined(fallen_back, 2));
  assert(knob.navigator.code() == link);

  knob.board->turn(-1);
  knob.board->turn(1);
  assert(knob.navigator.code() == "http://knob.test/config?k=2");
}

void on_a_home_network_there_is_the_page_then_the_settings() {
  Knob knob(at_home);
  assert(knob.navigator.page() == Page::page && knob.navigator.code() == "http://10.0.0.7/");
  knob.fits_the_round_screen();
  knob.board->turn(-1);
  assert(knob.navigator.page() == Page::page);

  knob.board->turn(1);
  assert(knob.navigator.page() == Page::directory);
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::settings && knob.navigator.code() == "http://10.0.0.7/config?k=1");
  knob.fits_the_round_screen();

  // No page there is a Wi-Fi code: the only Wi-Fi the knob gives out is its own.
  assert(knob.navigator.code().rfind("WIFI:", 0) != 0);
}

void the_pages_follow_the_network() {
  // The home network is found while the Wi-Fi code is showing: that page no longer exists.
  Knob knob(fallen_back);
  knob.board->turn(1);
  knob.board->change(at_home);
  assert(knob.navigator.page() == Page::page && knob.navigator.code() == "http://10.0.0.7/");

  // The settings link is replaced when the knob's address changes under it.
  knob.board->turn(1);
  knob.board->turn(1);
  assert(knob.navigator.code() == "http://10.0.0.7/config?k=1");
  Network moved = at_home;
  moved.address = "http://10.0.0.8";
  knob.board->change(moved);
  assert(knob.navigator.code() == "http://10.0.0.8/config?k=2");

  // Saving a home network on a clean knob leaves the link alone: the page that was opened
  // from it is the one doing the saving, and must go on working.
  Knob fresh(with_joined(clean, 1));
  for (int twist = 0; twist < 5; ++twist) fresh.board->turn(1);
  assert(fresh.navigator.code() == "http://knob.test/config?k=1");
  fresh.board->change(with_joined(fallen_back, 1));
  assert(fresh.navigator.page() == Page::settings && fresh.navigator.code() == "http://knob.test/config?k=1");
}

// A knob on its factory reset page, which is the last.
struct AtReset : Knob {
  AtReset() : Knob(at_home) {
    for (int twist = 0; twist < 3; ++twist) board->turn(1);
    assert(navigator.page() == Page::reset);
  }
  // Does one thing, and says whether the screen changed.
  template <typename Action>
  bool changes(Action action) {
    const Frame before = *board->frame;
    action();
    fits_the_round_screen();
    return *board->frame != before;
  }
  bool tap() { return changes([&] { board->tap(180, 180); }); }
  bool twist(int detents) { return changes([&] { board->turn(detents); }); }
  bool cancelled() const { return board->logged.back().rfind("Factory reset cancelled", 0) == 0; }
};

void a_factory_reset_takes_two_taps_a_twist_left_and_a_twist_right() {
  AtReset knob;
  // Each step changes what the page says, and nothing is forgotten until the last.
  assert(knob.tap() && knob.board->resets == 0);
  assert(knob.tap() && knob.board->resets == 0);
  assert(knob.twist(-1) && knob.board->resets == 0);
  assert(knob.twist(1) && knob.board->resets == 1);
  assert(knob.navigator.page() == Page::reset);

  // The knob is about to restart: nothing more is taken.
  assert(!knob.tap() && !knob.twist(-1) && knob.board->resets == 1);

  // Two quick taps reach the knob as a tap and a double tap.
  AtReset quick;
  quick.board->tap(180, 180);
  quick.board->touch(Gesture::double_tap, {180, 180}, {180, 180});
  quick.board->turn(-1);
  quick.board->turn(1);
  assert(quick.board->resets == 1);
}

void a_wrong_action_cancels_the_factory_reset() {
  // Each of these goes wrong at a different step. The page stays, says so, and forgets nothing.
  const auto wrong = [](void (*actions)(AtReset &)) {
    AtReset knob;
    actions(knob);
    assert(knob.cancelled() && knob.board->resets == 0 && knob.navigator.page() == Page::reset);

    // Having been cancelled, it starts from the beginning: the rest of the old try does nothing.
    knob.twist(1);
    assert(knob.board->resets == 0);
  };
  wrong([](AtReset &knob) { knob.tap(), knob.twist(-1); });                           // A twist where the second tap goes.
  wrong([](AtReset &knob) { knob.tap(), knob.board->touch(Gesture::west, {300, 180}, {60, 180}); });  // A swipe there.
  wrong([](AtReset &knob) { knob.tap(), knob.tap(), knob.twist(1); });                 // Right before left.
  wrong([](AtReset &knob) { knob.tap(), knob.tap(), knob.tap(); });                    // A third tap.
  wrong([](AtReset &knob) { knob.tap(), knob.tap(), knob.twist(-1), knob.twist(-1); });  // Left twice.
  wrong([](AtReset &knob) { knob.tap(), knob.tap(), knob.twist(-1), knob.tap(); });    // A tap where the last twist goes.
  wrong([](AtReset &knob) { knob.tap(), knob.tap(), knob.board->touch(Gesture::hold, {180, 180}, {180, 180}); });

  // A cancelled try can be followed by a good one.
  AtReset knob;
  knob.tap(), knob.twist(1);
  assert(knob.cancelled() && knob.navigator.page() == Page::reset);
  knob.tap(), knob.tap(), knob.twist(-1), knob.twist(1);
  assert(knob.board->resets == 1);
}

void the_factory_reset_page_is_left_alone_until_it_is_tapped() {
  AtReset knob;
  // A swipe, a hold or a drag before the first tap is nothing, and a twist is still a twist.
  knob.board->touch(Gesture::moving, {300, 180}, {200, 180});
  knob.board->touch(Gesture::west, {300, 180}, {60, 180});
  knob.board->touch(Gesture::hold, {180, 180}, {180, 180});
  assert(knob.board->shown == 4);
  knob.board->turn(-1);
  assert(knob.navigator.page() == Page::settings);

  // Taps on the other pages are nothing, and don't count towards a reset.
  knob.board->tap(180, 180);
  knob.board->tap(180, 180);
  knob.board->turn(1);
  knob.board->turn(-1);
  assert(knob.navigator.page() == Page::settings && knob.board->resets == 0);

  // A drag's movements, while the reset is under way, are not actions of their own.
  knob.board->turn(1);
  knob.tap();
  knob.board->touch(Gesture::moving, {180, 180}, {185, 180});
  knob.tap(), knob.twist(-1), knob.twist(1);
  assert(knob.board->resets == 1);
}

void a_wifi_name_is_escaped_in_its_code() {
  Network awkward = clean;
  awkward.wifi_name = "Ann's; \"net\": a\\b,c";
  Knob knob(awkward);
  knob.board->turn(1);
  assert(knob.navigator.code() == R"(WIFI:T:nopass;S:Ann's\; \"net\"\: a\\b\,c;;)");
}

// A pack the navigator offers. Its game is never run here, so it needn't be a real one.
std::vector<uint8_t> game_pack(const std::string &title, std::map<std::string, std::vector<uint8_t>> more = {}) {
  more["title"] = bytes_of(title + "\n");
  more["game.wasm"] = bytes_of("not a module");
  return make_pack(more);
}

// A knob on a home network with these games on its card, and the games open at the first.
struct InGames : Knob {
  explicit InGames(Card card) : Knob(at_home, std::move(card)) {
    board->turn(1);
    assert(navigator.page() == Page::directory);
    fits_the_round_screen();
    board->tap(180, 180);
    assert(navigator.page() == Page::game);
  }
};

void the_games_open_from_their_page_and_a_hold_goes_back() {
  InGames knob({{"games/alpha.pack", game_pack("Alpha")},
                {"games/beta.pack", game_pack("Beta", {{"description", bytes_of("A game for the test,\nwith a line to wrap\n")}})}});
  assert(knob.logged("Showing Alpha's page, because the games were opened"));
  knob.fits_the_round_screen();

  // A twist moves between the games and never out of them.
  knob.board->turn(-1);
  assert(knob.navigator.page() == Page::game && knob.board->shown == 3);
  knob.board->turn(1);
  assert(knob.logged("Showing Beta's page, because the knob was turned") && knob.board->shown == 4);
  knob.fits_the_round_screen();
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::game && knob.board->shown == 4);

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
  assert(knob.board->shown == 5);  // Beta is still the last: the twist drew nothing.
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

  // A game for the knob alone objects to a table with anyone at it. One that says nothing the
  // knob can read is for any table.
  knob.board->turn(-1);
  knob.board->tap(180, 180);
  assert(knob.logged("Objecting to Alone: Played on the knob alone, and 4 are at the table"));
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

void eight_games_are_marked_by_a_ring() {
  const auto card = [](int games) {
    Knob::Card card;
    for (int game = 0; game < games; ++game) card["games/game" + std::to_string(game) + ".pack"] = game_pack("Game " + std::to_string(game));
    return card;
  };

  // Seven fit as dots, and the first is lit.
  InGames few(card(7));
  assert(few.pixel(180 - 6 * 8, 332) == white && few.pixel(180, 10) != white);

  // With eight the solid part of the ring starts at the top, and goes round with the page.
  InGames many(card(8));
  assert(many.pixel(180, 10) == white && many.pixel(180, 350) != white);
  many.fits_the_round_screen();
  for (int twist = 0; twist < 4; ++twist) many.board->turn(1);
  assert(many.pixel(180, 10) != white && many.pixel(180, 350) == white);
  many.fits_the_round_screen();
}

}  // namespace

int main() {
  a_clean_knob_brings_a_phone_to_its_page();
  a_twist_moves_one_page_however_fast();
  the_instruction_says_whether_anyone_has_joined();
  the_settings_link_is_asked_for_on_reaching_its_page();
  on_a_home_network_there_is_the_page_then_the_settings();
  the_pages_follow_the_network();
  a_factory_reset_takes_two_taps_a_twist_left_and_a_twist_right();
  a_wrong_action_cancels_the_factory_reset();
  the_factory_reset_page_is_left_alone_until_it_is_tapped();
  a_wifi_name_is_escaped_in_its_code();
  the_games_open_from_their_page_and_a_hold_goes_back();
  the_games_follow_the_card();
  the_knob_objects_when_the_table_is_the_wrong_size();
  a_page_with_no_picture_is_given_one();
  eight_games_are_marked_by_a_ring();
}
