// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Christmas Cracker played as the knob plays it: the real module (main.cpp) in a pack with a
// little of each kind, started from the navigator on the fake board and passed on from
// cracker to cracker. The rules have their own test (game_test.cpp). This one is about each
// kind's taps, the knob being passed on with no names, the fish's film, what the phones are
// told, and the longest of everything fitting the glass. Prints nothing and exits 0 when it
// passes. tools/test runs it with the folder the module was built into.
#include "../../engine/test_film.h"
#include "../../engine/test_knob.h"

using namespace engine;

namespace {

std::vector<uint8_t> module;
const std::string pack_path = "games/cracker.pack";
constexpr uint16_t fish_colour = 0x1234;
constexpr uint64_t film_ms = 3 * 1000 / 24;  // A film of three frames.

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

// A knob with the game on its card and nobody at its table, as the game needs nobody.
struct Table : Knob {
  explicit Table(const Files &files = usual()) : Knob(at_home, {{pack_path, pack(files)}}) {}

  void play() {
    assert(navigator.page() == Page::game);
    for (int taps = 0; taps < 4 && board->serving != pack_path; ++taps) board->tap(180, 180);
    assert(board->serving == pack_path);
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
    assert(passing());
  }
};

void every_kind_comes_and_the_knob_is_passed_on_with_no_names() {
  Table knob;
  knob.play();
  assert(knob.pulled() == 1);  // Whoever started it has the first cracker, with nothing to do first.

  std::map<std::string, int> seen;
  for (int cracker = 1; cracker <= 14; ++cracker) {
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
  assert(seen.size() == 7);
  for (const auto &[kind, count] : seen) assert(count == 2);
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
  assert(knob.passing());
}

void a_pack_with_no_films_tells_the_fortune_in_words() {
  Table knob;
  to_the_fish(knob);
  knob.board->turn(1);
  assert(!knob.passing());
  assert(std::any_of(knob.board->logged.begin(), knob.board->logged.end(), [](const std::string &line) { return line.rfind("The game has no film fish-", 0) == 0; }));
  knob.tap();
  assert(knob.passing());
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

    // A tap is still the only thing that ends it, and the next cracker is not behind a blind.
    knob.board->advance(Secret::look_ms);
    knob.tap();
    assert(knob.passing());
    knob.take();
    assert(!knob.blind());
  }
}

void a_hold_leaves_for_the_menu() {
  Table knob;
  knob.play();
  knob.hold();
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
  for (int cracker = 0; cracker < 7; ++cracker) {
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
  a_phone_is_told_the_kind_and_none_of_the_contents();
  the_fish_plays_its_film_when_the_knob_is_twisted();
  a_pack_with_no_films_tells_the_fortune_in_words();
  a_pack_with_the_fish_alone_still_plays();
  a_secret_hides_itself_and_a_swipe_or_a_twist_shows_it_again();
  a_hold_leaves_for_the_menu();
  the_longest_of_each_fits_the_glass();
}
