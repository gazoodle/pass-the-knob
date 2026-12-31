// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The engine running a game from the card: a real WebAssembly module (testdata/probe.cpp) in
// a pack on the fake board's card, started from the navigator. It states what a module is
// offered and told (wasm_game.cpp, games/sdk/knob.h). Prints nothing and exits 0 when it
// passes. tools/test runs it with the folder the module was built into.
#undef NDEBUG
#include <cassert>
#include "engine.h"
#include "fake_board.h"
#include "navigator.h"
#include "test_pack.h"

using namespace engine;
using Page = Navigator::Page;

namespace {

std::vector<uint8_t> probe_module;
const Network at_home{false, "", "http://10.0.0.7", 0, true};

std::vector<uint8_t> probe_pack() {
  return make_pack({{"title", bytes_of("The Probe\n")}, {"game.wasm", probe_module}, {"notes.txt", bytes_of("0123456789")}});
}

// A knob on a home network with the hidden centre-hold gestures enabled.
struct SteamBoard : FakeBoard {
  bool active = false;
  bool start_emit(const Frame &page) override { return active = page == *frame; }
  int wiped = 0;
  bool steam_available() const override { return true; }
  bool steaming() const override { return active; }
  void start_steam(const Frame &page) override { assert(!active && page == *frame); active = true; }
  void wipe(int by) override { wiped += by; }
  void stop_steam() override { active = false; }

  // The next this many readings of the probe's module come back with their first byte wrong,
  // so that the runtime refuses them.
  int spoiled = 0;
  bool read(std::string_view path, uint64_t offset, size_t size, std::vector<uint8_t> &into) override {
    const bool got = FakeBoard::read(path, offset, size, into);
    if (got && spoiled > 0 && into == probe_module) --spoiled, into[0] ^= 0xff;
    return got;
  }
};

struct Knob {
  explicit Knob(std::map<std::string, std::vector<uint8_t>> card) : board(with(std::move(card))), engine(*board, navigator) {}
  Knob() : Knob({{"games/probe.pack", probe_pack()}}) {}
  static std::unique_ptr<SteamBoard> with(std::map<std::string, std::vector<uint8_t>> card) {
    auto fake = std::make_unique<SteamBoard>();
    fake->net = at_home;
    for (auto &[path, bytes] : card) fake->files[path] = std::move(bytes);
    return fake;
  }
  std::unique_ptr<SteamBoard> board;
  Navigator navigator;
  Engine engine;

  void play() {
    assert(navigator.page() == Page::game);
    board->tap(180, 180);
  }
  // A phone that has opened its page and taken a seat.
  int player(const std::string &name) {
    const int phone = board->connect();
    board->say(phone, "hello");
    board->say(phone, "join " + name);
    return phone;
  }
  bool logged(const std::string &sentence) const {
    return std::find(board->logged.begin(), board->logged.end(), sentence) != board->logged.end();
  }
  const std::string &last(int phone) { return board->sent.at(phone).back(); }
  uint16_t pixel(int x, int y) const { return (*board->frame)[y * screen_size + x]; }
};

void emit_on_about() {
  Knob knob;
  auto &b = *knob.board;
  b.menu_back();
  for (int n=0;n<10 && knob.navigator.page()!=Page::about;++n) b.turn(1);
  assert(knob.navigator.page() == Page::about);
  Point label{20,92};
  while (label.x<180 && !knob.navigator.emit_at(label)) ++label.x;
  assert(label.x<180 && !knob.navigator.emit_at({250,92}));
  label.x+=24;
  b.touch(Gesture::hold,label,label);
  assert(!b.active);
  b.touch(Gesture::released,label,label);
  assert(b.active);
  b.touch(Gesture::long_hold,label,label);
  assert(!b.active && knob.navigator.page()==Page::about);
  b.turn(-1);
  assert(!knob.navigator.emit_at(label));
}

void steam_is_only_between_games() {
  Knob knob;
  auto &b = *knob.board;
  const auto centre = [&](Gesture g) { b.touch(g,{180,180},{180,180}); };
  const auto combination = [&](int last) {
    centre(Gesture::hold);
    b.turn(3);
    b.turn(-3);
    centre(Gesture::long_hold);
    b.turn(last);
    centre(Gesture::released);
  };
  Pad pad;
  pad.connected = true;
  for (Page expected : {Page::page, Page::game}) {
    pad.buttons = Pad::b;
    b.pad(0, pad);
    pad.buttons = 0;
    b.pad(0, pad);
    // B is a hold, which opens the menu, and its second line is Back (engine/menu.cpp).
    b.turn(1), b.tap(180, 196);
    assert(knob.navigator.page() == expected);
  }
  const auto page = knob.navigator.page();
  combination(4);
  assert(!b.active && knob.navigator.page() == page);
  combination(3);
  assert(b.active);
  b.turn(-2);
  assert(b.wiped == -2 && knob.navigator.page() == page);
  centre(Gesture::hold);
  centre(Gesture::long_hold);
  centre(Gesture::released);
  assert(!b.active);
  const int rowan = knob.player("Rowan"), hazel = knob.player("Hazel");
  b.say(rowan, "marshal");
  b.tap(180,180);
  assert(knob.navigator.page()==Page::game);
  b.say(hazel, "steam");
  assert(!b.active && knob.logged("Only the marshal may say \"steam\""));
  b.say(rowan, "steam");
  assert(b.active);
  centre(Gesture::long_hold);
  assert(knob.navigator.page()==Page::game);
  // A plain hold at the middle opens the menu when it is let go, and Back is its second line.
  centre(Gesture::hold);
  centre(Gesture::released);
  b.turn(1), b.tap(180, 196);
  assert(knob.navigator.page()==Page::page);
  centre(Gesture::hold);
  centre(Gesture::released);
  b.turn(1), b.tap(180, 196);
  knob.play();
  assert(b.serving == "games/probe.pack");
  b.say(rowan, "steam");
  assert(!b.active);
}

void the_navigator_starts_a_game_from_the_card() {
  Knob knob;
  // Until a game runs, the phones' pages are the console's own.
  assert(knob.board->serving == "console.pack");
  const int watcher = knob.board->connect();
  knob.board->say(watcher, "hello");

  knob.play();
  assert(knob.logged("Starting The Probe, because its page was tapped") && knob.logged("The Probe is starting"));
  assert(knob.logged("probe started with 0 seated, first "));
  // A module's font numbers reach the fonts they name, the later ones too.
  std::string lines = "font lines";
  for (const Font *font : {&fine_font, &reading_font, &note_font, &banner_font, &giant_font, &poster_font, &heading_font}) lines += " " + std::to_string(font->line());
  assert(knob.logged(lines));
  assert(fine_font.line() < reading_font.line() && reading_font.line() < note_font.line() && note_font.line() < small_font.line());
  assert(title_font.line() < banner_font.line() && banner_font.line() < giant_font.line() && giant_font.line() < poster_font.line());
  assert(large_font.line() < heading_font.line() && heading_font.line() < title_font.line());

  // The phones are sent to the game's page, which comes from its pack, and told what the game says.
  assert(knob.board->serving == "games/probe.pack");
  // Before it, the console's page was told that nothing is picked.
  const auto &sent = knob.board->sent.at(watcher);
  assert(sent[1] == R"({"game":{"picked":null}})");
  assert(sent[2] == R"({"table":{"page":"probe","count":0,"you":-1,"name":"","knob":"The Knob","marshal":-1,"asking":-1,"table":[]}})");
  assert(sent[3] == R"({"game":{"probe":"watching"}})");

  // The game drew the screen: a blue ground, a red box, white text, and a block of its own pixels.
  assert(knob.pixel(0, 0) == rgb(0, 0, 255) && knob.pixel(10, 20) == rgb(255, 0, 0) && knob.pixel(39, 59) == rgb(255, 0, 0));
  assert(knob.pixel(40, 60) == rgb(0, 0, 255) && knob.pixel(180, 180) == white);
  assert(knob.pixel(300, 300) == 0x1234 && knob.pixel(301, 300) == 0x5678 && knob.pixel(300, 301) == 0x9abc && knob.pixel(301, 301) == 0xdef0);
  // It was told the font's measures, which are the engine's.
  assert(knob.logged("drawn 1 width " + std::to_string(Canvas::width(large_font, "Hi")) + " ascent " +
                     std::to_string(large_font.ascent) + " line " + std::to_string(large_font.line())));
}

void a_game_hears_the_knob_the_screen_and_the_clock() {
  Knob knob;
  knob.play();
  const int shown = knob.board->shown;
  const size_t clicks = knob.board->clicks.size();

  // The knob: the game clicks, logs the time and a random number, and asks to be drawn again.
  knob.board->advance(250);
  knob.board->turn(2);
  knob.board->turn(-1);
  assert(knob.logged("turned 2 at 250 random 1") && knob.logged("turned -1 at 250 random 2"));
  assert(knob.board->clicks.size() == clicks + 2 && knob.board->clicks.back() == Click::tap && knob.board->shown == shown + 2);
  assert(knob.logged("drawn 3 width " + std::to_string(Canvas::width(large_font, "Hi")) + " ascent " +
                     std::to_string(large_font.ascent) + " line " + std::to_string(large_font.line())));

  // A finger, with both its places. This game doesn't ask to be drawn for it, so it isn't.
  knob.board->touch(Gesture::west, {300, 180}, {60, 170});
  assert(knob.logged("touched 7 300,180 60,170") && knob.board->shown == shown + 2);

  // One wake at the time asked for, and none if it is cancelled.
  knob.board->turn(5);
  knob.board->advance(99);
  assert(!knob.logged("woke at 349"));
  knob.board->advance(1);
  assert(knob.logged("woke at 350"));
  knob.board->turn(5);
  knob.board->turn(4);
  knob.board->advance(1000);
  assert(!knob.logged("woke at 450"));
}

void a_game_is_given_seats_and_talks_to_them() {
  Knob knob;
  // Rowan sits down before the game starts, and is at the table when it does.
  const int rowan = knob.player("Rowan");
  // What the knob is doing, as a board's record of its battery says it (drain.h).
  assert(knob.engine.doing() == "No game, 1 phone");
  knob.play();
  assert(knob.logged("probe started with 1 seated, first Rowan"));
  assert(knob.engine.doing() == "The Probe, 1 phone");

  // Hazel sits down while it runs: the game is asked, and tells her seat something.
  const int hazel = knob.player("Hazel");
  assert(knob.last(hazel) == R"({"game":{"welcome":"Hazel","seat":1,"first":false}})");

  // The game may refuse a seat.
  const int nope = knob.player("Nope");
  assert(knob.last(nope) == R"({"refused":true})");

  // What a phone says reaches the game with its seat, and the game's JSON reaches the phone.
  knob.board->say(hazel, "game hello \"there\"");
  assert(knob.last(hazel) == R"({"game":{"echo":"hello \"there\"","list":[1,"two\u000a\""]}})");
  assert(knob.board->sent.at(rowan).back().find("echo") == std::string::npos);

  // A long message, which the module makes room for.
  const std::string lots(3000, 'x');
  knob.board->say(rowan, "game " + lots);
  assert(knob.last(rowan) == "{\"game\":{\"echo\":\"" + lots + R"(","list":[1,"two\u000a\""]}})");

  // The game nudges a seat for whoever holds the knob.
  knob.board->say(hazel, "game nudge");
  assert(knob.last(hazel).find("\"nudge\":1,\"nudger\":\"The quizmaster\"") != std::string::npos);

  // It reads its own pack, from part way in, and what it prints goes to the log.
  knob.board->say(hazel, "game read");
  assert(knob.last(hazel) == R"({"game":{"got":8,"notes":"23456789"}})");
  knob.board->say(hazel, "game print");
  assert(knob.logged("The game printed: seat 1 printed"));
}

void a_game_that_quits_gives_way_to_the_navigator() {
  Knob knob;
  const int rowan = knob.player("Rowan");
  knob.play();
  knob.board->turn(5);  // A wake that must not reach the navigator.

  knob.board->turn(9);
  assert(knob.logged("The Probe has ended") && knob.board->serving == "console.pack");
  // Rowan's phone is sent back to the console's page, and told what is picked, which is nothing.
  const auto &sent = knob.board->sent.at(rowan);
  assert(sent[sent.size() - 2].find("{\"table\":{\"page\":\"\",\"count\":1,\"you\":0") == 0);
  assert(sent.back() == R"({"game":{"picked":null}})");
  knob.board->advance(1000);

  // The navigator is where it was left, with nothing to say about a fault, and plays it again.
  assert(knob.navigator.page() == Page::game);
  const Frame quit = *knob.board->frame;
  knob.board->tap(180, 180);
  assert(knob.logged("probe started with 1 seated, first Rowan"));
  knob.board->turn(9);
  assert(*knob.board->frame == quit);
}

// The marshal abandons a game from their phone, and nobody else can. With no game running
// it is nothing.
void the_marshal_abandons_a_game() {
  Knob knob;
  const int rowan = knob.player("Rowan"), hazel = knob.player("Hazel");
  knob.board->say(rowan, "marshal");
  knob.board->tap(180, 180);
  knob.board->say(rowan, "abandon");
  assert(!knob.logged("The Probe was abandoned by the marshal"));
  knob.play();
  assert(knob.board->serving == "games/probe.pack");

  knob.board->say(hazel, "abandon");
  assert(knob.logged("Only the marshal may say \"abandon\"") && knob.board->serving == "games/probe.pack");
  knob.board->say(rowan, "abandon");
  assert(knob.logged("The Probe was abandoned by the marshal") && knob.logged("The Probe has ended"));
  assert(knob.board->serving == "console.pack" && knob.navigator.page() == Page::game);
}

void a_game_that_fails_is_stopped_and_the_navigator_says_so() {
  Knob knob;
  knob.play();
  knob.board->turn(9);
  const Frame quit = *knob.board->frame;

  knob.board->tap(180, 180);
  knob.board->turn(7);  // The module traps.
  assert(knob.logged("The game failed: turned() stopped: Exception: unreachable"));
  assert(knob.navigator.page() == Page::game && knob.board->serving == "console.pack");
  assert(*knob.board->frame != quit);  // Its page says it stopped.

  // The knob goes on working.
  knob.board->menu_back();  // Up from the games, by the menu a hold opens.
  knob.board->turn(1);
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::settings);
}

void a_hidden_game_is_offered_only_by_an_engine_that_shows_them() {
  const auto card = [] {
    return std::map<std::string, std::vector<uint8_t>>{
        {"games/probe.pack", probe_pack()},
        {"games/secret.pack", make_pack({{"title", bytes_of("Secret\n")}, {"game.wasm", probe_module}, {"hidden", bytes_of("Not ready\n")}})}};
  };
  // "Secret" sorts after "The Probe", so it would be the second game's page.
  const auto second_game_is_there = [](FakeBoard &board) {
    board.turn(1);
    board.tap(180, 180);
    return board.serving == "games/secret.pack";
  };

  Knob knob(card());
  assert(knob.logged("games/secret.pack is hidden, and is left out"));
  assert(!second_game_is_there(*knob.board));

  const auto board = Knob::with(card());
  Navigator navigator;
  Engine showing(*board, navigator, true);
  assert(second_game_is_there(*board));
}

void the_games_come_in_the_order_their_packs_give() {
  const auto game = [](const char *title, const char *order) {
    std::map<std::string, std::vector<uint8_t>> files{{"title", bytes_of(title)}, {"game.wasm", probe_module}};
    if (order) files["order"] = bytes_of(order);
    return make_pack(files);
  };
  const auto card = [&] {
    return std::map<std::string, std::vector<uint8_t>>{{"games/a.pack", game("Unordered A\n", nullptr)},
                                                       {"games/b.pack", game("Second\n", "20\n")},
                                                       {"games/c.pack", game("Unreadable\n", "first\n")},
                                                       {"games/d.pack", game("First\n", "10\n")},
                                                       {"games/e.pack", game("Also second\n", "20\n")}};
  };

  // Each game's page in turn, opened from the games level and played.
  const std::vector<std::string> in_order{"d", "b", "e", "a", "c"};
  for (size_t page = 0; page < in_order.size(); page++) {
    Knob knob(card());
    for (size_t twist = 0; twist < page; twist++) knob.board->turn(1);
    knob.board->tap(180, 180);
    assert(knob.board->serving == "games/" + in_order[page] + ".pack");
    if (page == 0) assert(knob.logged("games/c.pack gives its place in an order the knob can't read: first"));
  }
}

void a_pack_that_is_not_a_game_is_left_out_or_refused() {
  // No title, no game, and not a pack at all: none of them is offered.
  Knob knob({{"games/untitled.pack", make_pack({{"game.wasm", probe_module}})},
             {"games/pages.pack", make_pack({{"title", bytes_of("Pages\n")}})},
             {"games/noise.pack", bytes_of(std::string(2048, 'n'))},
             {"games/readme.txt", bytes_of("not a pack")}});
  knob.board->turn(1), knob.board->turn(1);
  knob.board->tap(180, 180);
  assert(knob.navigator.page() == Page::directory);
  assert(knob.logged("games/untitled.pack is not a game pack, and is left out") && knob.logged("games/noise.pack is not a game pack, and is left out"));
  assert(!knob.logged("games/readme.txt is not a game pack, and is left out"));

  // A pack whose game isn't WebAssembly is offered, and refused when it is tried.
  Knob broken({{"games/broken.pack", make_pack({{"title", bytes_of("Broken\n")}, {"game.wasm", bytes_of("not wasm")}})}});
  broken.play();
  assert(broken.navigator.page() == Page::game && broken.board->serving == "console.pack");
  assert(broken.board->logged.back().rfind("Broken couldn't be started: ", 0) == 0);
  // The log says whether the card gave the same bytes when asked again.
  assert(broken.board->logged.back().find("and read again") != std::string::npos);
}

// The runtime has refused a module whose bytes were right and loaded it a moment later
// (2026-12-24). A wrong byte from the card stands in for that here.
void a_module_that_is_refused_is_tried_again() {
  Knob knob;
  knob.board->spoiled = 2;
  knob.play();
  assert(knob.board->serving == "games/probe.pack" && knob.logged("The Probe is starting"));
  // Each refusal that was got past is in the log, with the sums that say what the card gave.
  const auto &log = knob.board->logged;
  assert(std::count_if(log.begin(), log.end(), [](const std::string &line) {
           return line.rfind("The Probe was refused and then loaded when it was tried again: ", 0) == 0 && line.find("and read again") != std::string::npos;
         }) == 1);

  // Twice is all: a module refused three times running is not started.
  Knob stuck;
  stuck.board->spoiled = 3;
  stuck.play();
  assert(stuck.navigator.page() == Page::game && stuck.board->serving == "console.pack");
  assert(stuck.board->logged.back().rfind("The Probe couldn't be started: ", 0) == 0);

  // The same game starts at the next tap, with nothing left over from the refusals.
  stuck.play();
  assert(stuck.board->serving == "games/probe.pack");
}

void a_pack_that_arrives_is_offered_and_restarts_its_game() {
  Knob knob(std::map<std::string, std::vector<uint8_t>>{});
  knob.board->turn(1), knob.board->turn(1);
  knob.board->tap(180, 180);
  assert(knob.navigator.page() == Page::directory);

  // The games' page now has a game to open.
  knob.board->put("games/probe.pack", probe_pack());
  assert(knob.navigator.page() == Page::directory);
  knob.board->tap(180, 180);
  assert(knob.navigator.page() == Page::game);
  const int rowan = knob.player("Rowan");
  knob.board->tap(180, 180);
  assert(knob.logged("probe started with 1 seated, first Rowan"));

  // A new pack for the game that is running starts it again, with the table as it was.
  const size_t before = knob.board->logged.size();
  knob.board->put("games/probe.pack", probe_pack());
  assert(std::count(knob.board->logged.begin() + before, knob.board->logged.end(), "probe started with 1 seated, first Rowan") == 1);
  assert(knob.board->serving == "games/probe.pack" && knob.last(rowan).find("{\"table\":{\"page\":\"probe\"") == 0);

  // Another game's pack arriving leaves it running.
  const size_t later = knob.board->logged.size();
  knob.board->put("games/other.pack", probe_pack());
  assert(std::count(knob.board->logged.begin() + later, knob.board->logged.end(), "The Probe has ended") == 0);
}

void the_table_never_empties_under_a_game() {
  constexpr uint64_t ten_minutes = 10 * 60 * 1000;
  const char *emptied = "The table is emptied: nobody has had a page open for ten minutes";
  Knob knob;
  const int rowan = knob.player("Rowan");
  knob.play();

  // The game's wake and the table's ten minutes share the board's one wake, and each comes.
  knob.board->turn(5);
  knob.board->disconnect(rowan);
  knob.board->advance(ten_minutes);
  assert(knob.logged("woke at 100") && !knob.logged(emptied));

  // The ten minutes start again when the game ends.
  knob.board->turn(9);
  knob.board->advance(ten_minutes - 1);
  assert(!knob.logged(emptied));
  knob.board->advance(1);
  assert(knob.logged(emptied) && knob.navigator.page() == Page::game);
}

void a_game_keeps_score_and_the_evening_gets_its_medals() {
  Knob knob;
  const int rowan = knob.player("Rowan");
  knob.board->say(rowan, "marshal");  // Whoever holds the knob agrees that Rowan is the marshal.
  knob.board->tap(180, 180);
  knob.board->say(rowan, "knob Pip");
  knob.play();

  // The scores as they stand: the game's board, best first, with no medals yet. The entrant
  // whose name is not text is left off, because it would close every phone's connection.
  knob.board->say(rowan, "game score");
  const std::string board = R"("board":[{"who":-2,"name":"Dobbin","points":9},{"who":-1,"name":"Pip","points":5},{"who":0,"name":"Rowan","points":3}])";
  assert(knob.last(rowan) == "{\"leaderboard\":{" + board + R"(,"final":false,"evening":[]}})");
  assert(knob.logged("A score was left off the leaderboard: it was for nobody the knob knows"));
  // The game was told who holds the knob, and drew the leaderboard: its leader is in red.
  const auto &sent = knob.board->sent.at(rowan);
  assert(std::find(sent.begin(), sent.end(), R"({"game":{"holder":"Pip"}})") != sent.end());
  bool red = false;
  for (int x = 100; x < 260; ++x)
    for (int y = 200; y < 230; ++y) red = red || knob.pixel(x, y) == rgb(255, 0, 0);
  assert(red);

  // The game is over: the people get medals and the spare gets none.
  knob.board->say(rowan, "game finish");
  const std::string evening = R"("evening":[{"who":-1,"name":"Pip","gold":1,"silver":0,"bronze":0},{"who":0,"name":"Rowan","gold":0,"silver":1,"bronze":0}])";
  assert(knob.last(rowan) == "{\"leaderboard\":{" + board + ",\"final\":true," + evening + "}}");
  assert(knob.logged("The Probe is over, and its medals are given"));

  // When the game ends its board goes, and the evening has a page in the knob's round, after
  // the games. A phone that opens its page later is told the evening too.
  knob.board->turn(9);
  assert(knob.last(rowan).find("{\"leaderboard\":{\"board\":[],\"final\":false," + evening) == 0);
  knob.board->menu_back();  // Up from the games, by the menu a hold opens.
  assert(knob.navigator.page() == Page::page);
  knob.board->turn(1);
  knob.board->turn(1);
  assert(knob.navigator.page() == Page::evening);
  const int late = knob.board->connect();
  knob.board->say(late, "hello");
  assert(knob.last(late).find(evening) != std::string::npos);

  // The evening goes when the table empties, and its page with it.
  knob.board->disconnect(rowan);
  knob.board->disconnect(late);
  knob.board->advance(10 * 60 * 1000);
  assert(knob.navigator.page() == Page::game);
  const int next = knob.board->connect();
  knob.board->say(next, "hello");
  assert(knob.last(next) == R"({"leaderboard":{"board":[],"final":false,"evening":[]}})");
  for (int twist = 0; twist < 8; ++twist) {
    knob.board->turn(1);
    assert(knob.navigator.page() != Page::evening);
  }
}

}  // namespace

void a_game_keeps_files_of_its_own_on_the_card() {
  Knob knob;
  const int hazel = knob.player("Hazel");
  knob.play();

  // What it saves is in its own folder under state/, and it reads it back from part way in.
  knob.board->say(hazel, "game keep journal north");
  assert(knob.last(hazel) == R"({"game":{"saved":true}})");
  assert(knob.board->files.at("state/probe/journal") == std::vector<uint8_t>({'n', 'o', 'r', 't', 'h'}));
  knob.board->say(hazel, "game kept journal");
  assert(knob.last(hazel) == R"({"game":{"got":4,"back":"orth"}})");

  // Saving again replaces it, and saving nothing removes it.
  knob.board->say(hazel, "game keep journal south");
  assert(knob.board->files.at("state/probe/journal").front() == 's');
  knob.board->say(hazel, "game keep journal");
  assert(knob.board->files.count("state/probe/journal") == 0);
  knob.board->say(hazel, "game kept journal");
  assert(knob.last(hazel) == R"({"game":{"got":-1,"back":""}})");

  // A name that would reach outside its folder is refused, and so is a card that can't be written.
  knob.board->say(hazel, "game keep ../yule/x north");
  assert(knob.last(hazel) == R"({"game":{"saved":false}})");
  knob.board->say(hazel, "game kept ../../games/probe.pack");
  assert(knob.last(hazel) == R"({"game":{"got":-1,"back":""}})");
  knob.board->writable = false;
  knob.board->say(hazel, "game keep journal north");
  assert(knob.last(hazel) == R"({"game":{"saved":false}})");
  assert(knob.board->files.count("state/probe/journal") == 0);
}

int main(int count, char **arguments) {
  assert(count == 2);
  probe_module = file_bytes(std::string(arguments[1]) + "/probe.wasm");
  assert(!probe_module.empty());

  emit_on_about();
  steam_is_only_between_games();
  the_navigator_starts_a_game_from_the_card();
  a_game_hears_the_knob_the_screen_and_the_clock();
  a_game_is_given_seats_and_talks_to_them();
  a_game_that_quits_gives_way_to_the_navigator();
  the_marshal_abandons_a_game();
  a_game_that_fails_is_stopped_and_the_navigator_says_so();
  a_hidden_game_is_offered_only_by_an_engine_that_shows_them();
  the_games_come_in_the_order_their_packs_give();
  a_pack_that_is_not_a_game_is_left_out_or_refused();
  a_module_that_is_refused_is_tried_again();
  a_pack_that_arrives_is_offered_and_restarts_its_game();
  the_table_never_empties_under_a_game();
  a_game_keeps_score_and_the_evening_gets_its_medals();
  a_game_keeps_files_of_its_own_on_the_card();
}
