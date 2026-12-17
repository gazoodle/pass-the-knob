// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The board contract (board.h), stated as assertions and run against FakeBoard. Knob OS's board
// has to behave the same way. Prints nothing and exits 0 when it passes.
#include <cassert>
#include <string>
#include "fake_board.h"

using namespace engine;

namespace {

// An engine that only writes down what it is told, and when.
struct Listener : Events {
  explicit Listener(Board &board) : board(board) {}
  Board &board;
  std::string heard;
  std::vector<uint64_t> wakes;
  uint64_t wake_again_after = 0;  // If set, each wake asks for another this much later.

  void turned(int detents) override { heard += "turn" + std::to_string(detents) + " "; }
  void touched(const Touch &touch) override {
    static const char *const names[] = {"tap", "double", "hold", "holddrag", "north", "east", "south", "west", "moving"};
    heard += std::string(names[static_cast<int>(touch.gesture)]) + std::to_string(touch.down.x) + "," +
             std::to_string(touch.down.y) + ">" + std::to_string(touch.up.x) + "," + std::to_string(touch.up.y) + " ";
  }
  void pad(int controller, const Pad &now) override {
    heard += "pad" + std::to_string(controller) + (now.connected ? ":" + std::to_string(now.buttons) : ":gone") + " ";
  }
  void joined(int phone) override { heard += "join" + std::to_string(phone) + " "; }
  void said(int phone, std::string_view message) override {
    heard += "say" + std::to_string(phone) + ":" + std::string(message) + " ";
  }
  void gone(int phone) override { heard += "gone" + std::to_string(phone) + " "; }
  void network_changed() override { heard += "network "; }
  void update_changed() override { heard += "update "; }
  void card_changed(std::string_view path) override { heard += "card:" + std::string(path) + " "; }
  void woke() override {
    wakes.push_back(board.now());
    if (wake_again_after != 0) board.wake_at(board.now() + wake_again_after);
  }
};

void people_reach_the_engine() {
  FakeBoard board;
  Listener engine(board);
  board.listen(engine);

  board.turn(2);
  board.turn(-1);
  board.tap(180, 20);
  board.touch(Gesture::west, {300, 180}, {60, 170});
  assert(engine.heard == "turn2 turn-1 tap180,20>180,20 west300,180>60,170 ");

  // A controller is told by its number, and so is its going.
  engine.heard.clear();
  Pad pressed;
  pressed.connected = true;
  pressed.buttons = Pad::a;
  board.pad(1, pressed);
  board.pad(1, Pad{});
  assert(engine.heard == "pad1:1 pad1:gone ");
}

void phones_come_talk_and_go() {
  FakeBoard board;
  Listener engine(board);
  board.listen(engine);

  // Each connection has its own number.
  const int first = board.connect(), second = board.connect();
  assert(first != second);
  board.say(second, "hello");
  assert(engine.heard == "join" + std::to_string(first) + " join" + std::to_string(second) + " say" +
                             std::to_string(second) + ":hello ");

  // A message goes to the phone it was sent to and no other.
  assert(board.send(first, "one"));
  assert(board.sent[first] == std::vector<std::string>{"one"});
  assert(board.sent[second].empty());

  // A phone that left is reported once, and can't be sent to.
  engine.heard.clear();
  board.disconnect(first);
  assert(engine.heard == "gone" + std::to_string(first) + " ");
  assert(!board.send(first, "two"));

  // A phone the engine dropped is not reported, and can't be sent to.
  engine.heard.clear();
  board.drop(second);
  assert(engine.heard.empty());
  assert(!board.send(second, "three"));

  // A number is not handed out again while the board runs.
  const int third = board.connect();
  assert(third != first && third != second);
}

void the_screen_and_the_hand() {
  FakeBoard board;
  Listener engine(board);
  board.listen(engine);

  auto frame = std::make_unique<Frame>();
  frame->fill(0x1234);
  board.show(*frame);
  assert(board.shown == 1 && (*board.frame)[0] == 0x1234 && board.frame->back() == 0x1234);

  board.click(Click::tick);
  board.click(Click::tap);
  assert((board.clicks == std::vector<Click>{Click::tick, Click::tap}));
}

void files_are_read_in_parts_and_listed() {
  FakeBoard board;
  Listener engine(board);
  board.listen(engine);
  board.files["games/yule.pack"] = {1, 2, 3, 4, 5};

  // All of it, a part of it, and a part that runs past its end.
  std::vector<uint8_t> into{9};
  assert(board.read("games/yule.pack", 0, Board::whole, into));
  assert((into == std::vector<uint8_t>{1, 2, 3, 4, 5}));
  assert(board.read("games/yule.pack", 1, 2, into));
  assert((into == std::vector<uint8_t>{2, 3}));
  assert(board.read("games/yule.pack", 3, 10, into));
  assert((into == std::vector<uint8_t>{4, 5}));
  assert(board.read("games/yule.pack", 7, 10, into) && into.empty());

  // A file that isn't there leaves nothing behind.
  into = {9};
  assert(!board.read("games/none.pack", 0, Board::whole, into));
  assert(into.empty());

  // A folder's files are listed in order, without what is in folders below it.
  board.files["games/cave.pack"] = {};
  board.files["games/old/dusty.pack"] = {};
  board.files["console.pack"] = {};
  assert((board.list("games") == std::vector<std::string>{"cave.pack", "yule.pack"}));
  assert(board.list("nowhere").empty());

  // A file that arrives is told to the engine, and is there to read when it is.
  board.put("games/new.pack", {7});
  assert(engine.heard == "card:games/new.pack ");
  assert(board.read("games/new.pack", 0, Board::whole, into) && into == std::vector<uint8_t>{7});

  // A file that is written is there to read, in place of the one before, with its folders.
  // Writing nothing removes it, and a card that can't be written to says so.
  assert(board.write("state/cave/journal", "one") && board.write("state/cave/journal", "two"));
  assert(board.read("state/cave/journal", 0, Board::whole, into) && into == std::vector<uint8_t>({'t', 'w', 'o'}));
  assert((board.list("state/cave") == std::vector<std::string>{"journal"}));
  assert(board.write("state/cave/journal", "") && !board.read("state/cave/journal", 0, Board::whole, into));
  board.writable = false;
  assert(!board.write("state/cave/journal", "three"));

  // The pack the pages come from is the last one named.
  board.serve("console.pack");
  board.serve("games/yule.pack");
  assert(board.serving == "games/yule.pack");
}

void time_passes_and_wakes_come_once() {
  FakeBoard board;
  Listener engine(board);
  board.listen(engine);

  // Nothing wakes the engine unless it asked.
  board.advance(1000);
  assert(board.now() == 1000 && engine.wakes.empty());

  // A wake comes once, at its time and not before.
  board.wake_at(1500);
  board.advance(499);
  assert(engine.wakes.empty());
  board.advance(1);
  assert((engine.wakes == std::vector<uint64_t>{1500}));
  board.advance(5000);
  assert(engine.wakes.size() == 1);

  // Asking again replaces the wake, and `never` cancels it.
  board.wake_at(7000);
  board.wake_at(8000);
  board.advance(1600);
  assert(board.now() == 8100 && (engine.wakes == std::vector<uint64_t>{1500, 8000}));
  board.wake_at(9000);
  board.wake_at(Board::never);
  board.advance(5000);
  assert(engine.wakes.size() == 2);

  // A time already past wakes at once.
  board.wake_at(5);
  board.advance(0);
  assert(engine.wakes.size() == 3 && engine.wakes.back() == board.now());

  // A wake may ask for the next one, and each comes at its own time.
  engine.wakes.clear();
  engine.wake_again_after = 100;
  const uint64_t start = board.now();
  board.wake_at(start + 100);
  board.advance(350);
  assert((engine.wakes == std::vector<uint64_t>{start + 100, start + 200, start + 300}));
}

void the_network_is_told_when_it_changes() {
  FakeBoard board;
  Listener engine(board);
  board.listen(engine);

  // A clean knob is its own Wi-Fi, with nobody on it.
  assert(board.network().own && board.network().joined == 0 && !board.network().configured);

  Network network = board.network();
  network.joined = 1;
  board.change(network);
  assert(engine.heard == "network " && board.network().joined == 1);

  // The link to the settings carries a key, new each time.
  const std::string first = board.config_link(), second = board.config_link();
  // It says something of itself for the About page, in each of the three places every board
  // has. This one has a second chip as well.
  const About about = board.about();
  assert(!about.version.empty() && !about.card.empty() && !about.power.empty());
  // Its power in words is what it read, so the words and the picture can't disagree.
  assert(about.power == power_words(about.level) && about.power == "Battery full");
  assert(power_words({Power::Source::usb, 0}) == "USB power" && power_words({Power::Source::battery, 1}) == "Battery low");
  assert(power_words({}) == "Not known" && power_words({Power::Source::battery, 0}) == "Battery empty");
  assert(!about.second.empty() && !about.second_address.empty());
  assert(first != second);
  assert(first.rfind(network.address + "/config?k=", 0) == 0);
}

void random_numbers_differ() {
  FakeBoard board;
  assert(board.random() != board.random());
}

}  // namespace

int main() {
  people_reach_the_engine();
  phones_come_talk_and_go();
  the_screen_and_the_hand();
  files_are_read_in_parts_and_listed();
  time_passes_and_wakes_come_once();
  the_network_is_told_when_it_changes();
  random_numbers_differ();
}
