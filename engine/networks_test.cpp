// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The home networks a knob remembers (networks.h). Prints nothing and exits 0 when it passes.
#include <cassert>
#include "networks.h"

using engine::Networks;

namespace {

std::string names(const Networks &networks) {
  std::string all;
  for (const engine::Network &network : networks.all()) all += network.name + "=" + network.password + " ";
  return all;
}

void the_newest_is_first_and_the_one_before_is_kept() {
  Networks networks;
  const std::string home = "home-word", pub = "pub-word";
  networks.remember("Home", &home);
  networks.remember("The Anchor", &pub);
  assert(names(networks) == "The Anchor=pub-word Home=home-word ");
}

void a_name_given_again_keeps_its_password_unless_a_new_one_comes() {
  Networks networks;
  const std::string home = "home-word", pub = "pub-word", changed = "new-word";
  networks.remember("Home", &home);
  networks.remember("The Anchor", &pub);

  networks.remember("Home", nullptr);
  assert(names(networks) == "Home=home-word The Anchor=pub-word ");
  networks.remember("Home", &changed);
  assert(names(networks) == "Home=new-word The Anchor=pub-word ");

  // A new name with no password is an open network.
  networks.remember("Village Hall", nullptr);
  assert(networks.all().front().password.empty());
}

void a_fifth_pushes_the_oldest_out() {
  Networks networks;
  for (const char *name : {"One", "Two", "Three", "Four", "Five"}) networks.remember(name, nullptr);
  assert(names(networks) == "Five= Four= Three= Two= ");
  assert(!networks.knows("One") && networks.knows("Two"));
}

void no_name_forgets_them_all() {
  Networks networks;
  networks.remember("Home", nullptr);
  networks.remember("The Anchor", nullptr);
  networks.remember("", nullptr);
  assert(networks.all().empty());
}

void the_newest_that_is_heard_is_joined() {
  Networks networks;
  for (const char *name : {"Home", "The Anchor", "Village Hall"}) networks.remember(name, nullptr);

  // At home only Home is heard, among the neighbours'.
  assert(networks.prefer({"Next Door", "Home"}));
  assert(names(networks) == "Home= Village Hall= The Anchor= ");

  // Where two are heard, the newer.
  assert(networks.prefer({"The Anchor", "Village Hall"}));
  assert(networks.all().front().name == "Village Hall");

  // Where none is, nothing changes: the newest may not say its name.
  assert(!networks.prefer({"Next Door"}));
  assert(networks.all().front().name == "Village Hall");
}

void what_was_saved_is_loaded_in_its_order_without_repeats() {
  Networks networks;
  networks.load({"Home", "a"});
  networks.load({"", "b"});
  networks.load({"Home", "c"});
  networks.load({"The Anchor", "d"});
  assert(names(networks) == "Home=a The Anchor=d ");
}

}  // namespace

int main() {
  the_newest_is_first_and_the_one_before_is_kept();
  a_name_given_again_keeps_its_password_unless_a_new_one_comes();
  a_fifth_pushes_the_oldest_out();
  no_name_forgets_them_all();
  the_newest_that_is_heard_is_joined();
  what_was_saved_is_loaded_in_its_order_without_repeats();
}
