// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// How Much of a Knob? played as the knob plays it: the real module (main.cpp) in a pack with
// a few behaviours, started from the navigator on the fake board. Two have phones and the
// third was seated by the marshal. The rules have their own test (game_test.cpp). This one is
// about the spin for who scores first, the knob going from hand to hand, what the phones are
// told and when, the behaviours and the best score kept on the card, and leaving. Prints
// nothing and exits 0 when it passes. tools/test runs it with the folder the module was
// built into.
#include "../../engine/test_knob.h"
#include <set>

using namespace engine;

namespace {

std::vector<uint8_t> module;
const std::string pack_path = "games/howmuch.pack";

std::vector<uint8_t> pack(const std::string &behaviours) {
  return make_pack({{"title", bytes_of("How Much of a Knob?\n")}, {"players", bytes_of("0-12\n")}, {"game.wasm", module}, {"behaviours", bytes_of(behaviours)}});
}

// A knob on its own Wi-Fi with the game on its card, and the people at its table.
struct Table : Knob {
  int rowan = 0, hazel = 0;  // Their phones, in seats 0 and 1. Pip, in seat 2, has none.

  explicit Table(const std::string &behaviours = "Hums\nWinks\nWhistles\n", Card card = {}) : Knob(fallen_back, with(std::move(card), pack(behaviours))) {}
  static Card with(Card card, std::vector<uint8_t> game) {
    card[pack_path] = std::move(game);
    return card;
  }

  // Rowan, the marshal, with Hazel, and Pip whom Rowan seats.
  void three() {
    rowan = player("Rowan"), hazel = player("Hazel");
    make_marshal(rowan);
    board->say(rowan, "seat Pip");
  }
  // From the navigator into the game. A table the wrong size is objected to once.
  void play() {
    assert(navigator.page() == Page::game);
    for (int taps = 0; taps < 4 && board->serving != pack_path; ++taps) board->tap(180, 180);
    assert(board->serving == pack_path);
  }
  void tap() { board->tap(180, 180); }
  // The knob is spun, and whoever it stops at finds the name in this seat and taps
  // (games/sdk/spinner.h). They score first.
  void spin(int seat) {
    board->turn(1);
    board->advance(3600);
    board->turn(seat);
    tap();
  }
  // A passed knob is taken by holding the glass until its ring is full (engine/passing.h).
  void take() {
    hold();
    board->advance(700);
  }

  bool said(const std::string &sentence) const { return board->logged.back() == sentence; }
  // Who the knob was last sent to, by the engine's log.
  std::string sent_to() const {
    static const std::string start = "The knob is to go to ";
    for (auto line = board->logged.rbegin(); line != board->logged.rend(); ++line)
      if (line->rfind(start, 0) == 0) return line->substr(start.size());
    return "";
  }
  // What the game last told a phone.
  const std::string &game(int phone) {
    static const std::string nothing;
    const auto &sent = board->sent[phone];
    const auto found = std::find_if(sent.rbegin(), sent.rend(), [](const std::string &message) { return message.rfind("{\"game\"", 0) == 0; });
    return found == sent.rend() ? nothing : *found;
  }
  bool told(int phone, const std::string &part) { return game(phone).find(part) != std::string::npos; }
  // What follows a name in that, up to the next comma or bracket.
  std::string value(int phone, const std::string &name) {
    const std::string &all = game(phone);
    const size_t at = all.find("\"" + name + "\":");
    if (at == std::string::npos) return "";
    const size_t from = at + name.size() + 3;
    return all.substr(from, all.find_first_of(",}", from) - from);
  }
  // Whether any phone has ever been told what was set.
  bool secret_told() {
    for (const auto &[phone, sent] : board->sent)
      for (const std::string &message : sent)
        if (message.find("\"secret\"") != std::string::npos) return true;
    return false;
  }

  // A whole turn from the reading: the score is set to `secret`, the knob is taken by the
  // next person, and the table's guess is set to `guess`. It is left at the reveal.
  void turn(int secret, int guess) {
    assert(told(rowan, "\"phase\":\"reading\""));
    tap();
    board->turn(secret - 5);
    tap();
    take();
    board->turn(guess - 5);
    tap();
    assert(told(rowan, "\"phase\":\"reveal\""));
  }
};

void the_knob_is_spun_for_who_reads_the_first_behaviour_out() {
  Table knob;
  knob.three();
  knob.play();

  // Nothing begins, and no behaviour is out, until the knob has been spun and a name chosen.
  assert(knob.told(knob.hazel, R"("phase":"spin","turn":0,"turns":0,"score":0,"most":0)") && !knob.told(knob.hazel, "behaviour"));
  knob.fits_the_round_screen();
  knob.board->turn(1);
  knob.board->advance(1800);
  knob.tap(), knob.board->turn(2);
  assert(knob.told(knob.hazel, "\"phase\":\"spin\""));
  knob.fits_the_round_screen();
  knob.board->advance(1800);
  knob.fits_the_round_screen();

  // Whoever it stopped at finds their name and has the knob, so nothing is passed.
  knob.board->turn(1);
  knob.fits_the_round_screen();
  knob.tap();
  assert(knob.logged("A round begins with 3 at the table, and Hazel scores first") && knob.sent_to().empty());
  assert(knob.told(knob.rowan, R"("phase":"reading","turn":0,"turns":3,"score":0,"most":6,"rater":1,"guesser":2)") && knob.told(knob.rowan, "\"behaviour\":\""));
  assert(knob.said(knob.value(knob.rowan, "behaviour") + " is out, for Hazel to score"));
  knob.fits_the_round_screen();
}

void a_score_is_set_in_secret_and_the_table_guesses_it() {
  Table knob;
  knob.three();
  knob.play();
  knob.spin(0);
  const std::string rater = "Rowan", behaviour = knob.value(knob.rowan, "behaviour");

  // The dial doesn't turn while the behaviour is read out. Then it sets the score.
  knob.board->turn(2);
  knob.tap();
  assert(knob.told(knob.hazel, "\"phase\":\"rating\""));
  const size_t clicks = knob.board->clicks.size();
  knob.board->turn(2);
  assert(knob.board->clicks.size() == clicks + 1);
  knob.fits_the_round_screen();

  // A tap hides it, and the knob goes to the next person round the table.
  knob.tap();
  assert(knob.logged(rater + " has scored it") && knob.sent_to() != rater);
  assert(knob.told(knob.hazel, "\"phase\":\"handing\"") && knob.value(knob.hazel, "behaviour") == behaviour);

  // It is locked on its way: a twist and a tap do nothing to the game.
  knob.board->turn(-4), knob.tap();
  assert(knob.told(knob.hazel, "\"phase\":\"handing\""));
  knob.take();
  assert(knob.told(knob.hazel, "\"phase\":\"guessing\""));
  knob.fits_the_round_screen();

  // The table settles on one below, which is a point for everyone. Until it is shown, no
  // phone has been told what was set.
  knob.board->turn(1);
  assert(!knob.secret_told());
  knob.tap();
  assert(knob.told(knob.hazel, R"("phase":"reveal","turn":1,"turns":3,"score":1,"most":6)"));
  assert(knob.told(knob.hazel, R"("secret":7,"guess":6,"points":1)"));
  assert(knob.said(rater + " gave it 7 and the table said 6, for 1"));
  knob.fits_the_round_screen();

  // A hold in the middle of a round leaves nothing: the knob is gripped by people arguing.
  knob.hold();
  assert(knob.board->serving == pack_path);
}

void a_round_is_one_each_with_no_behaviour_twice_and_the_best_is_kept() {
  Table knob;
  knob.three();
  knob.play();
  knob.spin(0);

  // Whoever set the table's guess has the knob, so they score the next with nothing passed.
  std::set<std::string> raters, behaviours;
  for (const auto &[secret, guess] : {std::pair{3, 3}, {9, 8}, {0, 10}}) {
    raters.insert(knob.value(knob.rowan, "rater")), behaviours.insert(knob.value(knob.rowan, "behaviour"));
    knob.turn(secret, guess);
    if (raters.size() < 3) knob.tap();
  }
  assert(raters.size() == 3 && behaviours.size() == 3);

  // Everyone has scored one. The round's points are the best yet for three, and are kept.
  knob.tap();
  assert(knob.told(knob.hazel, R"("phase":"summary","turn":3,"turns":3,"score":3,"most":6)") && knob.told(knob.hazel, R"("best":3,"beaten":true)"));
  assert(knob.said("The round is over: 3 out of 6, the best yet for a table this size"));
  assert(knob.board->files.at("state/howmuch/best")[3] == 3);
  knob.fits_the_round_screen();

  // A tap plays on from whoever has the knob, and the behaviours come round again.
  knob.tap();
  assert(knob.told(knob.hazel, R"("phase":"reading","turn":0,"turns":3,"score":0)") && behaviours.count(knob.value(knob.rowan, "behaviour")) == 1);

  // A worse round leaves the best as it was.
  for (int turn = 0; turn < 3; ++turn) knob.turn(0, 10), knob.tap();
  assert(knob.told(knob.hazel, R"("best":3,"beaten":false)"));

  // After a round, a hold leaves for the knob's menu.
  knob.board->abandon();
  assert(knob.navigator.page() == Page::game && knob.board->serving == "console.pack");
}

void a_shared_guess_starts_in_the_middle() {
  Frame hidden, guessing;
  for (int secret : {0, 10}) {
    Table t("Hums\n");
    const int tv = t.board->connect();
    t.board->say(tv, "display");
    t.play();
    for (int turn = 0; turn < 2; ++turn) {
      assert(t.told(tv, R"("phase":"reading")") && !t.told(tv, "rater"));
      t.tap();
      t.board->turn(secret - 5);
      t.tap();
      t.tap();
      t.board->turn(4);
      assert(t.told(tv, R"("phase":"handing")") && t.sent_to().empty());
      t.fits_the_round_screen();
      if (!secret) hidden = *t.board->frame;
      else assert(hidden == *t.board->frame);
      t.hold();
      assert(t.told(tv, R"("phase":"guessing")"));
      if (!secret) guessing = *t.board->frame;
      else assert(guessing == *t.board->frame);
      t.board->turn(secret - 5);
      if (!turn) assert(!t.secret_told());
      t.tap();
      assert(t.told(tv, R"("points":2)"));
      t.tap();
    }
    assert(t.told(tv, R"("score":4)") && !t.told(tv, "best"));
    t.tap();
    assert(t.told(tv, R"("phase":"reading")") && t.told(tv, R"("score":0)"));
  }
}

void it_waits_for_a_second_person() {
  Table knob;
  knob.rowan = knob.player("Rowan");
  knob.play();
  assert(knob.told(knob.rowan, "\"phase\":\"waiting\"") && knob.sent_to().empty());
  knob.tap();
  knob.fits_the_round_screen();

  // The second to sit down has the knob spun for the first round, and a hold still leaves.
  knob.hazel = knob.player("Hazel");
  assert(knob.told(knob.rowan, "\"phase\":\"spin\""));
  knob.spin(1);
  assert(knob.told(knob.rowan, "\"phase\":\"reading\"") && knob.told(knob.rowan, "\"rater\":1"));

  Table spinning;
  spinning.rowan = spinning.player("Rowan"), spinning.hazel = spinning.player("Hazel");
  spinning.play();
  spinning.board->abandon();
  assert(spinning.board->serving == "console.pack");

  // With nobody else it is left with a hold.
  Table alone;
  alone.play();
  alone.board->abandon();
  assert(alone.board->serving == "console.pack");
}

void a_pack_with_no_behaviours_says_so() {
  Table knob("");
  knob.three();
  knob.play();
  assert(knob.logged("The pack has no behaviours in it, so there is nothing to play") && knob.sent_to().empty());
  knob.tap();
  knob.fits_the_round_screen();
  knob.board->abandon();
  assert(knob.board->serving == "console.pack");
}

// The longest behaviour the pack takes, and the longest name, on every screen it is drawn on.
void the_longest_behaviour_fits_the_glass() {
  Table knob("Starts the second layer of chocolates before the first is finished, WWWWWWWWWWWW\n");
  knob.rowan = knob.player("Wolfeschlegelste"), knob.hazel = knob.player("Maximilienne-Zoë");
  knob.play();
  knob.board->turn(1);
  knob.board->advance(3600);
  for (int name = 0; name < 2; ++name) knob.board->turn(1), knob.fits_the_round_screen();
  knob.tap();
  knob.fits_the_round_screen();
  knob.tap();
  knob.fits_the_round_screen();
  knob.tap(), knob.take();
  knob.fits_the_round_screen();
  knob.tap();
  knob.fits_the_round_screen();
}

}  // namespace

int main(int count, char **arguments) {
  assert(count == 2);
  module = file_bytes(std::string(arguments[1]) + "/howmuch.wasm");
  assert(!module.empty());

  the_knob_is_spun_for_who_reads_the_first_behaviour_out();
  a_score_is_set_in_secret_and_the_table_guesses_it();
  a_round_is_one_each_with_no_behaviour_twice_and_the_best_is_kept();
  a_shared_guess_starts_in_the_middle();
  it_waits_for_a_second_person();
  a_pack_with_no_behaviours_says_so();
  the_longest_behaviour_fits_the_glass();
}
