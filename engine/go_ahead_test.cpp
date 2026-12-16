// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The go-ahead a game waits for (Console::go_ahead(), table.h), played on the fake board with
// a game that asks for one: who gives it, what a tap on the knob does, who is asked to be
// ready, the warning when it is given too soon, and the marshal's step back. Prints nothing
// and exits 0 when it passes.
#undef NDEBUG
#include <cassert>
#include "engine.h"
#include "fake_board.h"

using namespace engine;

namespace {

constexpr Colour games_own = rgb(255, 0, 0), warning = rgb(10, 22, 58);

// A game that asks for what a phone tells it to, and writes down what it hears.
struct Waiter : Game {
  Console *console = nullptr;
  std::string heard;
  bool goes_back = false;

  void start(Console &asked) override { console = &asked; }
  void turned(int) override { heard += "turned "; }
  void touched(const Touch &touch) override { heard += touch.gesture == Gesture::hold ? "held " : "touched "; }
  bool seated(int) override { return true; }
  void said(int, std::string_view message) override {
    if (message == "wait") console->go_ahead("Start the race", true, false);
    if (message == "wait for one") console->go_ahead("Next race", false, true);
    if (message == "run") console->go_ahead("", false, true);
    if (message == "rest") console->go_ahead("", false, false);
    if (message == "long") console->go_ahead(std::string(41, 'x'), false, false);
    if (message == "break") console->pause();
    if (message == "paused") heard += console->paused() ? "paused " : "playing ";
  }
  void woke() override {}
  void go() override {
    heard += "go ";
    console->go_ahead("", false, true);  // It is off, and can be called back.
  }
  bool back() override {
    heard += "back ";
    return goes_back;
  }
  void draw(Canvas &canvas) override { canvas.fill(games_own); }
};

struct Knob {
  FakeBoard board;
  Waiter game;
  Engine engine{board, game};
  int rowan = join("Rowan"), hazel = join("Hazel"), ash = join("Ash");

  int join(const std::string &name) {
    const int phone = board.connect();
    board.say(phone, "hello");
    board.say(phone, "join " + name);
    return phone;
  }
  void marshal(int phone) {
    board.say(phone, "marshal");
    board.tap(180, 180);
  }
  bool games_screen() const { return (*board.frame)[0] == games_own; }
  bool logged(const std::string &sentence) const { return std::find(board.logged.begin(), board.logged.end(), sentence) != board.logged.end(); }
  // What a phone was last told of the go-ahead, from its name on.
  std::string gate(int phone) const {
    const auto &sent = board.sent.at(phone);
    for (auto message = sent.rbegin(); message != sent.rend(); ++message) {
      if (message->rfind("{\"table\"", 0) != 0) continue;
      const size_t at = message->find("\"gate\":");
      return at == std::string::npos ? "" : message->substr(at + 7, message->find('}', at) - at - 6);
    }
    return "";
  }
  // Whether a phone was last told that a break is asked for, and by whom.
  bool pause(int phone, const std::string &by) const {
    const auto &sent = board.sent.at(phone);
    const auto told = std::find_if(sent.rbegin(), sent.rend(), [](const std::string &message) { return message.rfind("{\"table\"", 0) == 0; });
    return (told->find("\"pause\":" + by) != std::string::npos) == !by.empty() && (!by.empty() || told->find("\"pause\"") == std::string::npos);
  }
};

void with_no_marshal_the_knob_gives_the_go_ahead() {
  Knob knob;
  // Nothing is awaited, so a tap is the game's.
  knob.board.tap(180, 180);
  assert(knob.game.heard == "touched " && knob.gate(knob.rowan).empty());

  // The game waits for everyone. Every phone is told who is waited for, and that the knob
  // gives it. What the knob can't show is not asked for.
  knob.board.say(knob.rowan, "game long");
  assert(knob.gate(knob.rowan).empty());
  knob.board.say(knob.rowan, "game wait");
  assert(knob.gate(knob.hazel) == R"({"what":"Start the race","everyone":true,"waiting":[0,1,2],"warned":false,"knob":true,"back":false})");
  knob.board.say(knob.rowan, "ready 1");
  knob.board.say(knob.rowan, "ready 1");
  assert(knob.gate(knob.hazel).find(R"("waiting":[1,2])") != std::string::npos);

  // A tap too soon is not the game's and not a go-ahead: the knob says who is not ready, and
  // they are nudged. A twist waits for them, and the game hears nothing of it.
  knob.game.heard.clear();
  knob.board.tap(180, 180);
  assert(knob.game.heard.empty() && (*knob.board.frame)[0] == warning);
  assert(knob.logged("\"Start the race\" was asked for before everyone was ready, so they were nudged"));
  assert(knob.gate(knob.hazel).find(R"("warned":true)") != std::string::npos && knob.board.sent.at(knob.hazel).back().find(R"("nudge":1)") != std::string::npos);
  assert(knob.board.sent.at(knob.rowan).back().find("\"nudge\":0") != std::string::npos);
  knob.board.turn(1);
  assert(knob.game.heard.empty() && knob.games_screen() && knob.gate(knob.hazel).find(R"("warned":false)") != std::string::npos);

  // Someone whose page has closed is not waited for, and one who changes their mind is again.
  knob.board.disconnect(knob.ash);
  knob.board.say(knob.hazel, "ready 1");
  knob.board.say(knob.rowan, "ready 0");
  assert(knob.gate(knob.hazel).find(R"("waiting":[0])") != std::string::npos);

  // A tap warns again, and a second goes anyway. The hold stays the game's throughout.
  knob.board.tap(180, 180);
  knob.board.touch(Gesture::hold, {180, 180}, {180, 180});
  assert(knob.game.heard.empty() && knob.games_screen());
  knob.board.tap(180, 180), knob.board.tap(180, 180);
  assert(knob.game.heard == "go " && knob.games_screen());
  assert(knob.logged("\"Start the race\": the go-ahead was given by a tap on the knob"));
  assert(knob.gate(knob.hazel) == R"({"what":"","everyone":false,"waiting":[],"warned":false,"knob":true,"back":true})");

  // With everyone ready, one tap goes. Being ready was for the last go-ahead, not this one.
  knob.board.say(knob.rowan, "game rest");
  assert(knob.gate(knob.hazel).empty());
  knob.board.say(knob.rowan, "game wait");
  assert(knob.gate(knob.hazel).find(R"("waiting":[0,1])") != std::string::npos);
  knob.board.say(knob.rowan, "ready 1"), knob.board.say(knob.hazel, "ready 1");
  knob.board.tap(180, 180);
  assert(knob.game.heard == "go go ");

  // Only the marshal gives it from a phone, or goes back, and there is none.
  knob.board.say(knob.rowan, "game wait for one");
  knob.board.say(knob.rowan, "go"), knob.board.say(knob.rowan, "back");
  assert(knob.game.heard == "go go ");
  // A go-ahead that asks nobody to be ready goes on the first tap.
  knob.board.tap(180, 180);
  assert(knob.game.heard == "go go go ");
}

void with_a_marshal_the_go_ahead_is_theirs() {
  Knob knob;
  knob.marshal(knob.hazel);
  knob.board.say(knob.rowan, "game wait");
  // The marshal is not waited for: giving it is their saying so.
  assert(knob.gate(knob.rowan) == R"({"what":"Start the race","everyone":true,"waiting":[0,2],"warned":false,"knob":false,"back":false})");

  // A tap on the knob is nothing, and nobody is nudged for it. A twist is still the game's.
  knob.board.tap(180, 180);
  knob.board.turn(1);
  assert(knob.game.heard == "turned " && knob.games_screen() && knob.gate(knob.rowan).find(R"("warned":false)") != std::string::npos);
  assert(knob.logged("The knob was tapped, and the go-ahead is the marshal's to give"));

  // The marshal gives it too soon: the others are nudged and told, and the knob says who is
  // not ready, for whoever holds it may be one of them. A touch puts that away, and the game
  // hears nothing of it. The marshal gives it again.
  knob.game.heard.clear();
  knob.board.say(knob.rowan, "go");
  assert(knob.game.heard.empty());
  knob.board.say(knob.hazel, "go");
  assert(knob.game.heard.empty() && !knob.games_screen() && knob.gate(knob.rowan).find(R"("warned":true)") != std::string::npos);
  knob.board.tap(180, 180);
  assert(knob.game.heard.empty() && knob.games_screen() && knob.gate(knob.rowan).find(R"("warned":true)") != std::string::npos);
  knob.board.say(knob.hazel, "go");
  assert(knob.game.heard == "go " && knob.games_screen() && knob.logged("\"Start the race\": the go-ahead was given by the marshal"));

  knob.board.say(knob.hazel, "go");  // Nothing is awaited now.
  assert(knob.game.heard == "go ");

  // Given too soon again, the knob's list goes when the last of them is ready.
  knob.board.say(knob.rowan, "game wait");
  knob.board.say(knob.hazel, "go");
  assert(!knob.games_screen());
  knob.board.say(knob.rowan, "ready 1"), knob.board.say(knob.ash, "ready 1");
  assert(knob.games_screen());
  knob.board.say(knob.hazel, "go");
  assert(knob.game.heard == "go go ");
  knob.game.heard = "go ";

  // The marshal takes it back a step, if the game can go.
  knob.board.say(knob.rowan, "back");
  knob.board.say(knob.hazel, "back");
  assert(knob.game.heard == "go back " && knob.logged("The marshal asked for a step back, and the game can't go back from here"));
  knob.game.goes_back = true;
  knob.board.say(knob.hazel, "back");
  assert(knob.logged("The marshal took the game back a step"));

  // With the marshal's page closed, the knob gives the go-ahead again.
  knob.board.say(knob.rowan, "game wait for one");
  knob.board.disconnect(knob.hazel);
  assert(knob.gate(knob.rowan).find(R"("knob":true)") != std::string::npos);
  knob.game.heard.clear();
  knob.board.tap(180, 180);
  assert(knob.game.heard == "go ");
}

// Anyone may ask for a break. The game is not told: it asks at its next stop, and the asking
// ends with the go-ahead it then waits for.
void a_break_is_asked_for_and_ends_with_a_go_ahead() {
  Knob knob;
  knob.board.say(knob.rowan, "game paused");
  assert(knob.game.heard == "playing " && knob.pause(knob.ash, ""));

  knob.board.say(knob.hazel, "pause");
  knob.board.say(knob.ash, "pause");  // The first to ask is the one named.
  knob.board.say(knob.rowan, "game paused");
  assert(knob.game.heard == "playing paused " && knob.pause(knob.ash, "1") && knob.logged("Hazel asked for a break"));

  knob.board.say(knob.rowan, "game wait for one");
  knob.board.tap(180, 180);
  knob.board.say(knob.rowan, "game paused");
  assert(knob.game.heard == "playing paused go playing " && knob.pause(knob.ash, ""));

  // Whoever holds the knob asks through the game, and a big screen can't ask.
  const int screen = knob.board.connect();
  knob.board.say(screen, "display");
  knob.board.say(screen, "pause");
  assert(knob.pause(knob.ash, ""));
  knob.board.say(knob.rowan, "game break");
  assert(knob.pause(knob.ash, "-1") && knob.logged("The Knob asked for a break"));
}

}  // namespace

int main() {
  a_break_is_asked_for_and_ends_with_a_go_ahead();
  with_no_marshal_the_knob_gives_the_go_ahead();
  with_a_marshal_the_go_ahead_is_theirs();
}
