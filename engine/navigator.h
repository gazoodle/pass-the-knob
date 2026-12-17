// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The navigator: the game the knob runs when no other is running. It is compiled into the
// firmware, so a knob with a blank card still shows its welcome. It gets a phone to the knob's
// pages, and starts a game from the card.
//
// The pages, one twist apart. Which are in the round depends on who is about: the players, who
// have seats at the table, and the phones with one of the knob's pages open, seated or not.
//
//   Clean       The knob is new, or has been reset: the welcome and "What next", its first
//               instructions (guide.h), and nothing else, whoever is about. A twist or a swipe
//               reads on through them a step at a time, and a tap on the last accepts them.
//               That is kept on the card, so they are not shown again until a factory reset.
//                 welcome, what next
//   Resting     Nobody at the table and no page open. The knob starts here, and comes back
//               here when the table empties (engine.h).
//                 welcome, [update], [Wi-Fi code, instruction], page code, games, settings
//                 code, reset, about
//               The update is there only while the board has found one (Board::update()).
//   Arriving    Nobody at the table yet, but a page is open: as resting, without the settings
//               code and the factory reset, which are not for a knob being passed round.
//   Gathering   One or more at the table: the joining pages and the games. The welcome has
//               done its work.
//                 [Wi-Fi code, instruction], page code, games
//               Once a game has given medals, the evening's leaderboard follows the games
//               (scores.h), until the table empties.
//   Picked      The marshal (table.h) picked a game on their phone. Its page takes the games'
//               place, and a tap there plays it.
//                 [Wi-Fi code, instruction], page code, the picked game
// The pages in brackets are only on the knob's own Wi-Fi. Both its codes stay in the round, so
// that someone already on the knob's Wi-Fi can twist past the first. While a big screen has its
// page open, the joining pages (the codes and the instruction) are not in the round at all: the
// big screen shows the codes to the whole room, and the knob is only for choosing the game
// (owner, 2026-12-15). They come back when the last big screen's connection goes, and the
// marshal can still put the codes on the knob's screen (engine.h). The settings code and the
// factory reset need nobody at the table as well as no page open, because a phone's page
// closes when its screen locks, mid-game. A pick is used up when a game is played.
//
// A swipe across the glass is a twist, to the left for on, everywhere but in a factory reset
// that is under way. A pick brings the knob to the picked game from wherever it is in the
// round or the games, unless it is asking to be passed on.
//
//   The welcome is the knob's own, or the one it was given (welcome/ on the card): its words,
//   and a picture behind them. A factory reset keeps it, as it keeps the games.
//   On the knob's own Wi-Fi: the code that joins a phone to the Wi-Fi, an instruction to twist
//   on, and the code for the knob's page. The screen moves to the instruction by itself the
//   moment a phone joins the Wi-Fi, because on 2026-12-11 people scanned the first code and then
//   didn't look for the second. That page says who is at the table and how many phones have
//   the page open with no name given, not how many are on the Wi-Fi. Both codes name the
//   knob's Wi-Fi in words. That is all a knob needs to play: it never has to be given a home
//   network.
//   On a home network: the code for the knob's page. The home network is never named or given
//   as a code. The Wi-Fi code is only ever for the knob's own.
//   The games: one page with a picture, which a tap opens (below).
//   The code for the knob's settings. Its link is asked for once, on reaching the page,
//   because asking ends the last.
//   Last but for the About page is the factory reset. It takes two taps, a twist left and a
//   twist right, in that order, and the page says which comes next. Anything else on the way
//   cancels it, so it can't be done by a knob knocked about in a bag. Until the first tap a
//   twist moves between the pages as it does everywhere else.
//   An update is installed from its page in the same way, and says how it is going. The knob
//   never installs one otherwise. A hold on the About page has the board look for one again,
//   which the page doesn't say: the help does.
//
// When the page that is showing leaves the round, the knob shows the code for its page, or the
// games while a big screen has taken the codes; when the table empties, the welcome. A factory reset under way when its page goes is cancelled.
//
// The games are a level of their own, so the round above stays short however many there are.
// Each game on the card has a page there, with its picture, its name and what it is, and how
// many are at the table. A twist moves between them, and a hold goes back up to the round. A
// tap starts the game. If the table is not the size the game says it is for, the knob objects
// first, and a second tap plays all the same: it is for the table to decide, not the knob. A
// game played on the knob alone suits any table. A game's page says whose phone has no page
// open, for the marshal to take their seat away if they have gone. If
// the game stopped by itself, its page says why. A page that has no picture in its pack is
// given one the engine paints (picture.h). A picked game's page objects in the same way.
//
// Where a twist leads is marked on every page but the welcome and "What next": a dot for each
// page, in one row up to seven and two up to fourteen, the upper the longer, and beyond that
// a ring round the edge with a solid part for this page. The welcome is counted, so the
// others show there is a page to twist back to.
//
// The moment someone takes a seat while one of the joining pages is showing, the screen says
// they are in and asks for the knob to be passed on, as the Yule prototype did. A tap or a
// twist there shows the first joining page to the next player, or the games if a big screen
// has opened since.
//
// The phones are told, as the game's state (web/index.html shows it):
//   {"picked": {"name": "...", "title": "..."} or null}
// and the marshal, who may pick, is also told the games:
//   {"games": [{"name": "...", "title": "...", "description": "..."}, ...]}
// The marshal says "pick <name>" to pick a game, and "pick" alone to take it back.
// The big screens are told the joining codes too, for web/index.html to draw where the whole
// room can scan them: the Wi-Fi's first on the knob's own Wi-Fi, then the page's. `wifi` is
// the knob's Wi-Fi by name, empty on a home network, and `rows` the code's modules (canvas.h).
//   {"codes": [{"step": "Join the Wi-Fi", "wifi": "...", "rows": ["1011...", ...]}, ...]}
#pragma once
#include <map>
#include <string>
#include <vector>
#include "game.h"

namespace engine {

class Navigator : public Game {
 public:
  enum class Page { welcome, wifi, joined, page, directory, picked, game, objection, settings, reset, about, dev, passed, evening, what_next, update };

  void start(Console &console) override;
  void turned(int detents) override;
  void touched(const Touch &touch) override;
  bool seated(int seat) override;
  bool unseated(int) override { return true; }  // It holds no seat by its number.
  void said(int seat, std::string_view message) override;
  void woke() override {}
  void network_changed() override;
  void games_changed() override;
  void table_changed() override;
  void update_changed() override;
  void draw(Canvas &canvas) override;
  // The dial zooms into this page even when the lobby has already moved on.
  void hold_welcome() { holding_welcome_ = true; }

  bool emit_at(Point p) const override {
    return page() == Page::about && p.y >= 78 && p.y <= 104 &&
           p.x >= os_left_ - 6 && p.x < os_right_ + 6;
  }

  bool allows_steam() const override {
    if (holding_welcome_) return true;  // The board blocks entry until the zoom ends.
    switch (page()) {
      case Page::welcome: case Page::wifi: case Page::joined: case Page::page:
      case Page::directory: case Page::picked: case Page::game: case Page::about: return true;
      default: return false;
    }
  }

  Page page() const { return passed_ ? Page::passed : objecting_ ? Page::objection : browsing_ ? Page::game : pages_[at_]; }
  // What the code on this page says to a phone, or nothing if the page has no code.
  std::string code() const;

 private:
  bool arrange();
  int first(Page page) const;
  int onward() const;
  void show(int at, const std::string &why);
  void browse(int game, const std::string &why);
  void tap_to_play();
  void play();
  void tell_phones();
  int index_of(const std::string &game) const;  // In the games on the card, or -1.
  void reset_step(bool right, const char *done);
  // Whether the page showing is one worked by the careful gesture: the reset, or the update.
  bool careful() const { return pages_[at_] == Page::reset || pages_[at_] == Page::update; }
  bool read_on(int by);
  void accept();
  const Choice &chosen() const { return console_->games()[game_]; }
  // Draws the picture behind a page, and says whether there was one.
  bool backdrop(Canvas &canvas, const std::string &of);
  void game_page(Canvas &canvas, const std::string &top);
  // Words that both the log and the pages use.
  static std::string made_for(const Choice &game);
  static std::string at_the_table(int seats, const char *nobody);

  Console *console_ = nullptr;
  int os_left_ = 0, os_right_ = 0;
  bool holding_welcome_ = false;
  Network network_{};
  std::vector<Page> pages_;  // The pages of the round there are now, in order.
  int at_ = 0;               // Which of them is showing, or was when the games were opened.
  bool gathering_ = false;   // Someone is at the table.
  bool accepted_ = false;    // The first instructions have been accepted, so the round is the usual one.
  int step_ = 0;             // Which step of them is showing.
  std::string picked_;       // The game the marshal picked, by name, or nothing.
  std::string welcome_;      // The words of the welcome the knob was given, or nothing.
  bool bare_ = false;        // The welcome has none of the knob's own words.
  std::vector<std::string> dev_;  // The pictures in the card's dev folder, which have a page if there are any.
  int dev_at_ = 0;                // Which of them is showing. A tap goes to the next.
  bool passed_ = false;      // The pass-on page is showing. It is not one of the round.
  bool browsing_ = false;    // The games are open, and one's page is showing.
  int game_ = 0;             // Which game's, and the one the games open at next time.
  std::string browsed_;      // Its name, to find it again when the games on the card change.
  bool objecting_ = false;   // That game was tapped, and the table is the wrong size for it.
  // The pictures behind the pages, ready for words, kept once made: reading one from the card
  // or painting one takes the knob half a second (measured 2026-12-13), which a twist must not
  // wait for twice. Each is under a game's name, "" for the games' page, or welcome_art_path
  // for the welcome, and is empty where there is none.
  // ponytail: at most `most_pictures` are kept and then all are dropped. Drop the least used
  // if a card ever holds more games than that.
  static constexpr size_t most_pictures = 12;  // A quarter of a megabyte each, of the chip's eight.
  std::map<std::string, std::vector<uint8_t>> pictures_;
  std::string newcomer_;     // Whose name is on it.
  std::string played_;       // The game last started here, whose page shows why it stopped.
  std::string settings_link_;  // Asked for on reaching the settings page: asking ends the last.

  // How far the careful gesture has got on the page that is showing, the factory reset or the
  // update: nothing yet, one tap, two taps, the twist left, and done. One will do for both,
  // because leaving a page cancels it.
  enum class Reset { idle, tapped, armed, left, done };
  Reset reset_ = Reset::idle;
  int felt_ = -1;  // How far an install had got when it was last felt (update_changed()).
  const char *careful_ = "Factory reset";  // Which it is under way on, as the log calls it.
  bool cancelled_ = false;  // The last try was cancelled, which the page says until it is left.
};

}  // namespace engine
