// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#pragma once
#include <cstdint>
#include <cstring>

namespace emit {
struct Record {
  uint16_t colours[256];
  uint8_t indices[199*512];
};
static_assert(sizeof(Record)==200*512);

struct Header {
  uint32_t magic, fps, frames;
  uint8_t padding[500];
  bool valid(uint64_t size) const {
    return magic==0x31504d45 && fps==24 && frames>=2 && frames<=24*120 &&
           size==sizeof(Header)+frames*sizeof(Record);
  }
};
static_assert(sizeof(Header)==512);

struct Disc {
  uint16_t left[360];
  Disc() {
    for (int y=0;y<360;++y) {
      int x=0, dy=2*y-359;
      while ((2*x-359)*(2*x-359)+dy*dy>=360*360) ++x;
      left[y]=x;
    }
  }

  void unpack(const Record &frame, uint16_t *dst) const {
    // Keep the palette on the internal stack, away from the PSRAM streams.
    uint16_t palette[256];
    std::memcpy(palette,frame.colours,sizeof palette);
    const auto *p=frame.indices;
    for (int y=0;y<360;++y,dst+=360) {
      const int edge=left[y];
      for (int x=edge;x<360-edge;++x) dst[x]=palette[*p++];
    }
  }
};
}
