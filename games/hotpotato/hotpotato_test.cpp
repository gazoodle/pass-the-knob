// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Hot Potato played as the knob plays it: the real module (main.cpp) in a pack, started from
// the navigator on the fake board. The rules have their own test (game_test.cpp). This one
// is about the spin for who goes first, the knob changing hands to a count, the fuse being
// felt and never told, the bang, the scores, and one person alone. The fake board's random
// numbers count up, so the test works out from the rules which task the module will set
// next, and does it. Prints nothing and exits 0 when it passes. tools/test runs it with the
// folder the module was built into.
#include "../../engine/test_knob.h"
#include <set>
#include "game.h"

using namespace engine;
using hotpotato::Kind;
using hotpotato::Task;

namespace {

std::vector<uint8_t> module;
const std::string pack_path = "games/hotpotato.pack";
constexpr uint64_t spin_ms = 3600, count_ms = hotpotato::beats * hotpotato::beat_ms;

// A knob on its own Wi-Fi with the game on its card, and the people at its table.
struct Table : Knob {
  int rowan = 0, hazel = 0;  // Their phones, in seats 0 and 1. Pip, in seat 2, has none.
  Task task;                 // What the knob is asking for.
  int last = -1;             // The kind of the task before.
  int64_t fuse = 0;          // The fuse that was lit, which no phone is told.

  Table() : Knob(fallen_back, {{pack_path, make_pack({{"title", bytes_of("Hot Potato\n")}, {"players", bytes_of("0-12\n")}, {"game.wasm", module}})}}) {}

  // Rowan, the marshal, with Hazel, and Pip whom Rowan seats.
  void three() {
    rowan = player("Rowan"), hazel = player("Hazel");
    make_marshal(rowan);
    board->say(rowan, "seat Pip");
  }
  // From the navigator into the game.
  void play() {
    assert(navigator.page() == Page::game);
    for (int taps = 0; taps < 4 && board->serving != pack_path; ++taps) board->tap(180, 180);
    assert(board->serving == pack_path);
  }
  void tap() { board->tap(180, 180); }
  // The knob is spun, and whoever it stops at finds the name in this seat and taps.
  void spin(int seat) {
    board->turn(1);
    board->advance(spin_ms);
    board->turn(seat);
    tap();
  }

  bool said(const std::string &sentence) const { return board->logged.back() == sentence; }
  // What the game last told a phone.
  const std::string &game(int phone) {
    static const std::string nothing;
    const auto &sent = board->sent[phone];
    const auto found = std::find_if(sent.rbegin(), sent.rend(), [](const std::string &message) { return message.rfind("{\"game\"", 0) == 0; });
    return found == sent.rend() ? nothing : *found;
  }
  bool told(int phone, const std::string &part) { return game(phone).find(part) != std::string::npos; }
  // The last of the engine's leaderboards a phone was sent.
  std::string scores(int phone) {
    const auto &sent = board->sent[phone];
    const auto found = std::find_if(sent.rbegin(), sent.rend(), [](const std::string &message) { return message.rfind("{\"leaderboard\"", 0) == 0; });
    return found == sent.rend() ? "" : *found;
  }
  // Whether any phone has ever been told anything of the fuse.
  bool fuse_told() {
    for (const auto &[phone, sent] : board->sent)
      for (const std::string &message : sent)
        if (message.rfind("{\"game\"", 0) == 0 && (message.find("fuse") != std::string::npos || message.find(std::to_string(fuse)) != std::string::npos)) return true;
    return false;
  }

  // The task the module makes from this random number.
  void expect(uint32_t random) {
    task = Task::dealt(random, last, 0);
    last = static_cast<int>(task.kind);
  }
  // A tap lights the fuse, or starts one person's time. The fuse is drawn before the task,
  // and one person alone has no fuse to draw.
  void light(bool solo = false) {
    uint32_t random = board->next_random;
    if (!solo) fuse = hotpotato::fuse_shortest_ms + random++ % (hotpotato::fuse_longest_ms - hotpotato::fuse_shortest_ms + 1);
    tap();
    expect(random);
  }
  // Does what the knob asks. One person alone is set the next task at once.
  void work(bool solo = false) {
    const uint32_t random = board->next_random;
    switch (task.kind) {
      case Kind::dial:
        board->turn(task.to - task.at), tap();
        break;
      case Kind::taps:
        for (int taps = 0; taps < task.need; ++taps) tap();
        break;
      case Kind::swipes:
        for (const int towards : task.step) board->touch(static_cast<Gesture>(static_cast<int>(Gesture::north) + towards), {180, 180}, {180, 180});
        break;
      case Kind::spots:
        for (const int place : task.step) board->tap(180 + hotpotato::spot_across[place], 180 + hotpotato::spot_down[place]);
        break;
      case Kind::wind:
        board->turn(task.way * task.need);
        if (task.then > 0) board->turn(-task.way * task.then);
        board->advance(hotpotato::rest_ms);
        break;
      case Kind::hands_off:
        board->advance(hotpotato::hands_off_ms);
        break;
    }
    if (solo) expect(random);
  }
  // The count runs out, and the next person has a task.
  void arrive() {
    const uint32_t random = board->next_random;
    board->advance(count_ms);
    expect(random);
  }
};

void the_table_spins_for_who_has_the_knob_first() {
  Table knob;
  knob.three();
  knob.play();
  assert(knob.told(knob.hazel, R"("phase":"spin","solo":false)") && !knob.told(knob.hazel, "holder"));
  knob.fits_the_round_screen();

  // A twist sets it going, and it is felt as it runs. Nothing stops it early.
  const size_t clicks = knob.board->clicks.size();
  knob.board->turn(1);
  knob.board->advance(spin_ms / 2);
  knob.tap(), knob.board->turn(2);
  assert(knob.board->clicks.size() > clicks + 10 && knob.told(knob.hazel, "\"phase\":\"spin\""));
  knob.fits_the_round_screen();
  knob.board->advance(spin_ms / 2);
  knob.fits_the_round_screen();

  // Whoever it stopped at finds their name, round past the last and back to the first.
  knob.board->turn(4);
  knob.fits_the_round_screen();
  knob.tap();
  assert(knob.said("A game begins with 3 at the table, and Hazel has the knob"));
  assert(knob.told(knob.rowan, R"("phase":"ready","solo":false,"holder":1,"lives":[3,3,3])"));
  knob.fits_the_round_screen();

  // Before it is spun, a hold leaves for the knob's menu.
  Table leaving;
  leaving.three();
  leaving.play();
  leaving.board->abandon();
  assert(leaving.board->serving == "console.pack");
}

void a_task_done_sends_the_knob_on_to_a_count() {
  Table knob;
  knob.three();
  knob.play();
  knob.spin(1);

  // Nothing but a tap lights the fuse. Then Hazel is asked for something.
  knob.board->turn(3);
  assert(knob.told(knob.rowan, "\"phase\":\"ready\""));
  knob.light();
  assert(knob.said("Hazel lit a fuse of " + std::to_string(knob.fuse / 1000) + " seconds"));
  assert(knob.told(knob.rowan, R"("phase":"task","solo":false,"holder":1,"lives":[3,3,3],"task":")"));
  knob.fits_the_round_screen();

  // Done, and the knob is counted across to Pip. Nothing done to it on the way counts.
  knob.work();
  assert(knob.said("The knob goes to Pip") && knob.told(knob.rowan, R"("phase":"swap","solo":false,"holder":2,"lives":[3,3,3])"));
  knob.fits_the_round_screen();
  size_t clicks = knob.board->clicks.size();
  knob.tap(), knob.board->turn(5), knob.hold();
  assert(knob.board->clicks.size() == clicks && knob.told(knob.rowan, "\"phase\":\"swap\"") && knob.board->serving == pack_path);

  // Each beat of the count is felt, and then Pip has a task.
  knob.arrive();
  assert(knob.board->clicks.size() == clicks + hotpotato::beats && knob.told(knob.rowan, R"("phase":"task","solo":false,"holder":2)"));

  // Round it goes, back to Rowan in seat 0 and on, through every kind of task. The board's
  // numbers are scattered here, because counting up brings the same few kinds round.
  std::set<Kind> kinds;
  for (int turn = 0; turn < 30; ++turn) {
    kinds.insert(knob.task.kind);
    knob.fits_the_round_screen();
    knob.work();
    assert(knob.told(knob.rowan, "\"phase\":\"swap\",\"solo\":false,\"holder\":" + std::to_string(turn % 3)));
    knob.board->next_random = (turn + 1) * 2654435761u;
    knob.arrive();
  }
  assert(static_cast<int>(kinds.size()) == hotpotato::kinds);
  assert(!knob.fuse_told());
}

void the_fuse_ticks_faster_and_goes_off_on_whoever_holds_the_knob() {
  Table knob;
  knob.rowan = knob.player("Rowan"), knob.hazel = knob.player("Hazel");
  knob.play();
  knob.spin(0);

  // Each fuse is twenty seconds and five thousandths, and each number after it sets a task
  // that is not to leave the knob alone: 4 taps first.
  const uint32_t draws[] = {5, 120008, 160009};
  for (int bang = 1; bang <= hotpotato::lives_each; ++bang) {
    knob.board->next_random = draws[bang - 1];
    knob.light();
    assert(knob.fuse == 20005 && knob.task.kind != Kind::hands_off);
    if (bang == 1) assert(knob.task.need == 4 && knob.told(knob.hazel, "\"task\":\"Tap 4 times\""));

    // It ticks about once a second when new, and several times in its last second.
    size_t clicks = knob.board->clicks.size();
    knob.board->advance(1000);
    assert(knob.board->clicks.size() == clicks + 1);
    knob.board->advance(18000);
    clicks = knob.board->clicks.size();
    knob.board->advance(1000);
    assert(knob.board->clicks.size() >= clicks + 5 && knob.told(knob.hazel, "\"phase\":\"task\""));

    // It goes off on Rowan, who was still at it.
    const int left = hotpotato::lives_each - bang;
    knob.board->advance(5);
    assert(knob.logged("The fuse went off on Rowan, who has " + std::string(left == 1 ? "1 life" : std::to_string(left) + " lives") + " left"));
    assert(knob.told(knob.hazel, R"("phase":"bang","solo":false,"holder":0,"lives":[)" + std::to_string(left) + ",3]") && !knob.fuse_told());
    knob.fits_the_round_screen();

    // The bang is a rumble, and the taps of someone still at their task don't move it on.
    clicks = knob.board->clicks.size();
    knob.tap();
    knob.board->advance(hotpotato::settle_ms);
    assert(knob.board->clicks.size() > clicks + 5 && knob.told(knob.hazel, "\"phase\":\"bang\""));
    knob.fits_the_round_screen();
    assert(knob.scores(knob.hazel).find(R"("name":"Hazel","points":3},{"who":0,"name":"Rowan","points":)" + std::to_string(left) + R"(}],"final":false)") != std::string::npos);

    // Whoever lost the life lights the next, while they have one.
    knob.tap();
    if (left > 0) assert(knob.told(knob.hazel, R"("phase":"ready","solo":false,"holder":0)"));
  }

  // Rowan has none left. Hazel has the gold, and nothing is won with no lives.
  assert(knob.logged("Rowan has no lives left, so the game is over") && knob.told(knob.hazel, R"("phase":"over","solo":false,"holder":0,"lives":[0,3])"));
  assert(knob.scores(knob.hazel).find(R"("final":true,"evening":[{"who":1,"name":"Hazel","gold":1,"silver":0,"bronze":0}])") != std::string::npos);
  knob.fits_the_round_screen();

  // A tap plays again, with Rowan to light the first fuse. A hold during a game leaves nothing.
  knob.tap();
  assert(knob.told(knob.hazel, R"("phase":"ready","solo":false,"holder":0,"lives":[3,3])"));
  knob.last = -1;
  knob.light();
  knob.hold();
  assert(knob.board->serving == pack_path && knob.told(knob.hazel, "\"phase\":\"task\""));
}

void pass_without_names() {
  Table knob;
  knob.play();
  const Frame solo = *knob.board->frame;
  knob.board->turn(1);
  const Frame passing = *knob.board->frame;
  assert(solo != passing);
  knob.fits_the_round_screen();
  knob.light();
  const auto lit = knob.board->now();
  for (int pass = 0; pass < 3; ++pass) {
    knob.work();
    assert(knob.said("Pass it on"));
    const Frame count = *knob.board->frame;
    knob.tap();
    knob.board->turn(-3);
    assert(*knob.board->frame == count);
    knob.arrive();
  }
  // A spectator gets the task, never the fuse or a made-up seat.
  const int tv = knob.board->connect();
  knob.board->say(tv, "display");
  assert(knob.told(tv, R"("passing":true,"done":3)") && !knob.told(tv, "lives") && !knob.fuse_told());
  knob.board->advance(lit + knob.fuse + 3 * count_ms - knob.board->now() - 1);
  assert(knob.told(tv, R"("phase":"task")"));
  knob.board->advance(1);
  assert(knob.said("Bang after 3 passes"));
  knob.tap();
  assert(knob.told(tv, R"("phase":"bang")"));
  knob.board->advance(hotpotato::settle_ms);
  knob.fits_the_round_screen();
  knob.tap();
  assert(*knob.board->frame == passing);
  knob.board->turn(-1);
  assert(*knob.board->frame == solo);
  knob.board->turn(1);
  knob.board->abandon();
  assert(knob.board->serving == "console.pack");
}

void names_join_the_next_round() {
  Table knob;
  knob.play();
  knob.board->turn(1);
  knob.light();
  const int phone = knob.player("Rowan");
  knob.player("Hazel");
  assert(knob.told(phone, R"("passing":true)") && !knob.told(phone, "lives"));
  knob.board->advance(hotpotato::fuse_longest_ms + count_ms + hotpotato::settle_ms);
  assert(knob.told(phone, R"("phase":"bang")"));
  knob.tap();
  assert(knob.told(phone, R"("phase":"spin")") && !knob.told(phone, "passing"));
}

void one_person_alone_does_as_many_as_they_can() {
  Table knob;
  knob.rowan = knob.player("Rowan");
  knob.play();
  assert(knob.told(knob.rowan, R"("phase":"ready","solo":true)"));
  knob.fits_the_round_screen();

  // Each task comes the moment the one before is done, and each fits the glass.
  knob.light(true);
  std::set<Kind> kinds;
  for (int done = 0; done < 9; ++done) {
    kinds.insert(knob.task.kind);
    knob.fits_the_round_screen();
    knob.work(true);
  }
  assert(kinds.size() >= 4 && knob.told(knob.rowan, R"("phase":"task","solo":true)") && !knob.told(knob.rowan, "\"task\":"));

  // Time is up. The most done is kept on the card.
  knob.board->advance(hotpotato::solo_ms);
  assert(knob.told(knob.rowan, "\"phase\":\"over\",\"solo\":true,\"done\":") && knob.told(knob.rowan, "\"beaten\":true"));
  assert(knob.board->files.at("state/hotpotato/best")[0] >= 9);
  knob.fits_the_round_screen();

  // A worse go leaves the best as it was.
  knob.tap();
  knob.fits_the_round_screen();
  knob.tap();
  knob.board->advance(hotpotato::solo_ms + hotpotato::hands_off_ms);
  assert(knob.told(knob.rowan, "\"phase\":\"over\"") && knob.told(knob.rowan, "\"beaten\":false"));

  // A second person sits down, and it is a game for the table, begun with a spin.
  knob.hazel = knob.player("Hazel");
  assert(knob.told(knob.rowan, R"("phase":"spin","solo":false)"));
  knob.spin(1);
  assert(knob.told(knob.rowan, R"("phase":"ready","solo":false,"holder":1,"lives":[3,3])"));

  // With nobody at the table it is played alone too, and left with a hold.
  Table alone;
  alone.play();
  alone.tap();
  alone.board->advance(hotpotato::solo_ms + hotpotato::hands_off_ms);
  alone.fits_the_round_screen();
  alone.board->abandon();
  assert(alone.board->serving == "console.pack");
}

// The longest names there can be, on every screen a name is drawn on.
void the_longest_names_fit_the_glass() {
  Table knob;
  knob.rowan = knob.player("Wolfeschlegelste"), knob.hazel = knob.player("Maximilienne-Zoë");
  knob.play();
  knob.board->turn(1);
  knob.board->advance(spin_ms);
  for (int name = 0; name < 2; ++name) knob.board->turn(1), knob.fits_the_round_screen();
  knob.tap();
  knob.fits_the_round_screen();

  knob.light();
  knob.work();
  knob.fits_the_round_screen();
  knob.arrive();

  // Fuses are left to go off until one of the two has no lives, which five bangs must do.
  for (int bang = 0; bang < 6 && !knob.told(knob.rowan, "\"phase\":\"over\""); ++bang) {
    knob.board->advance(hotpotato::fuse_longest_ms + count_ms);
    assert(knob.told(knob.rowan, "\"phase\":\"bang\""));
    knob.fits_the_round_screen();
    knob.board->advance(hotpotato::settle_ms);
    knob.fits_the_round_screen();
    knob.tap();
    if (knob.told(knob.rowan, "\"phase\":\"ready\"")) knob.tap();
  }
  assert(knob.told(knob.rowan, "\"phase\":\"over\""));
  knob.fits_the_round_screen();

  // After a game, a hold leaves for the knob's menu.
  knob.board->abandon();
  assert(knob.navigator.page() == Page::game && knob.board->serving == "console.pack");
}

}  // namespace

int main(int count, char **arguments) {
  assert(count == 2);
  module = file_bytes(std::string(arguments[1]) + "/hotpotato.wasm");
  assert(!module.empty());

  the_table_spins_for_who_has_the_knob_first();
  a_task_done_sends_the_knob_on_to_a_count();
  the_fuse_ticks_faster_and_goes_off_on_whoever_holds_the_knob();
  one_person_alone_does_as_many_as_they_can();
  pass_without_names();
  names_join_the_next_round();
  the_longest_names_fit_the_glass();
}
