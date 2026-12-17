// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Offline renderer. Distances in the local coordinates of each miniature.
#include <algorithm>
#include <cmath>
#include <cstdint>
using namespace std;
constexpr int W=1254;
using F=float;
struct V {
 F x,y;
 V operator+(V b)const{return {x+b.x,y+b.y};}
 V operator-(V b)const{return {x-b.x,y-b.y};}
 V operator*(F a)const{return {x*a,y*a};}
 F dot(V b)const{return x*b.x+y*b.y;}
 F len()const{return sqrtf(dot(*this));}
 V rotate(F c,F s)const{return {x*c-y*s,x*s+y*c};}
};
struct C {
 F r,g,b;
 C operator+(C a)const{return {r+a.r,g+a.g,b+a.b};}
 C operator*(F a)const{return {r*a,g*a,b*a};}
};
F sat(F x){return clamp(x,0.f,1.f);}
F ease(F x){x=sat(x);return x*x*(3-2*x);}
F glow(F x){return 1/(1+x*x);}
F fract(F x){return x-floorf(x);}
constexpr C gold{255,160,52}, flame{255,97,14},steel{90,117,152};
using B=uint8_t;
struct Map {
 const B* p;
 C get(int n)const{auto a=p+3*n;return {F(a[2]),F(a[1]),F(a[0])};}
 C sample(V v)const{
  F x=clamp(v.x,0.f,1252.99f),y=clamp(v.y,0.f,1252.99f);
  int i=int(y)*W+int(x);x-=int(x);y-=int(y);
  return (get(i)*(1-x)+get(i+1)*x)*(1-y)+(get(i+W)*(1-x)+get(i+W+1)*x)*y;
 }
};
constexpr V targets[]={{381,624},{833,274},{715,368},{625,506},{814,666},{627,627}};
constexpr F radii[]={53,49,35,46,59,1};
constexpr F pi=3.14159265f;
struct Scene {
 Map art[7];
 F time,journey;
 // The crankpin drives a finite length connecting rod and horizontal crosshead.
 C engine(V p,C bg)const{
  V q=p-targets[4];q.x/=0.805f;
  F d=q.len(),a=time*1.95f,c=cosf(a),s=sinf(a);
  V pin={119*c,119*s},piston={pin.x-sqrtf(493*493-(117-pin.y)*(117-pin.y)),117};
  V axis=(pin-piston)*(1.f/493), u=q-piston;
  F along=u.dot(axis),side=abs(u.x*axis.y-u.y*axis.x);
  if(d<405){
   // Furnace viewed through the spokes, behind the crank.
   V w={984+fract((p.x-520)/144)*77,555+sat((p.y-485)/390)*195};
   F vertical=sat(1-abs(p.y-674)/193);
   bg=art[4].sample(w)*(.09f+vertical*(.58f+.12f*sinf(time*15+p.x*.06f)));
   if(p.y<480 || p.y>876) bg=art[4].sample({297+(p.x-410)*.33f,317+abs(p.y-680)*.3f})*.53f;
   V z=q.rotate(c,-s);
   F edge=min(abs(z.y),abs(abs(z.x)*.8660254f-abs(z.y)*.5f));
   F metal=min({edge-23-530/max(d,30.f)-max(0.f,d-340)*.35f,370-d,d-121});
   if(metal<0){
    F shine=.7f+.38f*sinf(.011f*q.x-.006f*q.y)+.09f*cosf(d*2);
    bg=C{112,12,12}*shine+gold*(glow((metal+4)*.68f)*shine)+steel*(.45f*glow((metal+9)*.6f));
    if(d<105)bg=art[4].sample(V{943,681}+z*.56f);
   }
  }
  if(d>=395&&d<428)bg=gold*(.41f+.33f*cosf(atan2f(q.y,q.x)*5)+.12f*sinf(d*2)+glow((d-399)*.6f)+glow((d-425)*.4f));
  if(p.x<820&&p.x>395&&abs(p.y-795)<37&&d>405)bg=art[4].sample({415,p.y-90})*.6f;
  if(q.x<piston.x&&abs(u.y)<20&&p.x>158)bg=steel*(.4f+glow((u.y+8)/4)*2)+gold*(.3f*glow(u.y/12));
  if(along>0&&along<493&&side<27)bg=(gold*.48f+steel*.42f)*(.5f+glow((side-21)*.6f)+.3f*glow(side-9));

  if((q-pin).len()<47)bg=art[4].sample(V{889,755}+(q-pin).rotate(c,-s)*.81f);
  if(u.len()<47) bg=art[4].sample(V{407,805}+u*.72f);
  if(p.y<320 && p.x<410){
   F t=(320-p.y)/310, dx=(p.x-162-t*160-18*t*sinf(t*12-time*4))/(9+39*t);
   bg=bg+C{180,196,226}*(glow(dx*1.5f)*(.5f+.4f*sinf(t*29-time*10))*sat(1-t));
  }
  return bg;
 }
 C drums(V p,C bg)const{
  // Cylindrical carries: unwrap a strip of the engraved digits around each shaft.
  const F shafts[][5]={{449,66,54,43,9},{679,151,43,34,9},{838,242,35,28,9},{956,312,28,22,9},{1041,359,24,17,9},{1107,395,21,14,9},{144,237,70,47,7},{1150,415,19,11,9},{1184,433,17,10,9}};
  for(int i=0;i<9;i++){
   auto h=shafts[i];F x=(p.x-h[0])/h[3],n=(p.y-h[1])/h[2];int row=int(floorf(n+.5f));
   if(abs(x)>1||row<0||row>h[4]||(abs(n-row)>.47f && !(i==0 && abs(p.y-309)<41)))continue;
   int seed=(row+11*i+7)*(row*17+i*7+19);
   F phase=time*(.57f+(seed%173)*.012f)+seed*.127f;
   F travel=sat(fract(phase)*3.5f);
   F turn=floorf(phase)+ease(travel)+.052f*sinf(travel*pi*3)*sinf(travel*pi);
   // One two-place counter is jammed, its pawl still tries to advance.
   if(i==0 && (row==4 || row==5)){
    F kick=1.8f*glow(fract(time*1.8f)*20);
    V w={p.x-449-kick,p.y-309};
    if(abs(w.y)<40){
     if(abs(w.y)>33||abs(w.x)>40)return gold*(.57f+.26f*sinf(w.y*.2f));
     F u=(abs(w.x)-20)*(w.x>0?1:-1);
     C ink=art[5].sample({449+u*.85f,(w.x>0?174.f:282.f)+w.y*.79f});
     return ink*(.83f+.16f*cosf(u*.12f));
    }
   }
   F u=asinf(x)*.66f+turn,step=floorf(u+.5f);
   int digit=(row+int(step)%10+10)%10;
   if(i>=6){h=shafts[0];x=clamp(x,-1.f,1.f);}
   V uv={h[0]+(u-step)*h[3]*1.7f,h[1]+(digit+n-row)*h[2]};
   bg=art[5].sample(uv)*(.73f+.29f*sqrtf(1-x*x)+.21f*glow((x+.55f)*8));
  }
  if(p.y>645&&p.y<765){
   for(int i=0;i<4;i++){
    F y=711-10*i, x=141+342*i;
    if(abs(p.x-x)<133&&abs(p.y-y)<14){
     F a=asinf((p.x-x)/150)*34+time*(i%2?9:-9);
     bg=gold*(.19f+.6f*sat(sinf(a)*2)+.5f*glow(p.y-y+10))+steel*.12f;
    }
   }
  }
  return bg;
 }
 C surface(int i,V p)const{
  C col=art[i].sample(p);
  if(i==1){
   F track=833-(p.y-274)*.416f;
   F t=fract(time*.63f),dy=p.y-274-970*(1-t);
   col=col+gold*(glow((p.x-track)/12)*glow(dy/58)*2);
  }
  if(i==2)col=col+flame*(glow((p.x-712)/93)*glow((p.y-371)/19)*(.4f+.31f*sinf(time*6)));
  if(i==3){
   F k=glow((p.x-627)/61)*glow((p.y-505)/155);
   col=col+flame*(k*(.42f+.27f*sinf(time*8)+.13f*cosf(time*19)));
  }
  if(i==4)col=engine(p,col);
  if(i==5)col=drums(p,col);
  return col;
 }
 // Each camera ray traverses a sequence of solid turned rims. Occlusion
 // exposes the next miniature through the bore even before the descent.
 C trace(int i,V ray,F phase)const{
  F move=ease((phase-.26f)/.74f);
  F approach=ease(sqrtf(move)*1.72f);
  F open=ease((phase-.13f)/.46f);
  F r=radii[i];
  F z=expf(logf(594.f)*(1-move)+logf(.68f*r)*move);
  F arc=phase*pi*2;
  F roll=.22f*sinf(arc)+.36f*sinf(arc*.5f)*sinf(arc*.5f);
  V target=targets[i],middle={627,627};
  V origin=middle+(target-middle)*approach;
  F orbit=sinf(arc*.5f);
  V offset={cosf(arc)*orbit,sinf(arc)*orbit};
  if(i==1)offset=offset*(-1);
  if(i==5){
   F t=sat(journey-5);
   z=594-72*ease(t);origin.y+=59*ease(t);
   offset={-.54f*sinf(pi*t),.26f*sinf(2*pi*t)};
   roll=-.055f*sinf(2*pi*t);
  }
  z=min(z, (620-(origin-middle).len())/(1+.15f*offset.len()));
  V eye=origin+offset*(z*.24f);
  V dir=ray.rotate(cosf(roll),sinf(roll))-offset*.19f;
  dir=dir*(1+.09f*offset.dot(dir));
  V p=eye+dir*z;
  if(i==5)return surface(i,p);
  V q=p-target;
  if(open>0 && q.dot(q)<r*r*1.18f){
   F d=q.len()/r;
   if(d>open)return surface(i,p)+gold*(glow((d-open)*55)*.6f);
   for(int n=0;n<9;n++){
    F depth=n*.04f;
    V wall=q+dir*(depth*r);
    F b=atan2f(wall.y,wall.x);
    F angle=b*float(24+n*2)+(n%2?time:-time)*3;
    F tooth=n%3==1?.062f*sat(5*sinf(angle)):0;
    F edge=open*(1-.026f*n-tooth);
    F v=wall.len()/r-edge;
    if(v>0){
     F light=.42f+.27f*cosf(3*b+time*.7f)+.18f*cosf(7*b);
     return ((n%3==1?gold:steel)*light+flame*.11f)*(.7f+.83f*glow(v*140)+.16f*cosf(v*630));
    }
   }
   V next=(q+dir*(.32f*r))*(1/(r*open));
   // Radial field stop keeps the whole nested field within the inner lens.
   return trace(i+1,next,0);
  }
  return surface(i,p);
 }
};
extern "C" void render(B **maps,B *out,int size,F time,F journey){
 Scene scene;
 for(int i=0;i<7;i++)scene.art[i]={maps[i]};
 scene.time=time;scene.journey=journey;
 int i=min(5,int(journey));
 for(int y=0;y<size;y++)for(int x=0;x<size;x++){
  V ray={(2*x+1.f)/size-1,(2*y+1.f)/size-1};
  C pixel=ray.dot(ray)>1?C{}:scene.trace(i,ray,journey-i);
  *out++=clamp(pixel.b,0.f,255.f);*out++=clamp(pixel.g,0.f,255.f);*out++=clamp(pixel.r,0.f,255.f);
 }
}
