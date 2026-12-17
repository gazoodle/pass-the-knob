// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "../../os/main/emit_frame.h"
#include "../../os/main/card_read.h"
#include <cassert>

int main(int argc,char **argv) {
  assert(argc==2);
  auto *file=fopen(argv[1],"rb");
  assert(file && !fseek(file,0,SEEK_END));
  const auto size=ftell(file);
  emit::Header header;
  assert(board::read_at(file,0,reinterpret_cast<uint8_t *>(&header),sizeof header));
  assert(header.valid(size) && !header.valid(size-1));
  header.magic^=1;
  assert(!header.valid(size));
  emit::Disc disc;
  emit::Record record;
  uint16_t display[360*360]{};
  for(unsigned i=0;i<header.frames;++i) {
    assert(board::read_next(file,reinterpret_cast<uint8_t *>(&record),sizeof record));
    disc.unpack(record,display);
    size_t at=0;
    for(int y=0;y<360;++y) for(int x=0;x<360;++x) {
      const int dx=x*2-359,dy=y*2-359;
      const bool visible=dx*dx+dy*dy<360*360;
      assert(display[y*360+x]==(visible ? record.colours[record.indices[at++]] : 0));
    }
    assert(at<=sizeof record.indices);
  }
  uint8_t scratch;
  assert(!board::read_next(file,&scratch,1));
  fclose(file);
}
