// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#pragma once

#include <algorithm>
#include <array>
#include <string_view>
#include <vector>

#include "runtime/platform.h"

namespace cave {

struct Frame {
  int location;
  std::string_view state, scene, title;
  int offset;
  std::string_view overlay;
};

struct Sprite {
  std::string_view id;
  int offset, width, height;
};

struct InventoryArt {
  int object;
  std::string_view id, label;
};

#include "asset_index.h"

struct Layer {
  const Sprite *sprite;
  int left, top, width, height;
  int clip_bottom, object;
};

struct View {
  const Frame *frame = nullptr;
  std::vector<Layer> layers;
};

enum Object {
  lamp = 2, grate = 3, cage = 4, bird = 8, door = 9, snake = 11, fissure = 12,
  bottle = 20, plant = 24, plant_on_rim = 25, dragon = 31, chasm = 32,
  troll = 33, bear = 35, pirate_note = 36, batteries = 39, vase = 58, chain = 64,
};

inline const Sprite *sprite_for(std::string_view id) {
  const auto found = std::find_if(std::begin(sprites), std::end(sprites),
                                  [id](const Sprite &sprite) { return sprite.id == id; });
  return found == std::end(sprites) ? nullptr : found;
}

inline const InventoryArt *inventory_for(const CaveState &state, int object) {
  int property = state.property[object];
  if (property < 0) property = -1 - property;
  std::string_view variant;
  switch (object) {
    case lamp: variant = property ? "shining" : "unlit"; break;
    case bird: variant = property ? "bird-in-wicker-cage" : "free-bird"; break;
    case bottle: variant = property == 2 ? "oil" : property ? "empty" : "water"; break;
    case batteries: variant = property ? "spent-batteries" : "fresh-batteries"; break;
    case vase: variant = property ? "broken-shards" : "intact-vase"; break;
    case chain: variant = property ? "wall-fastened-chain" : "loose-chain"; break;
  }
  const auto found = std::find_if(std::begin(inventory_art), std::end(inventory_art),
                                 [object, variant](const InventoryArt &art) {
                                   return art.object == object && (variant.empty() || variant == art.id);
                                 });
  return found == std::end(inventory_art) ? nullptr : found;
}

inline std::string_view frame_state(const CaveState &state, int location) {
  switch (location) {
    case 8: case 9: return state.property[grate] > 0 ? "open" : "closed";
    case 17: case 27: return state.property[fissure] > 0 ? "with-crystal-bridge" : "without-crystal-bridge";
    case 21: return state.departure == 27 ? "from-west-bank" : "from-east-bank";
    case 94: return state.property[door] > 0 ? "open" : "closed";
    case 117: case 122: return state.property[chasm] > 0 ? "collapsed" : "intact";
    default: return "default";
  }
}

inline void place_layer(View &view, std::string_view id, int centre, int bottom, int size,
                        int clip_bottom = 360, int object = 0) {
  const Sprite *sprite = sprite_for(id);
  if (!sprite) return;
  const int longest = std::max(sprite->width, sprite->height);
  const int width = std::max(1, sprite->width * size / longest);
  const int height = std::max(1, sprite->height * size / longest);
  view.layers.push_back({sprite, centre - width / 2, bottom - height, width, height, clip_bottom, object});
}

inline bool present(const CaveState &state, int object) {
  return state.place[object] == state.location || state.fixed[object] == state.location;
}

// A loose thing drawn lying in the room: one that is here, has a picture, and is not shown as
// part of another (the cage, while the bird in it is drawn as a bird in a cage).
inline bool lying(const CaveState &state, int object) {
  if (!present(state, object) || (object == cage && state.property[bird] > 0 && present(state, bird))) return false;
  return inventory_for(state, object) != nullptr;
}

// Where each loose thing lies along the front of the room. A thing keeps its place for as long
// as the player stays, so taking one doesn't move another under the finger.
struct Shelf {
  int room = 0;
  std::array<int8_t, 101> slot;  // By object, or -1 for one that isn't lying here.

  Shelf() { slot.fill(-1); }

  void settle(const CaveState &state) {
    if (state.location != room || state.dark) slot.fill(-1);
    room = state.location;
    if (state.dark) return;

    for (int object = 1; object <= 100; ++object) {
      if (!lying(state, object)) slot[object] = -1;
    }
    for (int object = 1; object <= 100; ++object) {
      if (!lying(state, object) || slot[object] >= 0) continue;
      int8_t free = 0;
      while (std::find(slot.begin(), slot.end(), free) != slot.end()) ++free;
      slot[object] = free;
    }
  }
};

inline View resolve_view(const CaveState &state, bool show_transition, const Shelf &shelf) {
  View view;
  if (state.dark) return view;
  const bool transition = show_transition && state.transition > 0;
  const int location = transition ? state.transition : state.location;
  const auto variant = frame_state(state, location);
  const auto found = std::find_if(std::begin(frames), std::end(frames), [location, variant](const Frame &frame) {
    return frame.location == location && frame.state == variant;
  });
  if (found == std::end(frames)) return view;
  view.frame = &*found;

  if (transition) {
    if (found->overlay == "blocking-snake") place_layer(view, found->overlay, 183, 260, 164);
    if (found->overlay == "seedling") place_layer(view, found->overlay, 172, 253, 43);
    return view;
  }

  if (location == 35 || location == 110) {
    place_layer(view, "figure-silhouette", location == 35 ? 185 : 178, 158, 31, 153);
  }
  if (present(state, plant) || (present(state, plant_on_rim) && state.property[plant] > 0)) {
    const int stages = std::clamp(state.property[plant] / 2, 0, 2);
    constexpr std::string_view names[] = {"seedling", "12-foot-plant", "hole-height-plant"};
    constexpr int sizes[] = {43, 153, 232};
    if (location == 25) place_layer(view, names[stages], 172, 253, sizes[stages]);
    if (location == 23 || location == 67) {
      place_layer(view, names[stages], location == 23 ? 163 : 190, 286, sizes[stages], 244);
    }
  }
  if (present(state, dragon)) {
    place_layer(view, state.property[dragon] > 0 ? "fallen-dragon" : "live-dragon",
                location == 121 ? 184 : 178, 244, 225);
  }
  if (location == 19 && present(state, snake)) place_layer(view, "blocking-snake", 183, 260, 164);
  if (present(state, troll)) place_layer(view, "standing-troll", location == 117 ? 154 : 196, 238, 153);
  if ((present(state, bear) || state.place[bear] == -1) && state.property[bear] < 3) {
    constexpr std::string_view bears[] = {"aggressive-bear", "calm-seated-bear", "freed-bear"};
    place_layer(view, bears[std::clamp(state.property[bear], 0, 2)], 218, 246, 145);
  }
  if (present(state, pirate_note)) place_layer(view, "dust-inscription-decal", 207, 230, 63);
  for (int dwarf = 0; dwarf < std::min(5, state.dwarves); ++dwarf) {
    place_layer(view, "encounter-dwarf", 108 + 35 * dwarf, 221 + 6 * dwarf, 83);
  }
  if (state.pirate) place_layer(view, "bearded-pirate", 226, 231, 118);

  // Dropped objects may appear in any room. They lie along the foreground, where the shelf
  // has put them, the later ones to either side and then in a row behind.
  constexpr int positions[] = {148, 199, 118, 228, 91, 261, 172};
  for (int object = 1; object <= 100; ++object) {
    const int slot = shelf.slot[object];
    if (slot < 0) continue;
    if (const auto *art = inventory_for(state, object)) {
      place_layer(view, art->id, positions[slot % 7], 263 - 21 * (slot / 7), location == 3 ? 54 : 45, 360, object);
    }
  }
  return view;
}

}  // namespace cave
