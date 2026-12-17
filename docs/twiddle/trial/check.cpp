#include "engine.h"
#include "fake_board.h"
#include "navigator.h"
#include "test_pack.h"
#include "picture.h"
#include <cassert>
using namespace engine;
int main(){
  FakeBoard board;
  board.net={true,"Pass the Knob","http://192.168.4.1",1,false};
  board.files["games/leak.pack"]=file_bytes("build/packs/leak.pack");
  Navigator nav;
  Engine engine(board,nav);
  for(int i=0;i<20 && nav.page()!=Navigator::Page::directory;i++) board.turn(1);
  assert(nav.page()==Navigator::Page::directory);
  board.tap(180,180);
  board.advance(700);
  board.tap(180,180);
  if(nav.page()==Navigator::Page::objection) board.tap(180,180);
  for(auto &s:board.logged)fprintf(stderr,"%s\n",s.c_str());
  const auto first=*board.frame;
  board.advance(10400);
  assert(*board.frame!=first);
  const auto wet=*board.frame;
  board.advance(5400);
  assert(*board.frame!=wet);
  board.turn(20);
  board.advance(7500);
  assert(*board.frame==first);
  board.tap(180,180);
  board.advance(10500);
  board.turn(5);
  board.advance(1000);
  assert(*board.frame!=wet && *board.frame!=first);
  board.advance(21000);
  assert(*board.frame==first);
}
