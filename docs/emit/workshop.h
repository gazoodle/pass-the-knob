// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#pragma once
#include <vector>

// Miniatures in right/down/out coordinates. The perspective eye follows the
// dolly, so a shaft near the camera moves against the metalwork behind it.
struct P {
 F x,y,z;
 P operator+(P b)const{return {x+b.x,y+b.y,z+b.z};}
 P operator-(P b)const{return {x-b.x,y-b.y,z-b.z};}
 P operator*(F a)const{return {x*a,y*a,z*a};}
 F dot(P b)const{return x*b.x+y*b.y+z*b.z;}
 P cross(P b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
 P unit()const{return *this*(1/sqrtf(max(1.e-10f,dot(*this))));}
};
constexpr P X{1,0,0},Y{0,1,0},Z{0,0,1};
P radial(F a){return {cosf(a),sinf(a),0};}
struct Camera {
 V centre,shift;
 F span,c,s;
 V project(P p)const{
  return (V{p.x,p.y}-centre+shift*p.z).rotate(c,-s)*(1/max(1.f,span-.52f*p.z));
 }
 V plane(V ray,F z=0)const{return centre+ray.rotate(c,s)*(span-.52f*z)-shift*z;}
};
enum Metal { unpainted, brass, bronze, iron, crimson, polish, black, enamel, pearl, copper };
struct Fragment{ F z; P n; Metal mat; };
struct Vertex{V xy;F z;P n;};
struct Workshop {
 int side;
 Camera camera;
 vector<Fragment> buf;
 F time;
 Map room;
 Workshop(int n,Camera cam,F t,Map room):side(n),camera(cam),buf(n*n,Fragment{-1e4f,{},unpainted}),time(t),room(room){}
 Vertex vertex(P p,P n)const{
  return {(camera.project(p)+V{1,1})*(side*.5f)-V{.5f,.5f},p.z,n};
 }
 void face(Vertex a,Vertex b,Vertex c,Metal mat){
  if(camera.span-.52f*min({a.z,b.z,c.z})<=1)return;
  int x0=max(0,int(ceilf(min({a.xy.x,b.xy.x,c.xy.x}))));
  int x1=min(side-1,int(floorf(max({a.xy.x,b.xy.x,c.xy.x}))));
  int y0=max(0,int(ceilf(min({a.xy.y,b.xy.y,c.xy.y}))));
  int y1=min(side-1,int(floorf(max({a.xy.y,b.xy.y,c.xy.y}))));
  if(x1<x0||y1<y0)return;
  V ab=b.xy-a.xy,ac=c.xy-a.xy;
  F d=ab.x*ac.y-ab.y*ac.x;
  if(abs(d)<.0001f)return;
  V du={ac.y/d,-ac.x/d},dv={-ab.y/d,ab.x/d};
  for(int y=y0;y<=y1;++y){
   V r=V{F(x0),F(y)}-a.xy;
   F u=r.dot(du),v=r.dot(dv);
   for(int x=x0;x<=x1;++x,u+=du.x,v+=dv.x){
    if(u<-.00005f||v<-.00005f||u+v>1.00005f)continue;
    auto &f=buf[y*side+x];
    F z=a.z+u*(b.z-a.z)+v*(c.z-a.z);
    if(z<=f.z||camera.span-.52f*z<=1)continue;
    f={z,a.n*(1-u-v)+b.n*u+c.n*v,mat};
   }
  }
 }
 void quad(P a,P b,P c,P d,P n,Metal m){
  auto v=vertex(a,n),w=vertex(c,n);
  face(v,vertex(b,n),w,m);face(v,w,vertex(d,n),m);
 }
 void bar(P a,P b,F width,F thick,Metal m,F bevel=1){
  P axis=(b-a).unit(),y=Z.cross(axis)*(width*.5f),z=Z*(thick*.5f);
  P h=y.unit(),r=h*min(width*.42f,bevel),l=Z*min(thick*.42f,bevel);
  quad(a-y+z+r,b-y+z+r,b+y+z-r,a+y+z-r,Z,m);
  for(F sign:{-1.f,1.f}){
   P v=y*sign,s=r*sign;
   quad(a+v-z,b+v-z,b+v+z-l,a+v+z-l,h*sign,m);
   quad(a+v+z-l,b+v+z-l,b+v+z-s,a+v+z-s,(Z+h*sign).unit(),m);
  }
  quad(a-y-z,a+y-z,a+y+z,a-y+z,axis*(-1),m);
  quad(b-y-z,b+y-z,b+y+z,b-y+z,axis,m);
 }
 // Surfaces of revolution, with the actual end bevel and an open bore.
 void lathe(P a,P axis,F inside,F outside,F depth,Metal m,F chamfer=1.5f,int count=64){
  P u=abs(axis.z)>.9f?X:axis.cross(Z).unit(),v=axis.cross(u);
  F h=depth*.5f,k=min({chamfer,(outside-inside)*.35f,h*.8f});
  auto band=[&](F r0,F h0,F r1,F h1,F dr,F dh){
   Vertex lastA{},lastB{};
   for(int i=0;i<=count;i++){
    F t=(i%count)*2*pi/count;
    P vec=u*cosf(t)+v*sinf(t),n=vec*dr+axis*dh;
    Vertex A=vertex(a+vec*r0+axis*h0,n),B=vertex(a+vec*r1+axis*h1,n);
    if(i){
     face(lastA,lastB,B,m);face(lastA,B,A,m);
    }
    lastA=A;lastB=B;
   }
  };
  band(outside,-h,outside,h-k,1,0);
  band(outside,h-k,outside-k,h,.74f,.68f);
  band(outside-k,h,inside+k,h,0,1);
  band(inside+k,h,inside,h-k,-.74f,.68f);
  if(inside>0)band(inside,h-k,inside,-h,-1,0);
  else band(k,h-k,0,h,0,1);
  band(inside,-h,outside,-h,0,-1);
 }
 void disc(P p,F radius,F depth,Metal m,int segments=48){
  lathe(p,Z,0,radius,depth,m,min(2.5f,radius*.15f),segments);
 }
 void bolt(P p,F r){
  disc(p,r,4,black,16);disc(p+Z*3,r*.85f,6,brass,6);
  disc(p+Z*6,r*.42f,2,iron,10);
 }
 void gear(P hub,int teeth,F module,F a,Metal m,int spokes=5){
  F r=teeth*module*.5f,depth=module*1.95f;
  lathe(hub,Z,r*.72f,r-module*1.06f,depth,m,module*.17f,teeth*5);
  lathe(hub+Z*(depth*.5f),Z,r*.74f,r*.77f,2,brass,.7f);
  disc(hub,r*.28f,depth*1.8f,m);
  for(int i=0;i<teeth;i++){
   P d=radial(a+2*pi*i/teeth);
   bar(hub+d*(r-module*1.15f),hub+d*(r+module*.88f),module*1.36f,depth,m,module*.16f);
  }
  for(int i=0;i<spokes;i++){
   P d=radial(a+2*pi*i/spokes);
   bar(hub+d*(r*.21f),hub+d*(r*.76f),r*.145f,depth*.79f,m,1.8f);
  }
  bolt(hub+Z*(depth*.9f),r*.138f);
 }
 C shade(int x,int y,V ray,C back)const{
  auto &f=buf[y*side+x];
  // Cast a soft shadow against the set and the stepped gear faces.
  int stride=max(1,side/205);
  F obstruction=0;
  if(x>stride*7 && y>stride*7){
   for(int step:{1,2,4,7}){
    F height=buf[(y-step*stride)*side+x-step*stride].z;
    obstruction+=sat((height-max(0.f,f.z))/(step*stride*camera.span*3/side)-.35f);
   }
  }
  if(!f.mat)return back*(1-.118f*obstruction);
  V pos=camera.plane(ray,f.z);
  V dir=ray.rotate(camera.c,camera.s)*.52f+camera.shift;
  P v=P{-dir.x,-dir.y,1}.unit(),n=f.n.unit();
  if(n.dot(v)<0)n=n*(-1);
  P refl=n*(2*v.dot(n))-v;
  // Cool window mullions, hot furnace, and narrow reflections of the lamps.
  F win=glow((refl.y+.37f+refl.x*.14f)*9);
  F fire=glow((refl.x-.61f+refl.y*.25f)*6);
  F key=glow((refl.x+.28f+refl.y*.33f)*13);
  F slim=glow((refl.y+refl.x*.69f-.11f)*47);
  F grain=fract(sinf(pos.x*39.112f+pos.y*119.37f+f.z*3.14f)*612.19f);
  F diff=.32f+.44f*sat(-n.x*.46f-n.y*.68f+n.z*.59f)+.27f*abs(refl.y);
  F gloss=.5f,brightness=1;
  C base{};
  switch(f.mat){
   case brass:base={193,116,32};break;
   case bronze:base={129,63,16};break;
   case copper:base={192,82,39};break;
   case iron:base={33,47,57};gloss=.22f;break;
   case black:base={17,14,13};gloss=.095f;break;
   case crimson:base={99,4,9};gloss=.27f;break;
   case enamel:base={12,48,54};gloss=.29f;break;
   case polish:base={110,116,123};gloss=.86f;break;
   case pearl:base={220,168,88};gloss=.32f;break;
   default:break;
  }
  F occ=0;
  int scale=max(1,side/340);
  for(int a:{1,3,7}){
   int k=a*scale;
   if(x>=k&&y>=k&&x+k<side&&y+k<side){
    const auto *p=&f;
    F h=(camera.span-f.z*.52f)*2*k/side;
    for(int index:{-k,k,-k*side,k*side}){
     F delta=p[index].z-f.z;
     if(delta>h*.55f)occ+=sat(delta/(h*1.6f));
    }
   }
  }
  brightness=clamp(1-.063f*occ,.35f,1.f)*(.89f+.17f*grain+.025f*sinf(pos.y*3.8f));
  C light=C{134,209,255}*(win*.88f)+C{255,138,42}*fire+C{255,218,154}*(key*1.16f+slim*.92f);
  // Warm boiler and high windows reflected in brushed or enamelled faces.
  C env=room.sample({627+refl.x*565,619+refl.y*563});
  F brush=.88f+.12f*sinf(pos.y*5.1f+pos.x*.13f);
  F edge=1-abs(n.dot(v));
  F strip=glow((refl.y-.23f*refl.x+.155f)*69);
  F flake=glow((refl.x*.51f+refl.y-.19f)*117);
  F polishLevel=f.mat==pearl?.4f:1.f;
  light=light*.61f+env*(.92f*brush*polishLevel)+C{255,232,176}*((strip+flake)*1.43f+edge*.34f);
  brightness*=1-.117f*obstruction;
  return (base*(diff*.84f+.32f*key+.23f*fire)+light*gloss)*brightness;
 }
 void steam(){
  P hub{793,651,112};
  const F angle=(time-19.8f)*4*pi/6.667f-2*pi/3;
  const P crank=radial(angle),pin=hub+crank*98+Z*97;
  const F dy=731-pin.y;
  const P slider{pin.x-sqrtf(430*430-dy*dy),731,pin.z};
  // Feet, pedestal and bearing. The axle is behind both flywheel and crank.
  for(int j:{-1,1}){
   F x=793+j*94;
   bar({x,1054,48},{793+34.f*j,674,48},54,68,enamel,6);
   bar({x,1058,48},{x,1039,48},110,110,iron,7);
  }
  bar({100,1085,80},{924,1085,80},69,95,iron,8);
  bar({125,1053,91},{940,1053,91},11,96,bronze,3);
  disc(hub-Z*71,81,70,iron);
  // Cast wheel, turned brass tyre, webs and stepped hub.
  lathe(hub,Z,318,362,78,crimson,7,192);
  lathe(hub,Z,352,367,85,brass,3,192);
  lathe(hub+Z*36,Z,325,335,9,bronze,2,192);
  lathe(hub+Z*40,Z,327,329,4,brass,.8f,192);
  for(int i=0;i<6;i++){
   auto d=radial(angle+i*pi/3);
   bar(hub+d*49,hub+d*324,40,49,crimson,6);
   bar(hub+d*63+Z*24,hub+d*328+Z*24,19,10,crimson,4);
   for(F k:{-1.f,1.f}){
    auto q=hub+Z*25+Z.cross(d)*(k*14);
    bar(q+d*85,q+d*320,2.8f,2.4f,bronze);
   }
   bar(hub+d*295,hub+d*327,63,52,crimson,5);
   bolt(hub+d*70+Z*48,9);
  }
  disc(hub,89,91,crimson);
  for(int i=0;i<6;i++){
   auto d=radial(angle+i*pi/3);
   bolt(hub+d*304+Z*27,7);
   lathe(hub+d*302+Z*27,Z,9,13,4,bronze,.7f,24);
  }
  lathe(hub+Z*46,Z,80,86,6,brass,1);
  disc(hub+Z*56,54,25,iron);
  disc(hub+Z*66,46,14,brass);
  // The same eccentric pin is used for the crank cheeks, rod eye and bearing.
  P main=hub+Z*78;
  bar(main,main+crank*98,59,21,bronze,5);
  disc(main,40,24,bronze);
  disc(main+Z*12,29,6,brass);
  bolt(main+Z*16,14);
  for(int i=0;i<6;i++)bolt(main+Z*16+radial(angle+i*pi/3)*22,3.8f);
  disc(pin-Z*18,32,36,polish);
  P a=slider,b=pin;
  bar(a,b,36,24,brass,3);
  bar(a+Z*12,b+Z*12,24,4,bronze);
  bar(a+Z*14,b+Z*14,13,2,iron);
  for(auto p:{slider,pin}){
   disc(p,42,33,brass);
   disc(p+Z*16,33,9,iron);
   disc(p+Z*21,27,9,bronze);
   lathe(p+Z*26,Z,19,25,4,brass,1);
   bolt(p+Z*27,14);
   for(int i=0;i<6;i++)bolt(p+Z*16+radial(i*pi/3)*36,3.5f);
  }
  // Reciprocating shaft, stuffing box, stationary crosshead guides and cylinder.
  lathe({slider.x-236,731,209},X,0,18,466,polish,2);
  for(int j:{-1,1}){
   F y=731+62*j;
   bar({160,y,201},{543,y,201},19,52,iron,3);
   bar({160,y,227},{543,y,227},7,9,polish);
   bar({slider.x-49,731+41.f*j,202},{slider.x+49,731+41.f*j,202},23,44,bronze,3);
   bolt({523,y,230},8);
  }
  lathe({54,731,209},X,0,112,205,enamel,6);
  for(int x:{36,119,158}){
   lathe({F(x),731,209},X,0,121,13,bronze,2);
   lathe({F(x)+5,731,209},X,100,124,7,brass,2);
  }
  lathe({181,731,209},X,0,52,54,iron,5);
  lathe({208,731,209},X,18,45,22,brass,4);
  for(int i=0;i<4;i++){
   F x=38+i*38;
   bolt({x,724,321},10);
  }
  bar({60,1020,155},{480,1020,155},78,138,enamel,9);
  bar({130,836,195},{130,998,195},88,75,iron,9);
  bar({405,802,149},{405,997,149},72,68,enamel,7);
  for(float x:{130.f,405.f}){
   F z=x<200?195:149;
   bar({x,865,z+35},{x,976,z+35},46,6,iron,2);
   bar({x,873,z+39},{x,967,z+39},35,6,black,2);
   for(float y:{849.f,981.f}){
    bar({x-49,y,z},{x+49,y,z},15,84,bronze,3);
    bolt({x-34,y,z+42},7);
    bolt({x+34,y,z+42},7);
   }
   for(int i=0;i<4;i++)bolt({x-50+i*32,1022,226},8);
  }
  bar({100,1060,116},{925,1060,116},13,56,brass,2);
  for(float x:{164.f,477.f}){
   lathe({x,640,213},Y,0,10,31,brass);
   lathe({x,614,213},Y,0,17,29,copper);
   for(float y:{596.f,628.f})lathe({x,y,213},Y,0,23,8,brass);
  }
  for(int j:{-1,1}){
   F x=793+184*j;
   lathe({x,427,10},Y,0,12,336,copper,1.8f);
   for(int y:{288,554})lathe({x,F(y),10},Y,0,19,26,brass,2);
  }
  // Meshing shafts at the back of the boiler house.
  gear({600,408,19},28,6,time*.74f,bronze);
  gear({528,504,19},12,6,(40*2.214297f+pi-time*.74f*28)/12,brass);
  gear({974,423,18},24,6,-time*.74f,brass);
 }
 // A cam winds up, then snaps back when the seized number wheel refuses to carry.
 F load()const{
  F cycle=fract((time-21.14f)/1.48f);
  F kick=cycle-.653f;
  return ease((cycle-.1f)/.55f)-ease(kick/.082f)
    +(kick>0?.18f*expf(-12*kick)*sinf(kick*69):0);
 }
 void counter(){
  F tension=load(),a=-.133f*tension;
  const P shaft{548,499,102};
  bar({286,676,35},{948,676,35},49,58,iron,5);
  bar({285,655,62},{949,655,62},12,12,brass,2);
  lathe(shaft,X,0,24,603,polish,3);
  for(int j:{-1,1}){
   const P p=shaft+X*(j*54);
   lathe(p,X,0,116,103,pearl,3,120);
   for(int k:{-1,1}){
    lathe(p+X*(47*k),X,0,120,9,bronze,1.5f,112);
    lathe(p+X*(43*k),X,0,118,3,brass,.8f,112);
   }
   const P pillar=shaft+X*(j*129);
   lathe(pillar,X,0,74,37,bronze,5);
   bar(pillar-Y*151,pillar+Y*151,31,60,enamel,5);
   bar(pillar+Z*31-Y*147,pillar+Z*31+Y*147,13,10,brass,2);
   for(int k:{-1,1})bolt(pillar+Z*42+Y*(k*112),9);
  }
  // Each drum has its own crown of teeth around the axle.
  for(int j:{-1,1}){
   auto p=shaft+X*(j*114);
   lathe(p,X,0,103,18,bronze,2);
   for(int i=0;i<30;i++){
    F t=2*pi*i/30+tension*(j<0?.043f:.212f);
    auto mid=p+P{0,sinf(t)*104,cosf(t)*104};
    bar(mid-X*10,mid+X*10,12,16,brass,2);
   }
  }
  for(int j:{-1,1}){
   const P p=shaft+Y*(j*148);
   bar(p-X*153,p+X*153,24,36,brass,4);
   bar(p-X*151+Z*18,p+X*151+Z*18,10,6,iron);
  }
  for(int j:{-1,1}){
   const P p=shaft+Y*(j*56)+Z*116;
   bar(p-X*109,p+X*109,8,8,bronze);
   bar(p-X*109+Z*4,p+X*109+Z*4,3,3,brass);
  }
  // The two gears on each side share pitch. Their angular displacements
  // are inversely proportional to their tooth counts.
  const P drive{780,498,142};
  gear(drive,24,8.5f,a,brass,6);
  gear(drive+X*170,16,8.5f,(pi-24*a)/16,bronze,5);
  gear({325,496,131},20,8.5f,-a*.44f,brass);
  gear({325,360,131},12,8.5f,(pi+20*a*.44f)/12,bronze);
  // Spring-loaded escapement. The follower remains against the tooth flank.
  P stop{766,289,177},tip{790+26*tension,402-5*tension,177};
  bar(stop,tip,22,20,iron,4);
  bar(stop+Z*10,tip+Z*10,9,6,brass);
  bar(tip,tip+X*19+Y*6,16,22,bronze,3);
  bolt(stop+Z*12,14);
  F start=(tip.x+stop.x)*.5f,finish=938;
  for(int i=0;i<90;++i){
   auto coil=[&](int n){F t=n/90.f;return P{start+(finish-start)*t,354+12*sinf(t*pi*18),174+12*cosf(t*pi*18)};};
   bar(coil(i),coil(i+1),5,5,polish);
  }
  bar({669,284,151},{959,284,151},18,29,bronze,2);
  bar({940,285,160},{940,338,160},18,22,iron);
  bar({940,327,175},{940,381,175},18,26,iron);
  bolt({940,355,190},9);
  bar({661,351,143},{706,351,143},18,35,bronze,2);
  bar({664,350,143},{664,430,143},15,29,iron);
  bolt({661,352,163},8);
  // Steam relief on the same casting as the seized shaft.
  lathe({689,330,156},Y,0,14,76,copper,2);
  lathe({689,294,156},Y,0,21,18,brass,3);
  lathe({689,344,156},Y,0,22,16,iron,2);
 }
 C number(int x,int y,V ray,const Map &digits,C base)const{
  auto &f=buf[y*side+x];
  if(f.mat!=pearl)return base;
  auto point=camera.plane(ray,f.z);
  const bool two=point.x>548;
  F u=point.x-(two?602:494);
  F angle=atan2f(point.y-499,f.z-102);
  F pitch=2*pi/10,position=(angle+load()*(two?.212f:.043f))/pitch;
  int turn=int(floorf(position+.5f));
  int digit=(10+(two?2:4)+turn)%10;
  F v=(position-turn)*pitch*116;
  if(abs(angle)>.358f){
   F edge=abs(angle)-.358f;
   return base*(.31f+.48f*glow((edge-.038f)*42)) + gold*(.21f*glow((edge-.065f)*57));
  }
  if(abs(u)>24||abs(v)>28)return base;
  if(turn!=0 && abs(v)>26)return base;
  C sample=digits.sample({449+u*.61f,59.6f+53.25f*digit+v*.71f});
  F ink=ease((151-sample.r)*.012f);
  return base*(1-.958f*ink)+C{16,8,2}*ink;
 }
 C relief(V ray,C pixel)const{
  F t=time-25.025f;
  if(t<0||t>1.22f)return pixel;
  // Moving eddies expand and cool after the third recoil.
  V d=camera.plane(ray,156)-V{689,285};
  if(d.y>10||d.y< -465||d.x< -180||d.x>360)return pixel;
  F density=0;
  for(int i=0;i<15;++i){
   F age=t-i*.021f;
   if(age<=0||age>=.88f)continue;
   V centre={age*(189+80*sinf(i*4.7f))+22*sinf(12*age)*age,
             -age*(307+68*cosf(i*2.9f))+age*age*112};
   F width=7+age*(77+19*cosf(i*1.7f));
   V q=(d-centre)*(1/width);
   F r=q.dot(q);
   if(r<5)density+=expf(-r)*(.78f-age*.84f);
  }
  F fog=1-expf(-density*(.82f+.22f*sinf(d.y*.18f+d.x*.12f+time*16)+.14f*cosf(d.x*.27f-d.y*.08f+t*12)));
  return pixel*(1-fog)+C{237,240,243}*fog;
 }
};
