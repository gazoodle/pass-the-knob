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
    if (message == "finish") console->score(0, "", 3), console->scored(true);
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

void a_low_battery_is_warned_of_once_for_each_step_down() {
  Knob knob;
  const auto told = [&](const std::string &what) { return knob.board.sent.at(knob.rowan).back() == what; };
  knob.board.power_is(Power::Source::battery, 3);
  assert(knob.games_screen() && told(R"({"power":{"words":"Battery three quarters","bars":3,"usb":false}})"));

  // The last bar is warned of. A twist does nothing to it, the game hears neither, and a tap
  // puts it away.
  knob.board.power_is(Power::Source::battery, 1);
  assert(!knob.games_screen() && knob.logged("The knob warns that its battery is low: Battery low"));
  assert(knob.board.clicks.back() == Click::buzz);
  knob.board.turn(1);
  assert(!knob.games_screen() && knob.game.heard.empty());
  knob.board.tap(180, 180);
  assert(knob.games_screen() && knob.game.heard.empty());

  // The picture stays at the top of the glass once the warning has gone, amber and then red.
  // In a game only the red one does.
  const auto mark = [&](Colour colour) {
    int found = 0;
    for (int y = 10; y < 10 + power_height; ++y) for (int x = 0; x < screen_size; ++x) found += (*knob.board.frame)[y * screen_size + x] == colour;
    return found;
  };
  assert(mark(power_last) == 45 && mark(power_empty) == 0);
  assert(marked({Power::Source::battery, 1}, false) && !marked({Power::Source::battery, 1}, true) && marked({Power::Source::battery, 0}, true));
  assert(!marked({Power::Source::battery, 2}, false) && !marked({Power::Source::usb, 0}, true) && !marked({}, false));

  // It doesn't come again for the same bar, and does when the battery is empty. Plugging the
  // knob in puts it away, and the next time the battery runs down is warned of afresh.
  knob.board.power_is(Power::Source::battery, 1);
  assert(knob.games_screen());
  knob.board.power_is(Power::Source::battery, 0);
  assert(!knob.games_screen());
  knob.board.tap(180, 180);
  assert(knob.games_screen() && mark(power_empty) > 0 && mark(power_last) == 0);
  knob.board.power_is(Power::Source::usb, 0);
  assert(mark(power_empty) == 0);
  assert(knob.games_screen() && told(R"({"power":{"words":"USB power","bars":0,"usb":true}})"));
  knob.board.power_is(Power::Source::battery, 1);
  assert(!knob.games_screen());

  // A phone that joins is told the power as it is.
  const int late = knob.board.connect();
  assert(knob.board.sent.at(late).back().rfind(R"({"power":{"words":"Battery low")", 0) == 0);
}

void a_finished_game_is_kept_with_the_time_a_phone_gave() {
  Knob knob;
  const auto kept = [&] {
    const auto &file = knob.board.files.at("state/records");
    return std::string(file.begin(), file.end());
  };
  // With no phone's time, the game is kept undated.
  knob.board.say(knob.rowan, "game finish");
  assert(kept().rfind(R"({"at":0,"zone":0,"game":"","scores":{"board":[{"who":0,"name":"Rowan","points":3}],"final":true)", 0) == 0);

  // Nonsense is not the time. The first phone to give one is believed, and the next game is
  // kept under the first with the time it ended.
  knob.board.say(knob.rowan, "time 12 0");
  knob.board.say(knob.rowan, "time 1797800000000 60");
  knob.board.say(knob.hazel, "time 1900000000000 0");
  knob.board.advance(5000);
  knob.board.say(knob.rowan, "game finish");
  const std::string all = kept();
  assert(std::count(all.begin(), all.end(), '\n') == 2 && all.find("\n{\"at\":1797800005000,\"zone\":60,") != std::string::npos);

  // Only the marshal is told them, the newest first, and after as many as they say to leave out.
  const size_t before = knob.board.sent.at(knob.hazel).size();
  knob.board.say(knob.hazel, "records 0");
  assert(knob.board.sent.at(knob.hazel).size() == before);
  knob.marshal(knob.rowan);
  knob.board.say(knob.rowan, "records 0");
  const std::string both = knob.board.sent.at(knob.rowan).back();
  assert(both.rfind(R"({"records":{"from":0,"games":[{"at":1797800005000,)", 0) == 0 && both.find(R"(},{"at":0,)") != std::string::npos);
  assert(both.substr(both.size() - 16) == R"(],"more":false}})");
  knob.board.say(knob.rowan, "records 1");
  assert(knob.board.sent.at(knob.rowan).back().rfind(R"({"records":{"from":1,"games":[{"at":0,)", 0) == 0);
  knob.board.say(knob.rowan, "records 2");
  assert(knob.board.sent.at(knob.rowan).back() == R"({"records":{"from":2,"games":[],"more":false}})");
}

// A knob that is switched on with a table kept from before asks whether it is the same one.
struct Later {
  FakeBoard board;
  Waiter game;
  std::unique_ptr<Engine> engine;
  explicit Later(const Knob &before) {
    board.files = before.board.files;
    engine = std::make_unique<Engine>(board, game);
  }
  bool asks() const { return (*board.frame)[0] == warning; }
  std::string table(int phone) const {
    const auto &sent = board.sent.at(phone);
    return *std::find_if(sent.rbegin(), sent.rend(), [](const std::string &message) { return message.rfind("{\"table\"", 0) == 0; });
  }
};

void a_table_that_came_back_is_kept_or_cleared_on_the_knob() {
  const Knob before;

  // A tap on "Same table" keeps it, and the game hears nothing of the tap.
  Later same(before);
  assert(same.asks());
  same.board.tap(180, 180);
  assert(!same.asks() && same.game.heard.empty());
  int phone = same.board.connect();
  same.board.say(phone, "hello");
  assert(same.table(phone).find("Hazel") != std::string::npos);

  // A twist and a tap clear it, and a big screen that is open stays one.
  Later cleared(before);
  const int screen = cleared.board.connect();
  cleared.board.say(screen, "display");
  assert(cleared.asks());
  cleared.board.turn(1);
  cleared.board.tap(180, 246);  // "Clear the table", the second of the two chips.
  assert(!cleared.asks() && cleared.board.sent.count(screen) == 1);
  phone = cleared.board.connect();
  cleared.board.say(phone, "hello");
  assert(cleared.table(phone).find("Hazel") == std::string::npos);
  assert(std::find(cleared.board.logged.begin(), cleared.board.logged.end(), "The table that came back was cleared on the knob") != cleared.board.logged.end());

  // Nothing is asked of a knob with nobody at it.
  FakeBoard clean;
  Waiter game;
  Engine engine{clean, game};
  assert((*clean.frame)[0] == games_own);
}

}  // namespace

int main() {
  a_low_battery_is_warned_of_once_for_each_step_down();
  a_table_that_came_back_is_kept_or_cleared_on_the_knob();
  a_finished_game_is_kept_with_the_time_a_phone_gave();
  a_break_is_asked_for_and_ends_with_a_go_ahead();
  with_no_marshal_the_knob_gives_the_go_ahead();
  with_a_marshal_the_go_ahead_is_theirs();
}
