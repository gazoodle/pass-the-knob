// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Christmas Cracker played as the knob plays it: the real module (main.cpp) in a pack with a
// little of each kind, started from the navigator on the fake board and passed on from
// cracker to cracker. The rules have their own test (game_test.cpp). This one is about each
// kind's taps, the joke after it, charades being asked about, the knob being passed on with
// no names, the films of the pull and the fish, what the phones are told, and the longest of
// everything fitting the glass. Prints nothing and exits 0 when it
// passes. tools/test runs it with the folder the module was built into.
#include "../../engine/test_film.h"
#include "../../engine/test_knob.h"

using namespace engine;

namespace {

std::vector<uint8_t> module;
const std::string pack_path = "games/cracker.pack";
constexpr uint16_t fish_colour = 0x1234, pull_colour = 0x4321;
constexpr uint64_t film_ms = 3 * 1000 / 24;  // A film of three frames.
constexpr uint64_t pull_ms = 30 * 1000 / 24;  // A pull's film, which snaps at a second.

// A question as games/trivia/make-questions writes one.
std::string question(const std::string &asked, const std::vector<std::string> &its_answers) {
  std::string line = asked;
  for (const std::string &answer : its_answers) line += "\t" + answer;
  line.resize(255, ' ');
  return line + "\n";
}

using Files = std::map<std::string, std::vector<uint8_t>>;

Files usual() {
  return {{"categories", bytes_of("general\tGeneral knowledge\t12\n")},
          {"q-general", bytes_of(question("What colour is a robin's breast?", {"Red", "Blue", "Green", "Yellow"}) + question("Snow is frozen water.", {"True", "False"}))},
          {"charades", bytes_of("film|Elf\nsong|Jingle Bells\n")},
          {"words", bytes_of("Umbrella\nBicycle\n")},
          {"jokes", bytes_of("What do snowmen eat for breakfast?|Snowflakes.\nWho hides in the bakery at Christmas?|A mince spy.\n")},
          {"decrees", bytes_of("Everyone goes “Ooooooh!”\nGive a royal wave.\n")},
          {"votes", bytes_of("Christmas pudding|Trifle\nWrap every present|Wash every dish\n")}};
}

Files with_films(Files files) {
  for (const char *move : {"head", "tail", "both", "sides", "over", "still", "curl"})
    files["fish-" + std::string(move) + ".bin"] = film_of({fish_colour, fish_colour, fish_colour});
  return files;
}

std::vector<uint8_t> pack(Files files) {
  files["title"] = bytes_of("Christmas Cracker\n");
  files["players"] = bytes_of("0-12\n");
  files["game.wasm"] = module;
  return make_pack(files);
}

Files with_pulls(Files files) {
  for (const char *name : {"classic", "squib"}) files["pull-" + std::string(name) + ".bin"] = film_of(std::vector<uint16_t>(30, pull_colour));
  return files;
}

// A knob with the game on its card and nobody at its table, as the game needs nobody.
struct Table : Knob {
  explicit Table(const Files &files = usual())
      : Knob(at_home, {{pack_path, pack(files)}}), jokes(files.count("jokes")), charades(files.count("charades")) {}
  bool jokes, charades;  // What the pack has.

  // Starts the game, and says whether charades are in where it asks.
  void play(bool with_charades = true) {
    assert(navigator.page() == Page::game);
    for (int taps = 0; taps < 4 && board->serving != pack_path; ++taps) board->tap(180, 180);
    assert(board->serving == pack_path);
    if (!charades) return;
    assert(pulled() == 0);
    fits_the_round_screen();
    if (with_charades) board->turn(1);
    tap();
    assert(logged(with_charades ? "Charades are in" : "Charades are out"));
  }
  void tap() { board->tap(180, 180); }
  // Whoever is next holds the glass until the knob is theirs.
  void take() {
    board->touch(Gesture::hold, {180, 180}, {180, 180});
    board->advance(take_ms);
    board->touch(Gesture::released, {180, 180}, {180, 180});
  }

  // The kind of the cracker that is out, as the log has it, and how many have been pulled.
  std::string kind() const {
    for (auto line = board->logged.rbegin(); line != board->logged.rend(); ++line)
      if (line->rfind("Cracker ", 0) == 0) return line->substr(line->rfind(' ') + 1);
    return "";
  }
  int pulled() const {
    return static_cast<int>(std::count_if(board->logged.begin(), board->logged.end(), [](const std::string &line) { return line.rfind("Cracker ", 0) == 0; }));
  }
  bool passing() const { return board->logged.back() == "The knob is to be passed on"; }
  uint16_t ground() const { return (*board->frame)[0]; }
  // Whether the blind is down over the secret: a place at its edge, clear of any words.
  bool blind() const { return (*board->frame)[180 * screen_size + 33] != ground(); }

  // Does what the cracker that is out asks for, until the knob is to be passed on.
  void finish() {
    const std::string what = kind();
    fits_the_round_screen();
    if (what == "trivia" || what == "joke" || what == "fish") {
      if (what == "fish") board->turn(1); else tap();  // The fish is set going with a twist.
      board->advance(film_ms + 100);  // The fish's film, where there is one.
      assert(!passing());
      fits_the_round_screen();
    }
    tap();
    if (what != "joke") joke();
  }

  // Tells the joke that ends every cracker, where the pack has jokes.
  void joke() {
    if (jokes) {
      assert(!passing());
      fits_the_round_screen();
      tap();
      assert(!passing());
      fits_the_round_screen();
      tap();
    }
    assert(passing());
  }
};

void every_kind_comes_and_the_knob_is_passed_on_with_no_names() {
  Table knob;
  knob.play();
  assert(knob.pulled() == 1);  // Whoever started it has the first cracker, with nothing to do first.

  std::map<std::string, int> seen;
  for (int cracker = 1; cracker <= 12; ++cracker) {
    assert(knob.pulled() == cracker);
    ++seen[knob.kind()];
    knob.finish();

    // The knob is locked as it goes: a tap and a twist pull nothing.
    knob.tap();
    knob.board->turn(1);
    assert(knob.pulled() == cracker);
    knob.take();
    assert(knob.logged("The knob has been passed on"));
  }
  assert(seen.size() == 6 && !seen.count("joke"));  // The joke is in every one, after these.
  for (const auto &[kind, count] : seen) assert(count == 2);
}

// Charades are out unless whoever starts it twists them in.
void charades_are_asked_about_and_out_unless_chosen() {
  Table knob;
  knob.play(false);
  for (int cracker = 0; cracker < 24; ++cracker) {
    assert(knob.kind() != "charade");
    knob.finish();
    knob.take();
  }

  // A pack with no charades doesn't ask.
  Files none = usual();
  none.erase("charades");
  Table plain(none);
  plain.play();
  assert(plain.pulled() == 1);
}

// The cracker is pulled on the glass, the knob kicks at its snap, and a page is told what is
// out only once it is. A tap skips it.
void a_pull_plays_its_film_and_a_tap_skips_it() {
  Table knob(with_pulls(usual()));
  const int phone = knob.player("Rowan");
  knob.play();
  const size_t before = knob.board->clicks.size();
  knob.board->advance(1);
  assert(knob.pixel(180, 180) == pull_colour);
  assert(knob.board->sent[phone].back().find(R"("kind")") == std::string::npos);
  knob.tap();  // Skipped.
  assert(knob.pixel(180, 180) != pull_colour && knob.board->sent[phone].back().find(R"("kind")") != std::string::npos);
  assert(knob.board->clicks.size() == before);  // Skipped before its snap, which never comes.

  knob.finish();
  knob.take();
  knob.board->advance(999);
  const size_t snapping = knob.board->clicks.size();
  knob.board->advance(2);
  assert(knob.board->clicks.size() == snapping + 1);
  knob.board->advance(pull_ms);
  assert(knob.pixel(180, 180) != pull_colour);
  knob.finish();
}

// The answer about charades is undone with a swipe to the right while the first cracker is
// being pulled (engine/back.h): the question is asked again, and that cracker was never pulled.
void the_answer_about_charades_is_undone_with_a_swipe_to_the_right() {
  Table knob(with_pulls(usual()));
  knob.play(false);
  knob.board->advance(1);
  assert(knob.pixel(180, 180) == pull_colour && knob.pulled() == 1);
  knob.board->touch(Gesture::east, {120, 180}, {240, 180});
  assert(knob.pixel(180, 180) != pull_colour && knob.logged("The answer about charades was undone"));
  knob.board->turn(1);
  knob.tap();
  assert(knob.logged("Charades are in") && knob.pulled() == 2);

  // Once the cracker is open it stays.
  knob.tap();
  knob.board->touch(Gesture::east, {120, 180}, {240, 180});
  assert(knob.pulled() == 2 && std::count(knob.board->logged.begin(), knob.board->logged.end(), "The answer about charades was undone") == 1);
}

// The crackers are the table's business: a phone hears what kind is out, and none of it.
void a_phone_is_told_the_kind_and_none_of_the_contents() {
  Table knob;
  const int phone = knob.player("Rowan");
  knob.play();
  for (int cracker = 0; cracker < 14; ++cracker) {
    knob.finish();
    knob.take();
  }

  bool kinds = false;
  for (const std::string &message : knob.board->sent[phone]) {
    kinds = kinds || message.find(R"("kind":"joke")") != std::string::npos;
    for (const char *secret : {"Snowflakes", "mince spy", "snowmen", "Elf", "Jingle", "Umbrella", "Bicycle", "robin", "Jealous", "Fickle", "Ooooooh", "royal wave", "Trifle", "Wash every"}) assert(message.find(secret) == std::string::npos);
  }
  assert(kinds);
  for (const std::string &line : knob.board->logged)
    for (const char *secret : {"Snowflakes", "Elf", "Umbrella", "robin"}) assert(line.find(secret) == std::string::npos);
}

// Pulls crackers until the fish is out.
void to_the_fish(Table &knob) {
  knob.play();
  while (knob.kind() != "fish") {
    knob.finish();
    knob.take();
  }
}

void the_fish_plays_its_film_when_the_knob_is_twisted() {
  Table knob(with_films(usual()));
  to_the_fish(knob);
  const uint16_t ground = knob.ground();
  assert(ground != fish_colour);

  // A tap doesn't start it, so taking the knob can't. A twist does, either way.
  knob.fits_the_round_screen();
  knob.tap();
  knob.board->advance(42);
  assert(knob.ground() == ground && !knob.passing());
  knob.board->turn(-1);
  knob.board->advance(1);
  assert(knob.ground() == fish_colour);

  // Nothing is taken while the fish moves, and when it has, its fortune is out.
  knob.tap();
  assert(!knob.passing());
  knob.board->advance(film_ms);
  assert(knob.ground() == ground && !knob.passing());
  knob.fits_the_round_screen();
  knob.tap();
  knob.joke();
}

// A tap on the fish, which wants a twist, plays the console's film of how, and a twist then
// sets the fish going.
void a_tap_on_the_fish_shows_how_it_is_set_going() {
  constexpr uint16_t help_colour = 0x2468;
  Table knob;
  knob.board->files[Card::own_pages] = make_pack({{"help-palm.bin", film_of(std::vector<uint16_t>(48, help_colour))}});
  to_the_fish(knob);
  const uint16_t ground = knob.ground();
  knob.tap();
  knob.board->advance(100);
  assert(knob.ground() == help_colour && !knob.passing());
  knob.board->advance(2000);
  assert(knob.ground() == ground);

  knob.tap();
  knob.board->advance(100);
  knob.board->turn(1);
  knob.board->advance(1);
  assert(knob.ground() == ground && !knob.passing());  // No fish film in this pack: the fortune is out.
  knob.tap();
  knob.joke();
}

void a_pack_with_no_films_tells_the_fortune_in_words() {
  Table knob;
  to_the_fish(knob);
  knob.board->turn(1);
  assert(!knob.passing());
  assert(std::any_of(knob.board->logged.begin(), knob.board->logged.end(), [](const std::string &line) { return line.rfind("The game has no film fish-", 0) == 0; }));
  knob.tap();
  knob.joke();
}

void a_pack_with_the_fish_alone_still_plays() {
  Table knob(Files{});
  knob.play();
  for (int cracker = 0; cracker < 3; ++cracker) {
    assert(knob.kind() == "fish");
    knob.finish();
    knob.take();
  }
}

// A charade's title and the thing to describe are for whoever holds the knob, who then puts
// it down where the table can read it.
void a_secret_hides_itself_and_a_swipe_or_a_twist_shows_it_again() {
  // games/sdk/secret.h's times, which only a module can include.
  struct Secret {
    enum : uint64_t { first_ms = 6000, look_ms = 3000, slide_ms = 200, settle_ms = 1000, twist_ms = 1000 };
  };
  for (const char *kind : {"charade", "describe"}) {
    Table knob;
    knob.play();
    while (knob.kind() != kind) knob.finish(), knob.take();

    // It is there to be read, and then the blind comes down.
    assert(!knob.blind());
    knob.board->advance(Secret::first_ms - 1);
    assert(!knob.blind());
    knob.board->advance(1 + Secret::slide_ms);
    assert(knob.blind());
    knob.fits_the_round_screen();

    // A swipe lifts it for a look, whichever way it goes, and it comes down again.
    for (Gesture swipe : {Gesture::north, Gesture::east}) {
      knob.board->touch(swipe, {180, 250}, {180, 100});
      knob.board->advance(Secret::slide_ms);
      assert(!knob.blind());
      knob.board->advance(Secret::look_ms);
      assert(knob.blind());
    }
    assert(!knob.passing());

    // One click is the knob being put down. Two the same way are a twist.
    knob.board->turn(1);
    assert(knob.blind());  // Too soon after it hid.
    knob.board->advance(Secret::settle_ms);
    knob.board->turn(1);
    knob.board->turn(-1);
    knob.board->advance(Secret::twist_ms + 1);
    knob.board->turn(-1);
    knob.board->advance(Secret::slide_ms);
    assert(knob.blind());
    knob.board->turn(-1);
    knob.board->advance(Secret::slide_ms);
    assert(!knob.blind());

    // A tap is still the only thing that ends it, and neither the joke after it nor the next
    // cracker is behind a blind.
    knob.board->advance(Secret::look_ms);
    knob.tap();
    assert(!knob.blind());
    knob.joke();
    knob.take();
    assert(!knob.blind());
  }
}

// A hold leaves from the question about charades. On a cracker it asks whether to stop, since
// a finger may be held there to keep a place in what is being read out (the engine's).
void a_hold_leaves_only_from_the_question_and_asks_on_a_cracker() {
  Table leaving;
  for (int taps = 0; taps < 4 && leaving.board->serving != pack_path; ++taps) leaving.tap();
  leaving.board->abandon();
  assert(leaving.board->serving != pack_path);

  Table knob;
  knob.play();
  const Frame cracker = *knob.board->frame;
  knob.hold();
  knob.board->touch(Gesture::released, {180, 180}, {180, 180});
  assert(knob.board->serving == pack_path && *knob.board->frame != cracker);
  knob.tap();  // "Carry on" is what a tap alone does.
  assert(knob.board->serving == pack_path && *knob.board->frame == cracker);

  knob.hold();
  knob.board->touch(Gesture::released, {180, 180}, {180, 180});
  knob.board->turn(1), knob.board->turn(1);  // "Abandon game" is the menu's third line, and asks "Sure?".
  knob.tap(), knob.tap();
  assert(knob.board->serving != pack_path);
}

// The longest question, charade, joke, decree and vote a pack takes (prepare-pack), and the
// longest word.
void the_longest_of_each_fits_the_glass() {
  const std::string long_question = "In which year did the first Christmas card go on sale in London, printed for Sir Henry Cole and sold at a shilling?";
  const std::string long_answer = "Eighteen forty-three, so";
  assert(long_question.size() >= 115 && long_answer.size() == 24);
  Files files;
  files["categories"] = bytes_of("general\tGeneral knowledge\t1\n");
  files["q-general"] = bytes_of(question(long_question, {long_answer, "Seventeen ninety-nine, so", "Nineteen hundred and one", "Eighteen sixty-six, then"}));
  files["charades"] = bytes_of("play|Joseph and the Amazing Technicolor Dreamcoat, twice\n");
  files["words"] = bytes_of("Buckingham Palace Garden Party\n");
  files["jokes"] = bytes_of("What do you get if you cross a snowman with a vampire who has lost his scarf in the wind?|Frostbite, and a very cold neck, and no scarf to speak of.\n");

  files["decrees"] = bytes_of("Thank the person who passes you the knob as if you’ve won an award.\n");
  files["votes"] = bytes_of("Snow on Christmas Day, all day|Sunshine on Christmas Day, all day\n");

  Table knob(files);
  knob.play();
  for (int cracker = 0; cracker < 6; ++cracker) {
    knob.finish();
    knob.take();
  }
}

}  // namespace

int main(int count, char **arguments) {
  assert(count == 2);
  module = file_bytes(std::string(arguments[1]) + "/cracker.wasm");
  assert(!module.empty());

  every_kind_comes_and_the_knob_is_passed_on_with_no_names();
  charades_are_asked_about_and_out_unless_chosen();
  a_pull_plays_its_film_and_a_tap_skips_it();
  the_answer_about_charades_is_undone_with_a_swipe_to_the_right();
  a_phone_is_told_the_kind_and_none_of_the_contents();
  the_fish_plays_its_film_when_the_knob_is_twisted();
  a_tap_on_the_fish_shows_how_it_is_set_going();
  a_pack_with_no_films_tells_the_fortune_in_words();
  a_pack_with_the_fish_alone_still_plays();
  a_secret_hides_itself_and_a_swipe_or_a_twist_shows_it_again();
  a_hold_leaves_only_from_the_question_and_asks_on_a_cracker();
  the_longest_of_each_fits_the_glass();
}
