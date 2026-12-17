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
constexpr F pi=3.14159265f;
#include "workshop.h"
#include <memory>
#include <cstring>

constexpr V targets[]={{381,624},{834,273},{715,367},{626,509},{793,427},{627,627}};
constexpr F clearance[]={22,12,8,2.8f,27,1};
constexpr V middle={627,627};
Camera view(int i,F phase,F time){
  F arc=phase*2*pi;
  F orbit=sinf(.5f*arc);
  F move=ease((phase-(i==4?.22f:.15f))/(i==4?.77f:.84f));
  F roll=(.213f*sinf(arc)+.25f*orbit*orbit)*(i==4?.29f:1)*ease((1-phase)*5)*ease(phase*6);
  if(i==3)roll+=.32f*sinf(arc*1.5f)*orbit;
  V shift=V{cosf(arc),sinf(arc)}*(.23f*orbit);
  V target=targets[i];
  if(i==5){
    F t=ease(phase);
    F radius=590-153*sinf(pi*t);
    V centre=middle+V{28*sinf(2*pi*t),-57*sinf(pi*t)};
    V delta={-.107f*sinf(2*pi*t),.044f*sinf(pi*t)};
    return {centre,delta,radius,1,0};
  }
  F span=594*powf(clearance[i]/594,move);
  F aim=ease((phase-.14f)/.458f);
  V centre=middle+(target-middle)*aim;
  if(i==4){
    // Aim between the moving spokes as the lens crosses the wheel plane.
    F crossing=time<23?19.8f:26.467f;
    F a=(time-crossing)*4*pi/6.667f;
    F lock=a>0?1-ease(a/.55f):1-ease((-a-.41f)/1.26f);
    centre=centre+V{sinf(a),1-cosf(a)}*(224*lock);
    shift=V{-.205f,-.04f}*(1-ease((phase-.17f)/.37f));
  }else{
    F sway=sin(pi*aim)*min(span*.21f,73.f);
    centre=centre+V{-sinf(arc),cosf(arc)}*sway;
  }
  span=min(span,619-(centre-middle).len());
  return {centre,shift,span,cosf(roll),sinf(roll)};
}

struct Scene {
 Map art[7];
 F time,journey;
 int current;
 Camera cam;
 unique_ptr<Workshop> fly,gears;
 C drums(V p,C bg)const{
  // Cylindrical carries: unwrap a strip of the engraved digits around each shaft.
  const F shafts[][5]={{449,66,54,43,9},{679,151,43,34,9},{838,242,35,28,9},{956,312,28,22,9},{1041,359,24,17,9},{1107,395,21,14,9},{144,237,70,47,7},{1150,415,19,11,9},{1184,433,17,10,9}};
  for(int i=0;i<9;i++){
   auto h=shafts[i];F x=(p.x-h[0])/h[3],n=(p.y-h[1])/h[2];int row=int(floorf(n+.5f));
   if(abs(x)>1||row<0||row>h[4]||abs(n-row)>.47f)continue;
   int seed=(row+11*i+7)*(row*17+i*7+19);
   F phase=time*(.57f+(seed%173)*.012f)+seed*.127f;
   F travel=sat(fract(phase)*3.5f);
   F turn=floorf(phase)+ease(travel)+.052f*sinf(travel*pi*3)*sinf(travel*pi);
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
 void prepare(int n){
  current=min(5,int(journey));
  cam=view(current,journey-current,time);
  if(current>=2&&current<=4){
    fly=make_unique<Workshop>(current==4?n:max(280,int(n*ease((journey-3.08f)*2.18f))),current==4?cam:view(4,0,time),time,art[4]);
    fly->steam();
  }
  if(current>=2){
    int k=current==5?n:current<=3?max(240,n/4):max(n/3,int(n*ease((journey-4.14f)*2.45f)));
    gears=make_unique<Workshop>(k,current==5?cam:view(5,0,time),time,art[4]);
    gears->counter();
  }
 }
 C machinery(int i,V ray)const{
   const Workshop &w=i==4?*fly:*gears;
   int x=clamp(int((ray.x+1)*w.side*.5f),0,w.side-1);
   int y=clamp(int((ray.y+1)*w.side*.5f),0,w.side-1);
   V p=w.camera.plane(ray);
   if(i==5){
    C rear=drums(p,art[5].sample(p));
    rear=rear*(1-.5f*ease((784-p.y)/132)*ease((p.y-150)/144)*ease((p.x-155)/139)*ease((1090-p.x)/180));
    return w.relief(ray,w.number(x,y,ray,art[5],w.shade(x,y,ray,rear)));
   }
   V q=p-targets[4];
   C rear=art[4].sample(p);
   // The back room is visible between the pipes before the wheel is passed.
   F wall=max(abs(q.x)-181,abs(q.y)-131);
   if(wall<0){
    F h=ease((266-cam.span)/232)*(current==4);
    V inner=q*((1-h)/237)+ray.rotate(w.camera.c,w.camera.s)*h;
    inner=inner*(1/max(1.f,inner.len()*1.005f));
    rear=machinery(5,inner)*(.45f+.55f*h);
   }
   if(abs(wall)<8)rear=gold*(.24f+.41f*glow(wall+4)+.23f*glow(wall-6));
   if(p.x>939 && p.x<1125 && p.y>510 && p.y<864){
    F light=sat((rear.r-rear.b)/180);
    rear=rear+flame*(light*(.22f+.14f*sinf(time*14+p.x*.04f)));
   }
   // The original leaking coupling lives on the stationary boiler wall.
   if(p.x<400&&p.y<320){
    F t=(320-p.y)/310,dx=(p.x-162-134*t-19*t*sinf(12*t-time*4))/(7+38*t);
    rear=rear+C{174,189,222}*(glow(dx*1.4f)*(.51f+.4f*sinf(29*t-time*10))*sat(1-t));
   }
   return w.shade(x,y,ray,rear);
 }
 // The child stays behind the actual die, gold bus, can seam or hot filament.
 // A ray hits one surface only. The lens straightens as it clears the opening.
 C trace(int i,V ray,F phase)const{
  if(i>=4)return machinery(i,ray);
  const Camera lens=i==current?cam:view(i,0,time);
  V p=lens.plane(ray),q=p-targets[i];
  C skin=art[i].sample(p);
  F edge=0,width=1,heat=0;
  if(i==0){
    if(time<2.83f || time>33.1f){
     int k=clamp(int(p.y)*W+int(p.x),0,W*W-1);
     if(memcmp(art[0].p+k*3,art[6].p+k*3,3))return skin;
    }
    // Rectangular die in the diamond socket.
    V die=q.rotate(.736f,.677f);
    edge=max(abs(die.x)-40,abs(die.y)-38);
    width=58;
    if(edge>=0)return skin+gold*(glow(edge*1.7f)*.6f);
  }else if(i==1){
    F track=833-(p.y-274)*.416f;
    F pulse=glow((p.x-track)/12)*glow((p.y-274-970*(1-fract(time*.63f)))/58);
    F lead=q.x+.157f*q.y;
    edge=max(abs(lead)-52-.20f*q.y,abs(q.y-.044f*lead)-19);
    width=62;
    if(edge>=0)return skin+gold*(pulse*2+glow(edge)*.76f);
    // Fine raised conductors run the length of the pad.
    F line=abs(fract((lead+6)/12)-.5f)*12;
    if(line<.75f && abs(lead)>18)return gold*(1.4f-.9f*line);
    heat=.41f;
  }else if(i==2){
    // Curved lips of the metal can, measured in the original photograph.
    F top=351-.394f*q.x-.00086f*q.x*q.x;
    F bottom=387-.289f*q.x-.00255f*q.x*q.x;
    F centre=(bottom+top)*.5f;
    F h=min((bottom-top)*.5f,min((p.x-570)*.26f,(820-p.x)*.25f));
    edge=abs(p.y-centre)-h;
    width=128;
    if(edge>0){
      F spill=glow(edge/3)*glow(q.x/115);
      F lathe=sin((q.y+.31f*q.x)*24+3*sinf(q.x*.2f));
      F brushed=.92f+.08f*fract(sinf(p.x*24+p.y*36)*3456)+.046f*lathe;
      return skin*brushed+flame*(spill*(.65f+.13f*sinf(time*6)))+gold*(glow((edge-.4f)*5)*.9f);
    }
    heat=.81f;
  }else{
    // The turns of the coil have different depths on the near and far sides.
    edge=max(abs(q.x)-43,abs(q.y)-91);
    width=108;
    if(edge>0||!fly){
     F k=glow(q.x/58)*glow(q.y/144);
     return skin+flame*(k*(.41f+.24f*sinf(time*8)));
    }
    heat=.67f;
  }
  F straight=ease((phase-.51f)/.47f);
  V inner=q*((1-straight)/width)+ray.rotate(lens.c,lens.s)*straight;
  if(i==3){
   F heatwave=.004f*(1-straight);
   inner.x+=heatwave*sinf(time*9+p.y*.68f);
   inner.y+=heatwave*cosf(time*11+p.x*.47f);
  }
  inner=inner*(1/max(1.f,inner.len()*1.007f));
  C next=trace(i+1,inner,0);
  F occlusion=1-ease((phase-.46f)/.49f);
  C result=next*(1-occlusion*(i==3?.78f:.43f));
  if(i==3){
    F closest=999;
    for(F side:{1.f,-1.f}){
     F x=q.x/33;
     if(abs(x)>1.1f)continue;
     F arc=asinf(clamp(x,-1.f,1.f));
     F dz=side*sqrtf(max(0.f,1-x*x))*26;
     F y=q.y-6.5f*side-arc*side*13/pi;
     y+=dz*(lens.shift.y+.08f*ray.y)*ease((lens.span-5)/29);
     F d=hypotf((y-26*roundf(y/26)),max(0.f,abs(q.x)-33));
     closest=min(closest,d);
     if(d<2.45f)return C{255,108,6}+C{0,143,140}*glow(d*.93f);
    }
    // The front grid casts a row of dark vertical shadows.
    if(abs(q.x)>18 && abs(fract((q.x+3)/25)-.5f)<.043f)
      return C{57,24,10}+gold*(.43f*glow(q.y/58));
    result=result+flame*(occlusion*glow(closest/4)*1.5f);
  }
  return result+flame*(occlusion*heat*(.52f+.82f*glow(edge/3)));
 }
};

extern "C" void render(B **maps,B *out,int size,F time,F journey){
 Scene scene;
 for(int i=0;i<7;i++)scene.art[i]={maps[i]};
 scene.time=time;scene.journey=journey;
 scene.prepare(size);
 for(int y=0;y<size;y++)for(int x=0;x<size;x++){
  V ray={(2*x+1.f)/size-1,(2*y+1.f)/size-1};
  C pixel=ray.dot(ray)>1?C{}:scene.trace(scene.current,ray,journey-scene.current);
  *out++=clamp(pixel.b,0.f,255.f);*out++=clamp(pixel.g,0.f,255.f);*out++=clamp(pixel.r,0.f,255.f);
 }
}
