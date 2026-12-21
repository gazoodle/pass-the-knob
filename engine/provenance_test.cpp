// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What a knob makes of the record of where it came from (provenance.h), given a record that
// tools/provenance signed with a key made for this test (tools/test), and openssl standing
// where the knob's own check of a signature is.
#include "provenance.h"

#include <cassert>
#include <cstdlib>
#include <fstream>
#include <sstream>

using engine::Origin;

namespace {

std::string folder;

std::string read(const std::string &name) {
  std::ifstream file(folder + "/" + name, std::ios::binary);
  std::stringstream all;
  all << file.rdbuf();
  std::string text = all.str();
  while (!text.empty() && text.back() == '\n') text.pop_back();
  return text;
}

bool genuine(std::string_view bytes, std::string_view signature) {
  std::ofstream(folder + "/said", std::ios::binary) << bytes;
  std::ofstream(folder + "/sig", std::ios::binary) << signature;
  const std::string command = "openssl dgst -sha256 -verify '" + folder + "/pub.pem' -signature '" + folder + "/sig' '" + folder + "/said' >/dev/null 2>&1";
  return std::system(command.c_str()) == 0;
}

const char *const mine = "aabbccddeeff";
const char *const other = "112233445566";

void a_made_knob_says_its_number_and_date() {
  const Origin is = engine::origin(read("line"), mine, genuine);
  assert(is.kind == Origin::Kind::made && is.serial == 7);
  assert(is.about == "Knob No. 7, made 2026-12-21" && is.welcome.empty());
}

void a_knob_with_no_record_says_so() {
  const Origin is = engine::origin("", mine, genuine);
  assert(is.kind == Origin::Kind::none && is.about == "No record of where it was made" && is.welcome.empty());
}

void a_record_copied_to_another_knob_is_not_that_knobs() {
  const Origin is = engine::origin(read("line"), other, genuine);
  assert(is.kind == Origin::Kind::wrong && is.serial == 0 && is.about == "Its record is another knob's");
}

void a_record_nobody_signed_is_not_its_makers() {
  std::string line = read("line");
  // The same record with one letter of what it says changed, and with no signature at all.
  std::string changed = line;
  changed[4] = changed[4] == 'A' ? 'B' : 'A';
  for (const std::string &wrong : {changed, line.substr(0, line.find('.') + 1), std::string("nonsense"), std::string("a.b")}) {
    const Origin is = engine::origin(wrong, mine, genuine);
    assert(is.kind == Origin::Kind::wrong && is.about == "Its record isn't its maker's");
  }
}

void a_clone_says_what_it_was_cloned_from() {
  const std::string child = engine::clone_record(read("line"), other);
  Origin is = engine::origin(child, other, genuine);
  assert(is.kind == Origin::Kind::cloned && is.serial == 7);
  assert(is.welcome == "Cloned from Knob No. 7" && is.about == "Cloned from Knob No. 7. Not authentic");

  // A clone of a clone came from the same made knob.
  const char *const third = "0123456789ab";
  is = engine::origin(engine::clone_record(child, third), third, genuine);
  assert(is.kind == Origin::Kind::cloned && is.about == "Cloned from Knob No. 7. Not authentic");

  // A clone's record carried to another knob is not that knob's.
  is = engine::origin(child, third, genuine);
  assert(is.kind == Origin::Kind::wrong && is.about == "Its record is another knob's");
}

void a_clone_of_a_knob_with_no_record_is_still_a_clone() {
  const Origin is = engine::origin(engine::clone_record("", other), other, genuine);
  assert(is.kind == Origin::Kind::cloned && is.serial == 0 && is.about == "A cloned Knob. Not authentic");
}

}  // namespace

int main(int, char **argv) {
  folder = std::string(argv[1]) + "/provenance";
  a_made_knob_says_its_number_and_date();
  a_knob_with_no_record_says_so();
  a_record_copied_to_another_knob_is_not_that_knobs();
  a_record_nobody_signed_is_not_its_makers();
  a_clone_says_what_it_was_cloned_from();
  a_clone_of_a_knob_with_no_record_is_still_a_clone();
}
