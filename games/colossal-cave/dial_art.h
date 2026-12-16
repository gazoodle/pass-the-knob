// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#pragma once

#include <cstdint>
#include <initializer_list>

#include "knob.h"
#include "view.h"

namespace cave {

struct Panel {
  int left, top, width, height, radius;
  uint8_t opacity;

  bool operator==(const Panel &other) const {
    return left == other.left && top == other.top && width == other.width && height == other.height &&
           radius == other.radius && opacity == other.opacity;
  }
};

class DialArt {
 public:
  bool scene(const View &view) {
    ready_ = false;
    panels_.clear();
    if (!view.frame) return false;
    if (!read("dial/rooms", view.frame->offset, frame_.data(), sizeof frame_)) return false;
    for (const auto &layer : view.layers) {
      if (!draw_layer(layer)) return false;
    }
    ready_ = true;
    return true;
  }

  void draw(std::initializer_list<Panel> panels) {
    if (!ready_) return;
    if (!panels.size()) {
      knob::pixels(0, 0, side, side, frame_.data());
      return;
    }
    // Turning through choices usually changes only text. Reuse the shaded image until
    // the scene or panel geometry changes, and always start from the original composite.
    if (!std::equal(panels.begin(), panels.end(), panels_.begin(), panels_.end())) {
      shaded_.assign(frame_.begin(), frame_.end());
      for (const auto &panel : panels) shade(panel);
      panels_.assign(panels);
    }
    knob::pixels(0, 0, side, side, shaded_.data());
  }

  bool inventory(std::string_view id) {
    View view;
    place_layer(view, id, 180, 236, 150);
    if (view.layers.empty()) return false;
    panels_.clear();
    frame_.fill(knob::rgb(19, 25, 24));
    ready_ = draw_layer(view.layers.front());
    return ready_;
  }

 private:
  static constexpr int side = knob::screen_size;
  std::array<uint16_t, side * side> frame_{};
  std::vector<uint16_t> shaded_;
  std::vector<Panel> panels_;
  std::vector<uint8_t> sprite_;
  bool ready_ = false;

  static bool read(std::string_view file, int offset, void *into, size_t bytes) {
    constexpr size_t band = 16 * 1024;
    auto *data = static_cast<uint8_t *>(into);
    for (size_t done = 0; done < bytes;) {
      const size_t count = std::min(bytes - done, band);
      if (knob::read(file, offset + done, data + done, count) != int(count)) {
        knob::log(std::string("Colossal Cave could not read ") + std::string(file));
        return false;
      }
      done += count;
    }
    return true;
  }

  static uint16_t blend(unsigned ink, unsigned paper, unsigned alpha) {
    if (alpha == 255) return ink;
    const unsigned inverse = 255 - alpha;
    const unsigned red = ((ink >> 11) * alpha + (paper >> 11) * inverse + 127) / 255;
    const unsigned green = (((ink >> 5) & 63) * alpha + ((paper >> 5) & 63) * inverse + 127) / 255;
    const unsigned blue = ((ink & 31) * alpha + (paper & 31) * inverse + 127) / 255;
    return (red << 11) | (green << 5) | blue;
  }

  void shade(const Panel &panel) {
    constexpr auto ink = knob::rgb(19, 25, 24);
    const int right = panel.left + panel.width;
    const int bottom = panel.top + panel.height;
    const int radius = panel.radius;
    for (int y = std::max(0, panel.top); y < std::min(side, bottom); ++y) {
      const int dy = std::max({0, panel.top + radius - y, y - (bottom - 1 - radius)});
      for (int x = std::max(0, panel.left); x < std::min(side, right); ++x) {
        const int dx = std::max({0, panel.left + radius - x, x - (right - 1 - radius)});
        if (dx * dx + dy * dy > radius * radius) continue;
        auto &paper = shaded_[y * side + x];
        paper = blend(ink, paper, panel.opacity);
      }
    }
  }

  bool draw_layer(const Layer &layer) {
    const Sprite &sprite = *layer.sprite;
    const int pixels = sprite.width * sprite.height;
    sprite_.resize(3 * pixels);
    if (!read("dial/sprites", sprite.offset, sprite_.data(), sprite_.size())) return false;
    const auto *alpha = sprite_.data() + pixels * 2;
    const int bottom = std::min({side, layer.top + layer.height, layer.clip_bottom});
    const int right = std::min(side, layer.left + layer.width);
    for (int y = std::max(0, layer.top); y < bottom; ++y) {
      const int source_row = (y - layer.top) * sprite.height / layer.height * sprite.width;
      for (int x = std::max(0, layer.left); x < right; ++x) {
        const int origin = source_row + (x - layer.left) * sprite.width / layer.width;
        if (!alpha[origin]) continue;
        const unsigned colour = sprite_[2 * origin] | (sprite_[2 * origin + 1] << 8);
        auto &target = frame_[y * side + x];
        target = blend(colour, target, alpha[origin]);
      }
    }
    return true;
  }
};

}  // namespace cave
