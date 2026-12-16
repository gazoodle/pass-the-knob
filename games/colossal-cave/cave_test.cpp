// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Checks the words the dial builds commands from against the original program's own
// vocabulary, and the journal that keeps an adventure on the card. The program is built for
// this computer and only its data is read: it is never run, because it stops for its input by
// a means only the WebAssembly module has.
#include <cassert>
#include <cstdio>
#include <cstdlib>

#include "journal.h"
#include "names.h"
#include "runtime/platform.h"

extern "C" {
void init(void);
// The word's number among words of this kind: 0 a way to go, 1 an object, 2 an action. A word
// the program doesn't know stops it, which reaches pause_runtime() below.
int vocab(const char *word, int kind, int value);

void pause_runtime(void) {
  std::fprintf(stderr, "The original program stopped: %s\n", cave_output());
  std::abort();
}
void begin_unwind(void *) {}
void end_unwind(void) {}
void begin_rewind(void *) {}
void end_rewind(void) {}
}

using namespace cave;

namespace {

int number(std::string_view word, int kind) { return vocab(std::string(word).c_str(), kind, 0); }

void every_object_is_called_by_the_games_word_for_it() {
  for (int id = 1; id <= 100; ++id) {
    const auto name = object_name(id);
    if (name.empty()) continue;
    // The second rod, plant and troll answer to the first one's word, which finds the first.
    const bool twin = id == 6 || id == 25 || id == 34;
    assert(number(name, 1) == (twin ? id - 1 : id));
  }
  // The ones the pictures and the rules are most tied to, by number.
  assert(object_name(8) == "bird" && object_name(19) == "food" && object_name(20) == "bottle");
  assert(object_name(40) == "carpet" && object_name(50) == "gold" && object_name(64) == "chain");
  assert(object_name(0).empty() && object_name(41).empty() && object_name(65).empty());
}

void every_verb_and_way_is_one_the_game_knows() {
  assert(number(take, 2) > 0 && number(drop, 2) > 0);
  for (const auto verb : verbs) assert(number(verb, 2) > 0);
  for (const auto way : compass) assert(number(way, 0) > 0);
  assert(number(back, 0) > 0);
  for (const auto word : magic_words) assert(number(word, 0) > 0);
}

void a_journal_reads_back_what_was_kept() {
  Journal kept;
  kept.begin(4000000000u);
  kept.add("no");
  kept.add("take lamp");
  assert(kept.text == "cave 1 4000000000\nno\ntake lamp\n");

  Journal read;
  assert(read.read(kept.text));
  assert(read.seed == 4000000000u && read.commands == kept.commands && read.text == kept.text);

  // A last line with no end was cut short as it was written, and is left out.
  assert(read.read("cave 1 7\nno\ntake la"));
  assert(read.seed == 7 && read.commands == std::vector<std::string>{"no"});

  // Nothing, something else, and a journal of another version are not journals.
  for (const char *other : {"", "cave", "hello\n", "cave 2 7\nno\n", "cave 1x 7\nno\n"}) {
    assert(!read.read(other));
    assert(read.commands.empty());
  }
}

}  // namespace

int main() {
  init();
  every_object_is_called_by_the_games_word_for_it();
  every_verb_and_way_is_one_the_game_knows();
  a_journal_reads_back_what_was_kept();
}
