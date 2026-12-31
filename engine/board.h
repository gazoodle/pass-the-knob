// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The one interface the engine needs from a board. Knob OS implements Board for the real knob
// and FakeBoard (fake_board.h) implements it for host tests. The engine implements Events.
// Nothing here may include a board header.
//
// Changing this file changes a contract: board_test.cpp states it, and both sides rely on it.
#pragma once
#include <array>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

namespace engine {

// The whole screen, 360 x 360, row by row from the top left as the player sees it, each pixel
// RGB565 in the processor's own byte order. The board turns it for the way the knob is held,
// and for its panel's byte order. The engine does all the drawing.
inline constexpr int screen_size = 360;
using Frame = std::array<uint16_t, screen_size * screen_size>;

struct Point {
  int x, y;
};

// One thing a finger did on the screen, with two places in the Frame's coordinates. gestures.h
// works these out from the finger's movements, and says exactly what counts as each.
//   tap         down and up in one place, soon. Both places are where it went down.
//   double_tap  a second tap soon after a tap, in the same place. The first was reported as a tap.
//   hold        the finger has stayed in one place for a while and is still down.
//   hold_drag   after a hold, the finger was dragged and came up: from the hold to where it came up.
//   north, east, south, west
//               a swipe: the finger was dragged, without holding first, towards the top, right,
//               bottom or left of the screen as the player sees it, and came up. From where it
//               went down to where it came up.
//   moving      the finger is being dragged, after a hold or without one, and is still down:
//               from where it went down to where it is now. One for each movement the board
//               sees, so the places between a touch's start and its end are its path. The
//               hold_drag or swipe that ends the drag still follows.
// A long hold is the engine's own, for stopping a game (stopping.h), and no game is told one.
// It comes after the hold it began as.
// `released` is a finger lifting after a hold without having been dragged. Only the engine
// hears it, for the taking of a passed knob (passing.h), and no game is told.
// `pressed` is a finger going down, before anyone knows what it will do. Only the engine
// hears it, for the ring that fills while a hold is being made (stopping.h), and a board
// that never says it has no such ring.
enum class Gesture { tap, double_tap, hold, hold_drag, north, east, south, west, moving, long_hold, released, pressed };

struct Touch {
  Gesture gesture;
  Point down, up;
};

// How the knob is reached.
// What a board says of itself on the About page, already in words.
// Where a knob's power comes from and, on its battery, how full that is in quarters. A board
// reads it, and the words and the picture are both made from it (power.h), so they agree.
struct Power {
  enum class Source { unknown, usb, battery } source = Source::unknown;
  int bars = 0;  // On its battery: 0 for empty to 4 for full.
};

struct About {
  std::string version;  // Its firmware's: "2026.12.1", or "2026.12.1-b4 (development)".
  std::string card;     // How much of the card is free: "84% free of 499 MB", "No card".
  std::string power;    // power_words(level): "USB power", "Battery half".
  // A board with a second chip says its firmware's version, or "Not answering", and where its
  // own pages are, or nothing. A board with one chip leaves both empty.
  std::string second, second_address;
  Power level;  // What `power` says, for the picture beside it.
};

// An update for the knob, as its board has found it (release.h), already in words. Another knob
// on a cable, to be made a clone of this one, is offered and worked the same way: `news` then
// says what is on the cable.
struct Update {
  std::string news;         // What is new: "Knob OS and 3 games". Empty while nothing is.
  std::string doing;        // What an install is doing, or how the last one ended. Empty before one.
  bool installing = false;  // An install is under way. The board restarts when it has worked.
  std::string version;      // The release that is new: "2026.12.2".
  // How far what it is doing has got, 0 to 100, or -1 where there is nothing to measure. An
  // install is two things, each from 0 to 100: downloading, then installing.
  int percent = -1;
  bool clone = false;  // It is another knob to clone this one onto, and no release.
};

struct Network {
  bool own;               // The knob is its own Wi-Fi. Otherwise it has joined a home network.
  std::string wifi_name;  // The knob's own Wi-Fi, which is open. Empty on a home network: its name
                          // is never told to the engine, so no game can show it or send it on.
  std::string address;    // Where the knob's pages are from there, such as "http://192.168.4.1".
  int joined;             // Phones on the knob's own Wi-Fi now. Always 0 on a home network.
  bool configured;        // A home network has been saved, whether or not the knob is on it.
};

// A game controller: on the knob, an Xbox controller over Bluetooth (os/esp32/main/pads.cpp).
// A board has up to `pads` of them, numbered from 0.
inline constexpr int pads = 4;
struct Pad {
  // The buttons, as the bits of `buttons`. They are the Xbox controller's own, so some bits are none.
  enum Button : uint16_t {
    a = 1 << 0, b = 1 << 1, x = 1 << 3, y = 1 << 4, lb = 1 << 6, rb = 1 << 7,
    view = 1 << 10, menu = 1 << 11, xbox = 1 << 12, left_stick = 1 << 13, right_stick = 1 << 14, share = 1 << 15,
  };
  // The d-pad: none, or up and on clockwise to up and to the left.
  enum Hat : uint8_t { centre, up, up_right, right, down_right, down, down_left, left, up_left };
  bool connected = false;  // False for one that has gone, and then the rest is all zero.
  uint16_t buttons = 0;
  Hat hat = centre;
  int8_t lx = 0, ly = 0, rx = 0, ry = 0;  // The sticks, -128 to 127, right and down positive.
  uint8_t lt = 0, rt = 0;                 // The triggers, 0 to 255.
  bool held(Button button) const { return buttons & button; }
};

// What the hand feels. The board chooses the effect for each.
// A faint one is the smallest there is, for something that comes a hundred times.
// A firm one is between a tick and a tap, and a buzz goes on for a moment: the seconds of a
// Get Ready grow from a tick to a tap, and its "Go" is the buzz (owner, 2026-12-20).
enum class Click { tick, tap, faint, firm, buzz };

// What the board tells the engine. Every call is made on one thread, one at a time, and never
// from inside a call the engine is making on the board. So the engine needs no locks.
class Events {
 public:
  virtual ~Events() = default;
  virtual void intro_finished() {}

  // The knob moved this many detents, clockwise positive. Never zero.
  virtual void turned(int detents) = 0;
  // A finger did one of the things in Gesture. A hold and each movement of a drag are told
  // while the finger is still down, and the rest when it comes up.
  virtual void touched(const Touch &touch) = 0;

  // A phone opened its connection. The number is the board's, and is this connection's until
  // gone() or drop(); it says nothing about who the phone is. Seats are the engine's business.
  virtual void joined(int phone) = 0;
  virtual void said(int phone, std::string_view message) = 0;
  // The connection ended without the engine asking. Not called after drop().
  virtual void gone(int phone) = 0;

  // Something in network() has changed: a phone joined or left the knob's Wi-Fi, or the home
  // network was found or lost.
  virtual void network_changed() = 0;

  // Something in update() has changed: an update was found, or an install has got further or
  // has failed.
  virtual void update_changed() = 0;

  // The knob's power is not as it was last told: its source, or the bars left in its battery.
  // Told once at the start too. A board with nothing to read never tells it.
  virtual void power(const Power &) {}

  // What the knob is doing, for a board that keeps a record of it: the game being played, or
  // that there is none, and who is about. A few words, such as "Trivia, 7 phones".
  virtual std::string doing() { return {}; }

  // A controller has connected, gone, or changed what it is doing. Told on any change, so a
  // stick that is moving is told often.
  virtual void pad(int controller, const Pad &now) = 0;

  // The time asked for with wake_at() has come.
  virtual void woke() = 0;

  // This file on the card, by its path from the card's root, is new or has been replaced: a
  // game pack that was fetched.
  virtual void card_changed(std::string_view path) = 0;
};

// Where the welcome the knob was given is kept on the card: its words, at most
// `longest_welcome` bytes of UTF-8, and its picture, a whole screen as Canvas::pixels() takes
// it. The board writes them from its settings page, and the engine reads them.
inline constexpr char welcome_words_path[] = "welcome/words", welcome_art_path[] = "welcome/art";
// A file here that isn't empty leaves the knob's own words off its welcome: its name, where it
// was given no words, and "Twist the knob to begin".
inline constexpr char welcome_bare_path[] = "welcome/bare";
inline constexpr size_t longest_welcome = 100;  // The most the screen has room for.

// Pictures for whoever is developing the knob to look at on its screen: every file in this
// folder of the card is a whole screen, as Canvas::pixels() takes it, and the navigator shows
// them on a page of their own. A card with none has no such page.
inline constexpr char dev_folder[] = "dev";

// What games keep on the card, each in a folder of its own under this one: state/<game>/. It
// is what the knob has learnt, so a factory reset deletes the folder, and nothing else on the
// card.
inline constexpr char state_folder[] = "state";
// There, and not empty, once the knob's first instructions have been accepted (navigator.h).
inline constexpr char accepted_path[] = "state/console/accepted";

// What belongs to this evening's table is kept under this folder. A factory reset deletes it,
// as it does state_folder, and the engine clears what it keeps there when the table empties.
inline constexpr char evening_folder[] = "tmp";
// The pictures people took for their seats (faces.h), each a JPEG whose name is eight hex
// digits and ".jpg", and for some a larger one with "big-" before that name. The engine writes
// them and never reads them: the board serves each to the pages at /face/<name>, as one that
// never changes.
inline constexpr char faces_folder[] = "tmp/faces";

// The longest message a board need carry from a phone to said(). A seat's picture is by far
// the longest thing a phone says, with its larger one (faces.h), and this has room for both. A
// board may end the connection of a phone that says more.
inline constexpr size_t longest_said = 120 * 1024;

class Board {
 public:
  virtual ~Board() = default;

  // Events go to this listener from now on. Called once, before anything else.
  virtual void listen(Events &events) = 0;

  // Whether the knob asks "Practice round first?" before a game that has one (practice.h).
  // It does, but for a board that plays games with nobody to ask, as most tests' is.
  virtual bool offers_practice() const { return true; }
  virtual bool steam_available() const { return false; }
  virtual bool steaming() const { return false; }
  virtual bool start_emit(const Frame &) { return false; }
  virtual void start_steam(const Frame &) {}
  virtual void wipe(int) {}
  virtual void stop_steam() {}

  virtual void show(const Frame &frame) = 0;
  virtual void click(Click click) = 0;

  // Sends a message to one phone. False if that connection has ended, and nothing is sent.
  virtual bool send(int phone, std::string_view message) = 0;
  // Ends a phone's connection. Its number means nothing afterwards.
  virtual void drop(int phone) = 0;

  virtual Network network() = 0;
  // The address of the knob's configuration page, for showing as a code. It carries a key, and
  // each call makes a new key and ends the last, so only someone who can see the screen now may
  // change the settings. A knob with no home network saved doesn't ask for the key, but its
  // link has one all the same, so that a page opened from it still works once one is saved.
  virtual std::string config_link() = 0;

  // What the About page says of the board, in the board's words, so that a page the board
  // serves to a browser can say the same. It answers at once with what the board knows, since
  // a page is drawn from it, and update_changed() says when it knows something else.
  virtual About about() = 0;

  // Reads `size` bytes of a file on the card, by its path from the card's root, starting
  // `offset` bytes in. It reads fewer only where the file ends first, so `whole` from 0 reads
  // all of it. False, with `into` left empty, if the file can't be read.
  static constexpr size_t whole = std::numeric_limits<size_t>::max();
  virtual bool read(std::string_view path, uint64_t offset, size_t size, std::vector<uint8_t> &into) = 0;
  // The names of the files in a folder of the card, in alphabetical order. None if there is no
  // such folder.
  virtual std::vector<std::string> list(std::string_view folder) = 0;
  // Writes a whole file on the card, by its path from the card's root, in place of any that is
  // there, and makes the folders it is in. Given nothing to write, it removes the file. A write
  // that is cut short, as by the power going, leaves the file that was there whole. False if
  // the card couldn't be written to.
  virtual bool write(std::string_view path, std::string_view bytes) = 0;
  // From now on the phones' pages are the files under web/ in this pack (pack.h), by its path
  // from the card's root. Where the pack has no such page the board serves a page of its own.
  virtual void serve(std::string_view pack) = 0;

  // Milliseconds since the board started. Never goes backwards.
  virtual uint64_t now() = 0;
  // Asks for one woke() when now() reaches this time, or at once if it already has. There is one
  // wake: asking again replaces it, and `never` cancels it.
  static constexpr uint64_t never = std::numeric_limits<uint64_t>::max();
  virtual void wake_at(uint64_t time) = 0;

  // What there is to update, and how an install is going. A board looks for an update by
  // itself once, when it starts and has joined a home network, and never installs one unless
  // asked (owner, 2026-12-15).
  virtual Update update() = 0;
  // Looks for an update again, now, and for another knob on a cable. What it finds is told
  // with update_changed().
  virtual void look_for_update() = 0;
  // Installs what update() says is new. It returns at once: update().doing says how it goes,
  // and the board restarts if it worked.
  virtual void install_update() = 0;

  // Forgets everything the board has saved (the home network, the screen's settings, the
  // firmware's address) and restarts it as it was when new. It returns first, so that a last
  // frame can be shown.
  virtual void factory_reset() = 0;
  // Restarts the board, with everything kept. It returns first, as factory_reset() does.
  // System in the menu a hold opens has it (owner, 2026-12-24).
  virtual void restart() = 0;

  // Adds a sentence to the board's log: something the engine or a game did, and why.
  virtual void log(std::string_view sentence) = 0;
  // The same for something that went wrong, which a board may keep for longer than the rest
  // of its log. Why: on 2026-12-23 a game's failure to load was gone from a knob's log within
  // minutes, written over by lines that said nothing.
  virtual void fault(std::string_view sentence) { log(sentence); }

  // A number nobody could guess, for tokens and for the game's chances.
  virtual uint32_t random() = 0;
};

}  // namespace engine
