// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#pragma once
#include "glass.h"

namespace glass {

// The blade advances on detents. Water ages independently at 24 Hz.
// The exporter supplies section volumes, the fall curve and refracting caps.
class Runoff {
 public:
  static constexpr int first = 197, parked = 221, swept = 264, clear = 278;
  static constexpr int lanes = 30, grip = 7, flight = 14, trails = 6, samples = 96;
  static constexpr int shape = 25*41;
  static constexpr size_t words = 3 + (swept-first+1)*(lanes+2) + 1025 +
                                  flight*4 + trails*samples*2 + 36*shape/2;

  bool load(const uint32_t *data, size_t count) {
    if (count < words) return false;
    const auto *p = data + count - words;
    if (p[0] != 0x31544157 || p[1] >= width || p[2] >= width) return false;
    drain_x = p[1];
    drain_y = p[2];
    positions = p+3;
    radii = positions + (swept-first+1)*(lanes+2);
    curve = radii+1025;
    paths = curve+flight*4;
    lenses = reinterpret_cast<const Pixel *>(paths+trails*samples*2);
    for (int i=0; i<=1024; ++i) if (!radii[i] || radii[i]>12) return false;
    for (int i=0; i<flight*4; ++i) if (curve[i] > (i%4==3 ? 2u : 4096u)) return false;
    return true;
  }

  // Restore just the previous droplet footprints before the blade or LED changes.
  void erase(Pane &pane) {
    while (drawn) paint(pane, stamps[--drawn], true);
  }

  bool draining() const { return falling || attached; }

  bool creeping() const {
    for (int i=0;i<trails;++i)
      if (!collected[i] && age < samples*3+i*14) return true;
    return false;
  }

  void tick(Pane &pane, int frame, bool moved, int elapsed, bool prompt=false) {
    prompting = prompt;
    if (frame<first || frame>=clear) return;
    const int step = std::min(frame, swept)-first;
    const auto *at = positions + step*(lanes+2);
    // Release from the last visible blade position when it leaves the glass.
    const auto *blade = frame==swept ? at-(lanes+2) : at;
    const int sn = std::min<uint32_t>(blade[0],4096u);
    const int cs = std::clamp(int(blade[1]),-4096,4096);
    if (moved && frame<=swept) {
      for (int i=0;i<lanes;++i) add(i,std::min<uint32_t>(1024u,at[2+i]));
    }
    if (frame>=parked && frame<swept) {
      age = elapsed;
      for (int i=0;i<trails;++i) {
        if (collected[i]) continue;
        const int index = std::clamp((age-i*14)/3,0,samples-1);
        const auto *point = paths + 2*(i*samples+index);
        const unsigned xy = point[0];
        const int radius = std::min<uint32_t>(12u,point[1]);
        if (unsigned(step)>=((xy>>18)&127)) {
          const unsigned lane = xy>>25;
          if (lane<lanes) add(lane,radius*radius*4);
          collected[i] = true;
        } else if (radius) stamp(pane,xy&511,(xy>>9)&511,radius,0);
      }
    }
    attached = 0;
    for (int i=0;i<lanes;++i) {
      auto &pool = pools[i];
      if (!pool.volume) continue;
      const int radius = radii[pool.volume];
      const int length = std::max(0,std::min(12*i+6,360*sn/4096-4) - pool.slide);
      const int edge = 4+radius/2;
      const int x = 180 + (sn*edge-cs*length)/4096;
      const int y = 360 - (sn*length+cs*edge)/4096;
      if (++pool.ticks>=grip || length<18 || frame==swept) {
        // A released bead keeps its own origin even when the blade moves again.
        if (falling < lanes*flight) drops[falling++] = {x,y,radius,0};
        pool = {};
      } else {
        ++attached;
        pool.slide += 1+(radius+pool.ticks*2)/5;
        stamp(pane,x,y,radius,0);
      }
    }
    for (int i=0;i<falling;) {
      auto &drop = drops[i];
      const auto *f = curve+4*drop.ticks;
      const int x = drop.x+(drain_x-drop.x)*int(f[0])/4096;
      const int y = drop.y+(drain_y-drop.y)*int(f[1])/4096;
      const int radius = (drop.radius*f[2]+2048)/4096;
      if (radius) stamp(pane,x,y,radius,f[3]);
      if (++drop.ticks==flight) drop = drops[--falling];
      else ++i;
    }
  }

 private:
  const uint32_t *positions, *radii, *curve, *paths;
  const Pixel *lenses;
  int drain_x, drain_y, age=0, attached=0, falling=0, drawn=0;
  bool collected[trails]{}, prompting=false;
  struct Pool { int volume, ticks, slide; } pools[lanes]{};
  struct Drop { int x,y,radius,ticks; };
  // Even a section right at the hinge can release at most once per tick.
  Drop drops[lanes*flight];
  struct Stamp { int x,y,radius,stretch; } stamps[lanes*(flight+1)+trails];

  void add(int lane, int volume) {
    auto &pool = pools[lane];
    pool.volume = std::min(1024,pool.volume+volume);
  }

  void stamp(Pane &pane,int x,int y,int radius,int stretch) {
    auto &s = stamps[drawn++];
    s = {x,y,radius,stretch};
    paint(pane,s,false);
  }

  void paint(Pane &pane,const Stamp &s,bool erase) const {
    const auto *mask = lenses + (s.stretch*12+s.radius-1)*shape;
    const int height = (s.radius*(10+s.stretch*3)+9)/10;
    for (int v=std::max(-s.y,-height);v<=std::min(width-1-s.y,height);++v) {
      for (int u=std::max(-s.x,-s.radius);u<=std::min(width-1-s.x,s.radius);++u) {
        const int lens = mask[(v+20)*25+u+12];
        if (!lens) continue;
        const int x=s.x+u, y=s.y+v, j=y*width+x;
        if (prompting && y>=237 && y<271 && x>=96 && x<264) continue;
        const auto base = pane.optics[j];
        if (base>=512 && base<4096) continue;  // Rubber and brass cover the water.
        pane.image[j] = pane.sample(x,y,erase ? base : lens);
      }
    }
  }
};
}  // namespace glass
