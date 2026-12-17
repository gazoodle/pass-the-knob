// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "../../../os/main/runoff.h"
#include "../../../os/main/card_read.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <string>

int main(int argc, char **argv) {
  assert(argc==4);
  auto *file = fopen(argv[1],"rb");
  assert(file);
  assert(!fseek(file,0,SEEK_END));
  const long size=ftell(file);
  assert(size>0 && size%4==0);
  rewind(file);
  std::vector<uint32_t> data(size/4);
  auto bytes=reinterpret_cast<uint8_t *>(data.data());
  assert(board::read_at(file,0,bytes,size));
  uint8_t scratch[3];
  assert(board::read_at(file,11,scratch,3) && !memcmp(bytes+11,scratch,3));
  assert(!board::read_at(file,size-1,scratch,3));
  assert(!board::read_at(file,UINT64_MAX,scratch,3));
  fclose(file);
  static glass::Pane pane;
  static glass::Pixel page[glass::pixels], wet[glass::pixels], open[glass::pixels];
  for (int n=2;n<=3;++n) {
    file=fopen(argv[n],"rb");
    assert(file && fread(page,sizeof page,1,file)==1);
    fclose(file);
    assert(!pane.begin(page,data.data(),4));
    glass::Runoff flow{};
    assert(!flow.load(data.data(),2));
    assert(!flow.load(data.data(),data.size()-1));
    assert(flow.load(data.data(),data.size()));
    const size_t stream=data.size()-glass::Runoff::words;
    assert(pane.begin(page,data.data(),stream));
    int age=0;
    assert(!pane.step(data.data(),2,true));
    const uint32_t bad[]={5,65536,0,0,0xffffffff};
    assert(!pane.step(bad,5,false));
    size_t at=0;
    for(int i=0;i<=360;++i) {
      assert(pane.step(data.data()+at,stream-at,i==0));
      at+=data[at];
      if(i==0||i==360)assert(!memcmp(page,pane.image.data(),sizeof page));
      if(i==140){
        assert(memcmp(page,pane.image.data(),sizeof page));
        if(n==2)memcpy(wet,pane.image.data(),sizeof wet);
        else assert(memcmp(wet,pane.image.data(),sizeof wet));
      }
      if(i==221){
        assert(pane.light==1);
        const int j=149*360+296;
        const auto red=pane.image[j];
        pane.indicator(0);
        assert(pane.image[j]!=red);
        pane.indicator(1);
        assert(pane.image[j]==red);
        if(n==2)memcpy(open,pane.image.data(),sizeof open);
        else assert(!memcmp(open,pane.image.data(),sizeof open));
      }
      if(i>=flow.first && i<flow.clear){
        const auto base=pane.image;
        flow.tick(pane,i,true,age++);
        if(n==2 && i==242){
          assert(flow.draining());
          auto stopped=pane.image;
          for(int t=1;t<=36;++t){
            flow.erase(pane);
            assert(pane.image==base);
            flow.tick(pane,i,false,age++);
            if(t==5)assert(flow.draining() && pane.image!=stopped);
            if(t>=21)assert(!flow.draining());
            if(t==22)stopped=pane.image;
            if(t==36)assert(stopped!=pane.image);
          }
        }
        if(i==246)assert(flow.draining());
        flow.erase(pane);
        assert(pane.image==base);
      }
      if(i==flow.clear)assert(!flow.draining());
      if(i==284)assert(pane.light==2);
      if(i==284||i==140||i==162||i==221||i==243||i==310){
        auto name=std::string(argv[n])+"-"+std::to_string(i)+".rgb565";
        file=fopen(name.c_str(),"wb");
        assert(file && fwrite(pane.image.data(),sizeof page,1,file)==1);
        fclose(file);
      }
    }
    assert(at==stream);
  }
}
