// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the navigator's round of pages does, played on the fake board through the engine. Prints nothing and
// exits 0 when it passes. Run it with tools/test.
#include "power.h"
#include "test_knob.h"

using namespace engine;

namespace {

void the_dial_keeps_the_welcome_while_the_lobby_changes() {
  Knob knob(clean);
  const auto welcome = std::make_unique<Frame>(*knob.board->frame);
  knob.navigator.hold_welcome();
  knob.board->change(with_joined(clean, 1));
  assert(knob.navigator.page() == Page::joined);
  assert(*knob.board->frame == *welcome);
  knob.board->tap(180, 180);
  assert(*knob.board->frame == *welcome);
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::joined && *knob.board->frame != *welcome);
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::page);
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

  knob.board->turn(1);
  assert(knob.navigator.page() == Page::reset && knob.navigator.code().empty());
  knob.fits_the_round_screen();

  // The About page is the last: another twist changes nothing, and draws nothing. A twist
  // back is to the factory reset, where the rest of this is done.
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::about && knob.navigator.code().empty());
  knob.fits_the_round_screen();
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::about && knob.board->shown == 8 && knob.board->clicks.size() == 6);
  knob.board->turn(-1);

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
  assert(knob.navigator.page() == Page::welcome);
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::page && knob.navigator.code() == "http://10.0.0.7/");
  knob.fits_the_round_screen();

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
    for (int twist = 0; twist < 4; ++twist) board->turn(1);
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
  // A swipe up or a drag before the first tap is nothing, and a twist is still a twist.
  knob.board->touch(Gesture::moving, {300, 180}, {200, 180});
  knob.board->touch(Gesture::north, {180, 300}, {180, 60});
  assert(knob.board->shown == 5);
  // A hold opens the menu, as it does everywhere, and a swipe to the right puts it away.
  knob.board->touch(Gesture::hold, {180, 180}, {180, 180});
  knob.board->touch(Gesture::east, {60, 180}, {300, 180});
  assert(knob.navigator.page() == Page::reset && knob.board->resets == 0);
  // So is a swipe across: to the left goes on, as a twist to the right does, and to the right back.
  knob.board->touch(Gesture::west, {300, 180}, {60, 180});
  assert(knob.navigator.page() == Page::about);
  knob.board->touch(Gesture::east, {60, 180}, {300, 180});
  assert(knob.navigator.page() == Page::reset && knob.board->resets == 0);
  knob.board->turn(-1);
  assert(knob.navigator.page() == Page::settings);

  // Taps on the other pages are nothing, and don't count towards a reset.
  knob.board->tap(180, 180);
  knob.board->tap(180, 180);
  knob.board->turn(1);
  knob.board->turn(-1);
  assert(knob.navigator.page() == Page::settings && knob.board->resets == 0);

  // Once the reset is under way a swipe across is the wrong thing, as any other is, and cancels it.
  knob.board->turn(1);
  knob.tap();
  knob.board->touch(Gesture::west, {300, 180}, {60, 180});
  assert(knob.cancelled() && knob.navigator.page() == Page::reset);
  knob.board->turn(-1);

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

}  // namespace

// An update the board has found is a page after the welcome, installed as carefully as the
// knob is reset, and never otherwise.
void an_update_has_a_page_and_is_installed_with_the_careful_gesture() {
  Knob knob(at_home);
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::page && knob.board->installs == 0);

  // It comes into the round without moving the knob from where it is.
  knob.board->offer({"Knob OS, the second chip, the knob's pages and 12 games", "", false, "2026.12.2", -1});
  assert(knob.navigator.page() == Page::page);
  knob.board->turn(-1);
  assert(knob.navigator.page() == Page::update);
  knob.fits_the_round_screen();
  knob.board->turn(-1);
  assert(knob.navigator.page() == Page::welcome);
  knob.board->turn(1);

  // A wrong action cancels it, and the four right ones install it, once.
  knob.board->tap(180, 180);
  knob.board->turn(1);
  assert(knob.board->logged.back() == "The update cancelled: the knob was turned when a tap was wanted" && knob.navigator.page() == Page::update);
  knob.board->tap(180, 180), knob.board->tap(180, 180), knob.board->turn(-1);
  assert(knob.board->installs == 0);
  knob.board->turn(1);
  assert(knob.board->installs == 1 && knob.board->logged.back() == "The update: twisted right, so it is installed");
  knob.board->tap(180, 180), knob.board->turn(1);
  assert(knob.board->installs == 1 && knob.navigator.page() == Page::update);

  // It says how the install goes. One that fails gives the page back, to be tried again.
  knob.board->offer({"Knob OS", "Fetching Knob OS", true, "2026.12.2", -1});
  knob.fits_the_round_screen();
  // Each hundredth of it is felt faintly, each tenth as a tick, and the end of each of its
  // two parts as a tap. The second part begins again from nothing.
  knob.board->clicks.clear();
  for (int percent : {0, 1, 9, 10, 55, 99, 100, 0, 30, 100}) knob.board->offer({"Knob OS", "Downloading", true, "2026.12.2", percent});
  assert((knob.board->clicks == std::vector<Click>{Click::faint, Click::faint, Click::tick, Click::tick, Click::tick, Click::tap, Click::tick, Click::tap}));

  knob.board->offer({"Knob OS", "Not updated: the release couldn't be reached. Nothing was changed.", false, "2026.12.2", -1});
  knob.fits_the_round_screen();
  knob.board->tap(180, 180), knob.board->tap(180, 180), knob.board->turn(-1), knob.board->turn(1);
  assert(knob.board->installs == 2);

  // Another knob on a cable is offered on the same page, to be made a clone with the same gesture.
  knob.board->offer({"Another Knob is on the cable. Everything on it will be replaced", "", false, "", -1, true});
  assert(knob.navigator.page() == Page::update);
  knob.fits_the_round_screen();
  knob.board->tap(180, 180), knob.board->tap(180, 180), knob.board->turn(-1), knob.board->turn(1);
  assert(knob.board->installs == 3 && knob.board->logged.back() == "The clone: twisted right, so the other knob is made a clone");
  knob.board->offer({"Another Knob is on the cable. Everything on it will be replaced", "Filling the card", true, "", 47, true});
  knob.fits_the_round_screen();
  knob.board->offer({"Another Knob is on the cable. Everything on it will be replaced", "Not cloned: the other Knob's card hasn't room for what is on this one", false, "", -1, true});
  knob.fits_the_round_screen();

  // With nothing to install the page goes, and nobody at the table is offered one.
  knob.board->offer({});
  assert(knob.navigator.page() == Page::page);
  Knob passed(at_home);
  passed.board->offer({"Knob OS", "", false, "2026.12.2", -1});
  passed.board->say(passed.board->connect(), "hello");
  passed.board->turn(1);
  assert(passed.navigator.page() != Page::update);

  // A hold looks for nothing: it opens the menu, whose System has "Look for an update" as
  // its third line, and choosing that looks again and shows the About page (engine/menu.cpp).
  Knob about(at_home);
  about.board->touch(Gesture::hold, {180, 180}, {180, 180});
  assert(about.board->looks == 0);
  for (int twist = 0; twist < 5; ++twist) about.board->turn(1);
  about.board->tap(180, 196);
  for (int twist = 0; twist < 2; ++twist) about.board->turn(1);
  about.board->tap(180, 196);
  assert(about.board->looks == 1 && about.navigator.page() == Page::about);
}

// The About page has the picture of the knob's power beside the words for it (power.h).
void the_about_page_draws_the_power_it_is_told() {
  Knob knob(at_home);
  for (int twist = 0; twist < 5; ++twist) knob.board->turn(1);
  assert(knob.navigator.page() == Page::about);
  // How many of the screen's pixels are a colour, once the page has been drawn again.
  const auto count = [&](Power power, Colour colour) {
    knob.board->power = power;
    knob.board->turn(-1), knob.board->turn(1);
    int found = 0;
    for (int y = 0; y < screen_size; ++y) for (int x = 0; x < screen_size; ++x) found += knob.pixel(x, y) == colour;
    return found;
  };

  // A bar for each quarter, five pixels by nine, and the last one left is amber.
  for (int bars = 2; bars <= 4; ++bars) assert(count({Power::Source::battery, bars}, power_fill) == bars * 45);
  assert(count({Power::Source::battery, 1}, power_last) == 45 && count({Power::Source::battery, 1}, power_fill) == 0);
  // Empty is a red case with nothing in it, USB power a bolt and no bars, and a power that
  // isn't known no picture at all.
  assert(count({Power::Source::battery, 0}, power_empty) > 0 && count({Power::Source::battery, 0}, power_last) == 0);
  assert(count({Power::Source::usb, 3}, power_bolt) > 0 && count({Power::Source::usb, 3}, power_fill) == 0);
  assert(count({}, power_bolt) == 0 && count({}, power_fill) == 0 && count({}, power_empty) == 0);
  knob.fits_the_round_screen();
}

int main() {
  the_about_page_draws_the_power_it_is_told();
  the_dial_keeps_the_welcome_while_the_lobby_changes();
  an_update_has_a_page_and_is_installed_with_the_careful_gesture();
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
}
