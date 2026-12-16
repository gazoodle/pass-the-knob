// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The words the dial builds commands from. Each must be a word the game itself knows, and
// cave_test.cpp asks the game's own vocabulary about every one of them.
#pragma once

#include <iterator>
#include <string_view>

namespace cave {

// The game's word for each object, by the object's number: 1 to 40, then the treasures from
// 50 (section 4 of runtime/glorkz, where an object is 1000 more than its number). The second
// rod, plant and troll are objects of their own, with the first one's word.
inline constexpr std::string_view common_objects[] = {
    "keys", "lamp", "grate", "cage", "rod", "rod", "steps", "bird", "door", "pillow",
    "snake", "fissure", "tablet", "clam", "oyster", "magazine", "dwarf", "knife", "food", "bottle",
    "water", "oil", "mirror", "plant", "plant", "stalactite", "shadow", "axe", "drawings", "pirate",
    "dragon", "chasm", "troll", "troll", "bear", "message", "volcano", "vending", "batteries", "carpet"};
inline constexpr int first_treasure = 50;
inline constexpr std::string_view treasure_objects[] = {
    "gold", "diamonds", "silver", "jewels", "coins", "chest", "eggs", "trident",
    "vase", "emerald", "pyramid", "pearl", "rug", "spices", "chain"};

// Empty for a number that is no object.
inline std::string_view object_name(int id) {
  if (id > 0 && id <= int(std::size(common_objects))) return common_objects[id - 1];
  if (id >= first_treasure && id < first_treasure + int(std::size(treasure_objects))) return treasure_objects[id - first_treasure];
  return {};
}

// What can be done to a thing, besides taking it or putting it down. The same list is
// offered for every thing, so the list gives no puzzle away.
inline constexpr std::string_view take = "take", drop = "drop";
inline constexpr std::string_view verbs[] = {"open", "close", "light", "off", "wave", "attack", "feed", "throw",
                                             "fill", "pour", "drink", "eat", "read", "rub", "break", "wake"};

// The ways to go that every room is asked about, compass first, so that a way out is called
// what the room's description calls it. Then the rest of what "More directions" offers.
inline constexpr std::string_view compass[] = {"north", "east", "south", "west", "northeast", "southeast",
                                               "southwest", "northwest", "up", "down", "in", "out"};
inline constexpr std::string_view back = "back";

// The magic words, each offered as an action once the game has said it or the player has.
inline constexpr std::string_view magic_words[] = {"xyzzy", "plugh", "plover"};

}  // namespace cave
