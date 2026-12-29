// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the navigator does: the pages there are, and what a twist, a touch, a newcomer or a
// change of network or card does to them. drawing.cpp draws them.
#include "../navigator.h"

#include <algorithm>
#include <iterator>
#include "../guide.h"
#include "../marshal.h"

namespace engine {
namespace {

constexpr const char *names[] = {"the welcome",   "the Wi-Fi code", "the instruction",   "the page's code",   "the games",       "the picked game",
                                 "a game's page", "the objection",  "the settings code", "the factory reset", "the About page",  "the dev page",      "the pass-on page",
                                 "the evening's leaderboard", "What next", "the update"};

}  // namespace

void Navigator::start(Console &console) {
  console_ = &console;
  network_ = console.network();
  welcome_ = console.welcome_words();
  bare_ = console.welcome_bare();
  accepted_ = console.accepted();
  dev_ = console.dev_pictures();
  arrange();
  tell_phones();
  if (console.games().empty()) return show(0, "the knob started");
  // A welcome the knob was given follows the film too, until the knob is touched. Until
  // 2026.12.8 only a blank card's was held, so on a card with games a given welcome was never
  // seen at a start (owner, 2026-12-22). The knob's own welcome is not held over the games.
  std::vector<uint8_t> picture;
  holding_welcome_ = holding_welcome_ && (!welcome_.empty() || bare_ || console.welcome_picture(picture));
  game_ = std::max(0, index_of("trivia"));
  if (!accepted_) return show(first(Page::what_next), "the knob started");
  home("the knob started");
}

// Works out the pages there are now, from the network and who is about. False if the one that
// was showing is no longer among them, when the page's code is: the caller says why it is shown.
bool Navigator::arrange() {
  const Page was = pages_.empty() ? Page::welcome : pages_[at_];
  gathering_ = console_->seats() > 0;
  const bool resting = !gathering_ && console_->phones() == 0;
  if (!picked_.empty() && index_of(picked_) < 0) picked_.clear();  // Its game has left the card.

  // The boot twist reveals the guide. A blank card also needs its "No games" page.
  if (!accepted_) {
    pages_.clear();
    if (console_->games().empty()) pages_.push_back(Page::welcome);
    pages_.push_back(Page::what_next);
    const int kept = first(was);
    at_ = std::max(kept, 0);
    return kept >= 0;
  }

  pages_.clear();
  if (!gathering_) pages_.push_back(Page::welcome);
  // Updates, settings and reset are only for an unattended table. Another knob on a cable is
  // offered whoever is about: someone has just held the About page to look for it.
  if (const Update update = console_->update(); !update.news.empty() && (resting || system_ || update.clone)) pages_.push_back(Page::update);
  // While a big screen shows the joining codes to the whole room, the knob doesn't: it is
  // then only for choosing the game (owner, 2026-12-15). The screen's connection is the lease,
  // so a television that sleeps brings them back once the knob has seen it go.
  if (console_->big_screens() == 0) {
    if (network_.own) pages_.insert(pages_.end(), {Page::wifi, Page::joined});
    pages_.push_back(Page::page);
  }
  pages_.push_back(picked_.empty() ? Page::directory : Page::picked);
  if (!console_->scores().evening().empty()) pages_.push_back(Page::evening);
  if (resting || system_) pages_.insert(pages_.end(), {Page::settings, Page::reset});
  // Always there (owner, 2026-12-22): hiding it with the settings got in the way of everything
  // it is for, and it changes nothing by being looked at.
  pages_.push_back(Page::about);
  // Whoever is developing the knob has its page open on a computer, so this one doesn't rest.
  if (!dev_.empty()) pages_.push_back(Page::dev);

  // A pick takes the games' place in the round, and the games take it back.
  const Page games = picked_.empty() ? Page::directory : Page::picked;
  at_ = first(was == Page::directory || was == Page::picked ? games : was);
  // The games level opens at whatever was picked, and the picked page shows it.
  if (!picked_.empty() && !browsing_) game_ = index_of(picked_);
  if (at_ >= 0) return true;
  at_ = first(Page::page) >= 0 ? first(Page::page) : first(games);
  return false;
}

// Where the pass-on page leads: the first joining code, for the next person to scan, or the
// games when a big screen has taken the codes out of the round (the playtests of 2026-12-14
// spent a minute twisting to them).
int Navigator::onward() const {
  const int code = network_.own ? first(Page::wifi) : first(Page::page);
  return code >= 0 ? code : std::max(first(Page::picked), first(Page::directory));
}

// Where the first page of this kind is, or -1.
int Navigator::first(Page page) const {
  const auto found = std::find(pages_.begin(), pages_.end(), page);
  return found == pages_.end() ? -1 : static_cast<int>(found - pages_.begin());
}

int Navigator::index_of(const std::string &game) const {
  const std::vector<Choice> &games = console_->games();
  const auto found = std::find_if(games.begin(), games.end(), [&](const Choice &choice) { return choice.name == game; });
  return found == games.end() ? -1 : static_cast<int>(found - games.begin());
}

void Navigator::go(Place place) {
  if (place == Place::home) {
    show(std::max(0, first(Page::welcome)), "Home was chosen");
  } else if (place == Place::up) {
    // What a hold did before it opened the menu: up from the games to the round, and from
    // the round back to the game that was last looked at.
    if (!accepted_ || careful() || page() == Page::about || console_->games().empty()) return;
    if (objecting_) browsing_ ? browse(game_, "the objection was held") : show(at_, "the objection was held");
    else if (browsing_ || page() == Page::picked) show(onward(), "Join was opened");
    else home("the menu was closed");
  } else {
    system_ = true;
    arrange();
    const Page page = place == Place::settings ? Page::settings : place == Place::reset ? Page::reset : Page::about;
    if (const int at = first(page); at >= 0) show(at, "System opened it");
  }
  console_->redraw();
}

void Navigator::show(int at, const std::string &why) {
  at_ = at;
  // System's pages leave the round again once any other page is shown.
  if (system_ && pages_[at_] != Page::settings && pages_[at_] != Page::reset && pages_[at_] != Page::about && pages_[at_] != Page::update) system_ = false, arrange();
  if (eye_at_) console_->wake_at(Board::never);
  eye_at_ = 0;
  passed_ = browsing_ = objecting_ = false;
  if (pages_[at_] == Page::settings) settings_link_ = console_->config_link();
  step_ = 0;
  if (!careful() && reset_ != Reset::idle && reset_ != Reset::done) {
    reset_ = Reset::idle;
    console_->log(std::string(careful_) + " cancelled: its page went, because " + why);
  }
  cancelled_ = false;
  console_->log(std::string("Showing ") + names[static_cast<int>(pages_[at_])] + ", because " + why);
  console_->redraw();
}

// The menu and the carousel share one selection, even if the card changed in the menu.
void Navigator::home(const std::string &why) {
  if (!picked_.empty()) return show(first(Page::picked), why);
  if (console_->games().empty()) return show(std::max(0, first(Page::directory)), why);
  at_ = first(Page::directory);
  passed_ = false;
  const int same = index_of(browsed_);
  browse(same >= 0 ? same : std::min(game_, static_cast<int>(console_->games().size()) - 1), why);
}

void Navigator::browse(int game, const std::string &why) {
  eye_at_ = 0;
  game_ = game;
  browsed_ = chosen().name;
  browsing_ = true;
  objecting_ = false;
  console_->log("Showing " + chosen().title + "'s page, because " + why);
  console_->redraw();
}

// A game's page was tapped: it plays, unless the knob has to object first.
void Navigator::tap_to_play() {
  if (objecting_ || console_->seats() == 0 || chosen().suits(console_->seats())) return play("its page was tapped");

  objecting_ = true;
  console_->click(Click::tick);
  console_->log("Objecting to " + chosen().title + ": " + made_for(chosen()) + ", and " + at_the_table(console_->seats(), "nobody is at the table"));
  console_->redraw();
}

void Navigator::play(const char *why) {
  console_->wake_at(Board::never);
  eye_at_ = 0;
  played_ = browsed_ = chosen().name;
  browsing_ = true;
  objecting_ = false;
  picked_.clear();  // Used up, whichever game is played.
  arrange();
  // Each picture is a whole screen's worth of memory, which the game may want.
  pictures_.clear();
  console_->click(Click::tap);
  console_->log("Starting " + chosen().title + ", because " + why);
  console_->play(chosen());
}

// Tells the phones what was picked, and the marshal what may be.
void Navigator::tell_phones() {
  const int picked = picked_.empty() ? -1 : index_of(picked_);
  std::string state = "{\"picked\":";
  state += picked < 0 ? "null" : "{\"name\":" + quoted(picked_) + ",\"title\":" + quoted(console_->games()[picked].title) + "}";

  std::string games = ",\"games\":[";
  for (const Choice &game : console_->games())
    games += (games.back() == '[' ? "{\"name\":" : ",{\"name\":") + quoted(game.name) + ",\"title\":" + quoted(game.title) +
             ",\"description\":" + quoted(game.description) + "}";

  // A big screen shows the joining codes as well, where the whole room can scan them: on the
  // knob only whoever holds it can. It is told first, or it would be told the phones' too.
  std::string codes = ",\"codes\":[";
  const auto code = [&](const char *step, const std::string &wifi, const std::string &text) {
    codes += std::string(codes.back() == '[' ? "" : ",") + "{\"step\":" + quoted(step) + ",\"wifi\":" + quoted(wifi) + ",\"rows\":[";
    for (const std::string &row : qr_rows(text)) codes += (codes.back() == '[' ? "" : ",") + quoted(row);
    codes += "]}";
  };
  if (network_.own) code("Join the Wi-Fi", network_.wifi_name, wifi_code(network_.wifi_name));
  code("Open the page", network_.own ? network_.wifi_name : "", network_.address + "/");
  console_->tell(-2, state + codes + "]}");
  console_->tell(-1, state + "}");
  for (int seat = 0; seat < console_->seats(); ++seat) console_->tell(seat, seat == console_->marshal() ? state + games + "]}" : state + "}");
}

// One step of the careful gesture, on the factory reset's page or the update's. `right` says
// whether what was done is what comes next.
void Navigator::reset_step(bool right, const char *done) {
  const bool update = pages_[at_] == Page::update;
  careful_ = !update ? "Factory reset" : console_->update().clone ? "The clone" : "The update";
  if (!right) {
    reset_ = Reset::idle;
    cancelled_ = true;
    console_->click(Click::tick);
    console_->log(std::string(careful_) + " cancelled: " + done);
  } else {
    reset_ = static_cast<Reset>(static_cast<int>(reset_) + 1);
    cancelled_ = false;
    console_->click(Click::tap);
    console_->log(std::string(careful_) + ": " + done);
    if (reset_ == Reset::done) update ? console_->install_update() : console_->factory_reset();
  }
  console_->redraw();
}

// Moves through the first instructions by a step. False if that leaves them at the top, for
// the welcome.
bool Navigator::read_on(int by) {
  const int to = step_ + by;
  if (to < 0) return false;
  if (to >= static_cast<int>(std::size(what_next))) return true;
  step_ = to;
  console_->click(Click::tick);
  console_->redraw();
  return true;
}

// The first instructions were accepted: the usual round takes their place, from its first page
// after the welcome.
void Navigator::accept() {
  accepted_ = true;
  if (!console_->accept()) console_->log("The card can't be written to, so the instructions are shown again after a restart");
  arrange();
  console_->click(Click::tap);
  if (!console_->games().empty()) return home("the instructions were accepted");
  show(pages_[0] == Page::welcome ? 1 : 0, "the instructions were accepted");
}

void Navigator::touched(const Touch &touch) {
  // A drag's movements are not actions of their own: the swipe that ends it is.
  if (touch.gesture == Gesture::moving) return;
  // The second of two quick taps is told as a double tap.
  const bool tap = touch.gesture == Gesture::tap || touch.gesture == Gesture::double_tap;
  // A swipe across the glass is a twist: to the left is on, as a page is turned. It is what
  // people try first on a screen (three of them, in the playtests of 2026-12-14). Not once a
  // factory reset is under way, where anything but what is asked for must cancel it.
  const bool across = touch.gesture == Gesture::west || touch.gesture == Gesture::east;
  if (across && (reset_ == Reset::idle || reset_ == Reset::done)) return turned(touch.gesture == Gesture::west ? 1 : -1);
  if (holding_welcome_) {
    // A tap must never operate a hidden page. Over the games it puts the welcome away, as a
    // twist does: a welcome with a picture and no words says nothing of twisting.
    if (console_->games().empty()) return;
    holding_welcome_ = false;
    console_->click(Click::tick);
    return console_->redraw();
  }

  if (tap && page() == Page::game && eye_at_ && console_->now() >= eye_at_) {
    return browse(game_, "the eye was tapped");
  }
  // A hold opens the engine's menu, whose Back goes up from the games (go()). Here it does
  // only what any wrong action does on a careful page, which is to cancel what was under way.
  if (touch.gesture == Gesture::hold && !careful()) return;
  if (passed_) {
    if (!tap) return;
    console_->click(Click::tap);
    return show(onward(), "the knob was passed on");
  }
  if (browsing_ || objecting_ || pages_[at_] == Page::picked) {
    if (tap) tap_to_play();
    return;
  }
  if (pages_[at_] == Page::directory) {
    if (!tap || console_->games().empty()) return;
    console_->click(Click::tap);
    return home("the games were opened");
  }
  if (pages_[at_] == Page::what_next) {
    // A finger moving up the screen reads on, as a twist to the right does.
    if (touch.gesture == Gesture::north) read_on(1);
    if (touch.gesture == Gesture::south) read_on(-1);
    if (tap && step_ == static_cast<int>(std::size(what_next)) - 1) accept();
    return;
  }
  if (pages_[at_] == Page::dev) {
    if (!tap) return;
    dev_at_ = (dev_at_ + 1) % static_cast<int>(dev_.size());
    console_->click(Click::tap);
    console_->log("Showing " + dev_[dev_at_] + " on the dev page, because it was tapped");
    return console_->redraw();
  }
  // A hold on the About page looks for an update again, and for another knob on a cable to
  // clone this one onto. Nothing on the page says so.
  if (pages_[at_] == Page::about && touch.gesture == Gesture::hold) {
    console_->click(Click::tick);
    console_->log("Looking for an update and for a knob on the cable, because the About page was held");
    return console_->look_for_update();
  }
  if (!careful() || reset_ == Reset::done) return;

  if (reset_ == Reset::idle) {
    if (tap) reset_step(true, "tapped once");
  } else if (reset_ == Reset::tapped) {
    reset_step(tap, tap ? "tapped twice" : "the screen was touched another way");
  } else {
    reset_step(false, "the screen was touched when a twist was wanted");
  }
}

// One page for each event, however far the knob went, so a quick twist can't skip a page.
void Navigator::turned(int detents) {
  if (holding_welcome_) {
    holding_welcome_ = false;
    // The next turn reveals the restored page instead of skipping past it.
    if (page() != Page::welcome) {
      console_->click(Click::tick);
      return console_->redraw();
    }
  }
  if (passed_) {
    console_->click(Click::tick);
    return show(onward(), "the knob was passed on");
  }
  if (objecting_ && !browsing_) {
    console_->click(Click::tick);
    return show(at_, "the knob was turned");
  }
  if (browsing_) {
    const int count = static_cast<int>(console_->games().size());
    // Every detent counts (owner, 2026-12-27): a spin gives several in one event, while the
    // last page was drawn, and it used to move one game whatever their number.
    const int to = ((game_ + detents) % count + count) % count;
    if (to == game_ && !objecting_ && console_->now() < eye_at_) return;
    console_->click(Click::tick);
    return browse(objecting_ ? game_ : to, "the knob was turned");
  }
  if (reset_ == Reset::done) return;
  if (reset_ == Reset::tapped) return reset_step(false, "the knob was turned when a tap was wanted");
  if (reset_ == Reset::armed) return reset_step(detents < 0, detents < 0 ? "twisted left" : "twisted right first");
  if (reset_ == Reset::left) {
    const char *done = pages_[at_] != Page::update ? "twisted right, so everything is forgotten"
                       : console_->update().clone ? "twisted right, so the other knob is made a clone" : "twisted right, so it is installed";
    return reset_step(detents > 0, detents > 0 ? done : "twisted left again");
  }

  if (pages_[at_] == Page::what_next && read_on(detents > 0 ? 1 : -1)) return;

  // One page a twist however fast, so that a spin doesn't go past a joining code
  // (navigator_test.cpp). The games above move by every detent.
  const int to = std::clamp(at_ + (detents > 0 ? 1 : -1), 0, static_cast<int>(pages_.size()) - 1);
  if (to == at_) return;

  console_->click(Click::tick);
  show(to, "the knob was turned");
}

// Someone new is at the table. While the knob is going round for people to join, it says so
// and asks to be passed on. Anywhere else the page is only drawn again, with the new count,
// unless the marshal has taken the page away.
bool Navigator::seated(int seat) {
  const Page showing = page();
  newcomer_ = console_->seat_name(seat);
  const bool kept = arrange();
  tell_phones();  // The newcomer's phone is told this once it is in the seat.

  if (showing == Page::wifi || showing == Page::joined || showing == Page::page || showing == Page::passed) {
    passed_ = true;
    console_->click(Click::tap);
    console_->log("Showing the pass-on page, because " + newcomer_ + " took a seat");
  } else if (!kept && !browsing_) {
    show(at_, newcomer_ + " took a seat");
  }
  // The newcomer may be the one the game was short of.
  if (objecting_ && chosen().suits(console_->seats())) objecting_ = false;
  console_->redraw();
  return true;
}

// Only the marshal may pick, and only a game that is on the card. The marshal may start what
// they picked too, with no tap on the knob (owner, 2026-12-22), and the knob doesn't object
// to the table's size then: the objection is for whoever taps, and the marshal chose it.
void Navigator::said(int seat, std::string_view message) {
  if (!accepted_) return;
  const std::string who = console_->seat_name(seat);
  if (message == "start") {
    if (seat != console_->marshal()) return console_->log(who + " can't start the game: only the marshal can");
    if (picked_.empty()) return console_->log(who + " started a game with none picked");
    game_ = index_of(picked_);
    passed_ = false;
    return play("the marshal started it");
  }
  if (message != "pick" && message.substr(0, 5) != "pick ") return console_->log("A phone said something the navigator doesn't know: " + std::string(message.substr(0, 40)));
  if (seat != console_->marshal()) return console_->log(who + " can't pick the game: only the marshal can");
  const std::string name(message.substr(std::min<size_t>(5, message.size())));
  if (!name.empty() && index_of(name) < 0) return console_->log(who + " picked a game that isn't on the card: " + name.substr(0, 40));
  if (name == picked_) return;

  picked_ = name;
  console_->log(name.empty() ? who + " took back the pick" : who + " picked " + console_->games()[index_of(name)].title);
  // A pick brings the knob to the picked game, from the joining pages as well and out of the
  // games if they are open, so that the next tap plays it. In the playtests of 2026-12-14 one
  // pick sat three twists away for nine minutes, and another was lost to a tap on the game
  // that was being looked at. The pass-on page stays, because someone is being handed the knob.
  const bool brought = !name.empty() && !passed_;
  if (brought) browsing_ = false;  // So that arrange() opens the picked page at the pick.
  arrange();
  tell_phones();
  if (brought) return show(first(Page::picked), "the pick changed");
  if (objecting_ && !browsing_) return show(at_, "the pick changed");  // The objection was to the last pick.
  console_->redraw();
}

void Navigator::network_changed() {
  const Network before = network_;
  network_ = console_->network();

  const Page was = pages_[at_];
  tell_phones();  // The big screens' codes are for the network as it is now.
  if (!arrange()) return show(at_, "the network changed");
  if (passed_) return console_->redraw();
  if (before.joined == 0 && network_.joined > 0 && (was == Page::welcome || was == Page::wifi) && first(Page::joined) >= 0)
    return show(first(Page::joined), "a phone joined the knob's Wi-Fi");
  // The link on show leads to the old address.
  if (was == Page::settings && network_.address != before.address) return show(at_, "the knob's address changed");
  console_->redraw();
}

void Navigator::games_changed() {
  pictures_.clear();  // A pack that was replaced may have a new picture, and so may the welcome.
  welcome_ = console_->welcome_words();
  bare_ = console_->welcome_bare();
  dev_ = console_->dev_pictures();
  dev_at_ = std::min(dev_at_, std::max(0, static_cast<int>(dev_.size()) - 1));
  const bool kept = arrange();
  tell_phones();
  if (console_->games().empty() && (browsing_ || objecting_ || passed_)) return home("the last game left the card");
  if (!browsing_) return kept ? console_->redraw() : show(at_, "the picked game left the card");

  // The page stays on the same game if it is still there, and otherwise on the one now in its place.
  const std::vector<Choice> &games = console_->games();
  const int same = index_of(browsed_);
  if (same < 0) return browse(std::min(game_, static_cast<int>(games.size()) - 1), "its game left the card");
  game_ = same;
  console_->redraw();
}

// The board found an update, or an install got further. One that has failed gives the page
// back to be tried again.
void Navigator::update_changed() {
  // Each step of an install is felt, since a hand is on the knob and nothing else moves: a
  // faint click for each hundredth, a tick for each tenth and a tap at the end.
  const Update update = console_->update();
  const int percent = update.installing ? update.percent : -1;
  if (percent > std::max(felt_, 0)) console_->click(percent >= 100 ? Click::tap : percent / 10 > felt_ / 10 ? Click::tick : Click::faint);
  felt_ = percent;

  if (pages_[at_] == Page::update && reset_ == Reset::done && !console_->update().installing) reset_ = Reset::idle;
  if (!arrange()) return show(at_, "there is no longer an update");
  console_->redraw();
}

void Navigator::table_changed() {
  eye_at_ = 0;
  const bool emptied = gathering_ && console_->seats() == 0;
  if (emptied) picked_.clear();
  const bool kept = arrange();
  tell_phones();
  if (!accepted_) return console_->redraw();
  if (emptied && !console_->games().empty()) return home("the table emptied");
  if (emptied) return show(0, "the table emptied");
  if (!kept && !browsing_ && !passed_) return show(at_, "the phones at the table changed");
  console_->redraw();
}

}  // namespace engine
