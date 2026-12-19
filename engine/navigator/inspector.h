// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>
#include "../canvas.h"

namespace engine::inspector {

// The Inspector in docs/twiddle/eye.html, with its 512-pixel measurements scaled to the glass.
inline float ease(float t) {
  t = std::clamp(t, 0.f, 1.f);
  return t*t*(3 - 2*t);
}

inline Colour mix(Colour a, Colour b, float amount) {
  if (amount <= 0) return a;
  if (amount >= 1) return b;
  const int k = int(32 * amount);
  const auto channel = [&](unsigned mask) { return (((a & mask)*(32-k) + (b & mask)*k) >> 5) & mask; };
  return channel(0xf800) | channel(0x07e0) | channel(0x001f);
}

constexpr int duration = 5800;
inline int slide(int ms) {
  return std::lround(screen_size * (1 - ease(ms / 500.f) - ease((ms - (duration - 500)) / 500.f)));
}

inline void draw(Canvas &canvas, int ms, const std::vector<uint8_t> &open, const std::vector<uint8_t> &squint) {
  const bool suspicious = ms >= 2600 && ms < 3950;
  const auto &pose = suspicious ? squint : open;
  const int offset = slide(ms);
  if (offset) {
    // Slide a round brass bezel over the cover, keeping its square corners off the glass.
    constexpr int mid = screen_size / 2, radius = 177;
    for (int y = -radius; y <= radius; ++y) {
      const int half = std::sqrt(float(radius*radius - y*y));
      const int start = (mid + y)*screen_size + mid - half;
      canvas.pixels(mid - half, offset + mid + y, 2*half + 1, 1, pose.data() + 2*start);
    }
    return;
  }
  canvas.pixels(0, 0, screen_size, screen_size, pose.data());

  const auto sample = [](const std::vector<uint8_t> &art, int x, int y) -> Colour {
    const auto i = 2 * (y * screen_size + x);
    return art[i] | art[i + 1] << 8;
  };
  const int blink = ms < 3300 ? ms - 2600 : ms - 3950;
  const float shut = 1 - ease(std::abs(blink) / (blink < 0 ? 150.f : 250.f));
  const float leftward = ease((ms - 750) / 300.f) - ease((ms - 1650) / 300.f);
  const float rightward = ease((ms - 1650) / 300.f) - ease((ms - 2120) / 280.f);
  const float yaw = -.38f * leftward + .34f * rightward;
  const float pitch = -.17f * leftward + .13f * rightward;
  if (!shut && (suspicious || std::abs(yaw) < .001f)) return;

  const float cx = std::cos(yaw), sx = std::sin(yaw), cy = std::cos(pitch), sy = std::sin(pitch);
  // Reuse the same ivory samples across columns instead of taking a sine per pixel.
  uint8_t ivory_row[screen_size];
  if (!shut) {
    for (int y = 0; y < screen_size; ++y) ivory_row[y] = 169 + int(17*std::sin(y*.054f));
  }
  for (int x = 60; x < 296; ++x) {
    const int u = x - 177;
    const float h = std::sqrt(float(123*123 - u*u));
    const float top = suspicious ? 148 - .187f*u : 89 + u*u*(.00377f + .000000104f*u*u);
    const float bottom = suspicious ? 235 - .00256f*u*u : 247 - .0027f*u*u;
    const float a = shut * ease((h - 25) / 34);
    const float seam = 184 - .00071f*u*u;
    const float upper = top + (seam + 3 - top)*a, lower = bottom + (seam - 3 - bottom)*a;
    const int roof = 177 - int(h), foot = 177 + int(h);
    if (top >= bottom || roof >= top || foot <= bottom) continue;
    if (a > 0) {
      // The shutter lips slide towards each other on curved tracks. The squint supplies
      // the extra enamel that is hidden behind the bezel in the open painting.
      for (int y = roof; y < foot; ++y) {
        if (y <= upper) {
          const float edge = 148 - .187f*u;
          const float q = (upper - y) / (upper - roof);
          const int from = std::lround(top - q*(top - roof)*(1 - .15f*a*(1-q)));
          const int enamel = std::lround(edge - q*(edge - roof));
          const float exposed = suspicious ? 0 : ease((a-.12f)/.25f)*ease((edge-roof)/10)*ease((upper-y-5)/4);
          canvas.rect(x, y, 1, 1, mix(sample(pose, x, from), sample(squint, x, enamel), exposed));
        } else if (y >= lower) {
          const float q = (y - lower) / (foot - lower);
          const int from = std::lround(bottom + (q + .8f*a*q*(1-q))*(foot - bottom));
          canvas.rect(x, y, 1, 1, sample(pose, x, from));
        }
      }
    } else if (!shut && !suspicious) {
      // Rotate the globe behind the fixed brass rim. Sample exposed ivory from
      // the same side of the eye when the iris moves away.
      const int dx = x - 179;
      const float side = ease((dx+80)/160.f);
      const int left = 90 + int(8*std::sin(x*.125f)), right = 264 + int(5*std::sin(x*.135f));
      for (int y = int(top) + 5; y < bottom - 2; ++y) {
        const int dy = y - 169, d = dx*dx + dy*dy;
        if (d >= 118*118) continue;
        const float z = std::sqrt(float(118*118 - d));
        const int ix = std::lround(cx*dx - sx*z), iy = std::lround(cy*dy - sy*(sx*dx + cx*z));
        const int radius = ix*ix + iy*iy;
        if (radius > 76*76 && d > 83*83) continue;
        const float shade = .45f + .33f*ease((y-top)/29) + .22f*ease((bottom-y)/24);
        const int y0 = ivory_row[y];
        const Colour ivory = mix(sample(open, left, y0), sample(open, right, y0), side);
        const Colour base = sample(open, x, y);
        Colour pixel = mix(mix(0, ivory, shade), base, ease((d-73*73)/1560.f));
        if (radius < 74*74)
          pixel = mix(sample(open, 179+ix, 169+iy), pixel, (radius-69*69)/715.f);
        canvas.rect(x, y, 1, 1, mix(base, pixel, ease(std::min(y-top-4, bottom-y-1)/6)));
      }
    }
  }
}

}  // namespace engine::inspector
