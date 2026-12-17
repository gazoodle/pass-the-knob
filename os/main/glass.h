// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

namespace glass {
constexpr int width = 360, pixels = width * width;
using Pixel = uint16_t;

// The page pointer is the held LCD frame. Nothing here knows how a game drew it.
struct Pane {
  std::array<Pixel,pixels> image;
  Pixel optics[pixels];
  const Pixel *lcd, *unlit;
  Pixel pcb[pixels];
  static constexpr int patch = 60;
  static constexpr size_t first_words = 5 + pixels/2 + patch*patch;
  int left, top, light;
  static constexpr int tile = 6, side = width / tile;
  Pixel mist[2][side * side], fogged[2][pixels];
  int cosine, sine;
  void (*parallel)(Pane&,int,int) = nullptr;

  static Pixel rgb(int r, int g, int b) { return (r << 11) | (g << 5) | b; }

  static Pixel fog(Pixel p, Pixel f, int a) {
    const int r = p >> 11, g = (p >> 5) & 63, b = p & 31;
    return rgb(r+(((f>>11)-r)*a>>3), g+((((f>>5)&63)-g)*a>>3), b+(((f&31)-b)*a>>3));
  }

  void frost(const Pixel *src, int index) {
    auto out = mist[index];
    for (int y = 0; y < width; y += tile) {
      for (int x = 0; x < width; x += tile) {
        unsigned r = 0, g = 0, b = 0;
        for (int v = y; v < y + tile; ++v) {
          for (int u = x; u < x + tile; ++u) {
            const auto p = src[v * width + u];
            r += p >> 11;
            g += (p >> 5) & 63;
            b += p & 31;
          }
        }
        constexpr int n = tile * tile;
        *out++ = rgb((2*r/n+24)/3, (2*g/n+52)/3, (2*b/n+28)/3);
      }
    }
    // Once the condensation settles, almost every non-lens pixel is at level six.
    for (int y = 0, j = 0; y < width; ++y)
      for (int x = 0; x < width; ++x, ++j)
        fogged[index][j] = fog(src[j], mist[index][(y/tile)*side+x/tile], 6);
  }

  bool begin(const Pixel *page, const uint32_t *data, size_t words) {
    if (!page || !data || words < first_words || data[0] != first_words || data[4] >= pixels) return false;
    left = data[4]%width;
    top = data[4]/width;
    if (left+patch > width || top+patch > width) return false;
    light = 0;
    lcd = page;
    unlit = reinterpret_cast<const Pixel *>(data + 5);
    std::memcpy(pcb, unlit, sizeof pcb);
    std::memcpy(image.data(), lcd, sizeof image);
    std::memset(optics, 0, sizeof optics);
    cosine = 65536;
    sine = 0;
    frost(lcd, 0);
    frost(pcb, 1);
    return true;
  }

  // Dirty only the solder pads, light spill and lenses within reach. A parked
  // wiper can blink without advancing the simulation or touching the SD card.
  void indicator(int state) {
    if (state == light || state < 0 || state > 2) return;
    light = state;
    const auto *src = light ? unlit+pixels+(light-1)*patch*patch : unlit+top*width+left;
    for (int y=top; y<top+patch; ++y) {
      std::memcpy(pcb+y*width+left,src,patch*sizeof(Pixel));
      src += light ? patch : width;
    }
    for (int y=std::max(0,top-16); y<std::min(width,top+patch+16); ++y)
      for (int x=std::max(0,left-16); x<std::min(width,left+patch+16); ++x) {
        const int j = y*width+x;
        image[j] = sample(x,y,optics[j]);
      }
  }

  // A lens stores a signed five-bit displacement on each axis and one light level.
  Pixel sample(int x, int y, int op) const {
    if (op >= 4096) {
      x = std::clamp(x + (op & 31) - 16, 0, 359);
      y = std::clamp(y + ((op >> 5) & 31) - 16, 0, 359);
    } else if (op >= 512) {
      const int brass = op - 512;
      return rgb((brass >> 8)*4, ((brass >> 4)&15)*4, (brass&15)*2);
    }
    int u = x, v = y;
    bool board = fully_open();
    if (sine && !board) {
      // Inverse of the external hinge in leak.html, in 16.16 panel coordinates.
      u = 400 + (((x-400)*cosine + (y+40)*sine + 32768) >> 16);
      v = -40 + (((y+40)*cosine - (x-400)*sine + 32768) >> 16);
      const int rr = (u-180)*(u-180) + (v-180)*(v-180);
      if (rr >= 180*180) {
        if (rr < 186*186) return rr < 183*183 ? 0x0821 : 0xad55;
        board = true;
      }
    }
    if (board) u = x, v = y;
    const Pixel p = (board ? pcb : lcd)[v*width+u];
    if (!op) return p;
    if (op < 512) {
      // Let the emitter show through the fog without dimming the whole board.
      const int a = board && light && p != unlit[v*width+u] ? op/2 : op;
      return fog(p, mist[board][(v/tile)*side+u/tile], std::min(a,8));
    }
    const int r = p >> 11, g = (p >> 5) & 63, b = p & 31;
    const int light = (op-4096) >> 10;
    const int gain = light < 8 ? light+7 : 13;
    const int shine = light < 8 ? 0 : (light-8)*31/19;
    return rgb(std::min(31,r*gain/14+shine+1), std::min(63,g*gain/14+2*shine+2),
               std::min(31,b*gain/14+shine+1));
  }

  // Maximum horizontal reach at each distance from the centre of the LCD.
  // Include its rim, rounding, and up to 16 pixels of lens bend along each axis.
  static constexpr auto reach = [] {
    std::array<int,212> spans{};
    int x = 211;
    for (int y = 0; y <= 211; ++y) {
      while (x*x + y*y > 211*211) --x;
      spans[y] = x;
    }
    return spans;
  }();
  int cx() const { return 400 - ((220*(cosine+sine))>>16); }
  int cy() const { return -40 + ((220*(cosine-sine))>>16); }
  bool fully_open() const { return cy() < -211; }

  void rotate(int old_x, int old_y, int start=0, int stride=1) {
    const int centre = cx(), top = cy();
    for (int y = start; y < width; y+=stride) {
      int left = width, right = -1;
      auto include = [&](int x, int v) {
        const unsigned distance = std::abs(v-y);
        if (distance >= reach.size()) return;
        left = std::min(left,x-reach[distance]);
        right = std::max(right,x+reach[distance]);
      };
      if (old_x == 180 && old_y == 180) left=0, right=width-1;
      else include(old_x,old_y);
      include(centre,top);
      left = std::max(0,left);
      right = std::min(width-1,right);
      int u = (left-400)*cosine + (y+40)*sine + 32768 + 220*65536;
      int v = (y+40)*cosine - (left-400)*sine + 32768 - 220*65536;
      for (int x=left, j=y*width+x; x<=right; ++x, ++j, u+=cosine, v-=sine) {
        const int op = optics[j];
        if (op != 0 && op != 6) {
          image[j] = sample(x,y,op);
          continue;
        }
        const int du = u>>16, dv = v>>16;
        const int rr = du*du+dv*dv;
        if (rr < 180*180) {
          image[j] = (op ? fogged[0] : lcd)[(dv+180)*width+du+180];
        } else if (rr < 186*186) {
          image[j] = rr < 183*183 ? 0x0821 : 0xad55;
        } else {
          image[j] = op ? fogged[1][j] : pcb[j];
        }
      }
    }
  }

  // The exported changes are cumulative. Hold the current step for a stationary wiper.
  bool step(const uint32_t *p, size_t remaining, bool first, int lamp = -1) {
    const unsigned header = first ? first_words : 4;
    if (remaining < header || *p < header || *p > remaining || p[1] > 65536 || p[2] > 65536 || p[3] > 2) return false;
    const bool pivot = cosine != int(p[1]) || sine != int(p[2]);
    const int old_x = cx(), old_y = cy();
    cosine = p[1];
    sine = p[2];
    indicator(lamp<0 ? int(p[3]) : lamp);
    auto cursor = reinterpret_cast<const uint8_t *>(p+header);
    const auto end = reinterpret_cast<const uint8_t *>(p+*p);
    unsigned j = 0;
    while (cursor < end) {
      const unsigned code = *cursor++;
      if (code == 255) return false; // padding follows a change, never starts one
      if (code == 254) {
        j += 126;
        if (j >= pixels) return false;
        continue;
      }
      unsigned op = code & 7;
      if (code < 128) j += code >> 3;
      else {
        if (end-cursor < 2) return false;
        j += code-128;
        op = cursor[0] | (cursor[1]<<8);
        if (op > 32767) return false;
        cursor += 2;
      }
      if (j >= pixels) return false;
      optics[j] = op;
      image[j] = sample(j%width, j/width, op);
      ++j;
      if (cursor < end && *cursor == 255) {
        if (end-cursor > 3) return false;
        while (cursor < end) if (*cursor++ != 255) return false;
      }
    }
    if (pivot) {
      if (!sine) std::memcpy(image.data(),lcd,sizeof image);
      else if (parallel) parallel(*this,old_x,old_y);
      else rotate(old_x,old_y);
    }
    return true;
  }
};
}  // namespace glass
