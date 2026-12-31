#pragma once
#include "yardRig.h"
#include "model/hydrostatics.h"
#include "muster.h"
#include <cmath>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>

// The game can provide limits directly. Unspecified limits fall back to
// the trial balance rules, never inferred from how many meshes are visible.
struct Loading {
 float trade=.50f,water=.75f,food=.75f,bias=0; // positive towards the bow
 int marines=-1,required=-1,capacity=-1,banks=-1;
 bool use=false;
 static float value(const char* name,int slot,float d,float lo,float hi){
   char k[64]; if(slot)snprintf(k,sizeof k,"%s_%d",name,slot);else snprintf(k,sizeof k,"%s",name);
   char* s=getenv(k);if(!s)return d;
   char* last=nullptr;float v=strtof(s,&last);
   return (last==s || *last || !std::isfinite(v))?d:std::clamp(v,lo,hi);
 }
 void read(int slot){
   trade=value("CARGO_FILL",slot,.5f,0,1);water=value("WATER_FILL",slot,.75f,0,1);
   food=value("FOOD_FILL",slot,.75f,0,1);bias=value("STOW_BIAS",slot,0,-1,1);
   banks=value("SIDE_BANKS",slot,-1,0,4);
   marines=value("MARINE_ROOMS",slot,-1,0,4);
   required=value("CREW_REQUIRED",slot,-1,1,9999);capacity=value("CREW_CAPACITY",slot,-1,1,9999);
   use=value("USE_STORES",slot,0,0,1)>0;
 }
};
struct Outfit {
 int armor=0,banks=0,ends=0,gun=3,holds=0,sailHands=0,marine=0;
 unsigned rigFit=0;
};
struct Arrangement {
 int holds=0,stores=0,quarters=0,guns=0;
 char cells[25]={};
 // Keep artillery paired with the actual port group, including
 // the two upper groups. Empty gun rooms can take commercial loads.
 static Arrangement fit(const ShipPlan &h,Outfit kit,const Loading &load){
   Arrangement out;
   for(int i=0;i<h.n;i++)out.cells[i]=h.cells[i].role;
   int rooms=load.marines<0?kit.marine:load.marines;
   int total=h.trade+h.supplies+h.marines+h.batteries+h.extra;
   int guns=__builtin_popcount(unsigned(kit.banks)&15u);
   // 20 carries its optional batteries on the two reserved end flats.
   unsigned slot=Chart::slot[h.code];
   int convertible=(slot>=Chart::First||h.code==20||h.code==30||h.code==31||h.code==32)?total-guns:total-h.extra-guns;
   rooms=std::clamp(rooms,0,std::clamp(convertible-1,0,4));
   int holds=std::clamp(kit.holds,0,std::min(5,total-rooms-guns-1));
   // First empty the convertible berths. Preserve access and the
   // non-convertible officer/service spaces.
   for(int i=0;i<h.n;i++)if(out.cells[i]=='B'||out.cells[i]=='S'||out.cells[i]=='C'||out.cells[i]=='M')out.cells[i]='_';
   if(slot>=Chart::First){
     const auto& plan=Chart::ship(slot);
     for(int b=0;b<plan.banks;b++)if(kit.banks&(1<<b)){out.cells[plan.numbers[b]]='B';++out.guns;}
   }else if(h.code==6||h.code==4||h.code==5||h.code==28||h.code==29){
     const int g[]={11,7,18,14},l[]={7,10,8,11},c[]={7,11,15,18};
     const int east[]={7,10,8,9};
     const int ocean[]={14,18,7,11};
     const int*loc=h.code==29?ocean:h.code==28?east:h.code==4?c:h.code==5?l:g;
     for(int b=0;b<4;b++)if(kit.banks&(1<<b)){out.cells[loc[b]]='B';++out.guns;}
   }
   else{
     const int galley[]={6,7},small[]={3,1},medium[]={9,8,10,7};
     for(int b=0;b<(h.code==3?4:2);b++)if(kit.banks&(1<<b)){
       out.cells[h.code==32?11+b:(h.code==23||h.code==33)?9+b:(h.code==20||h.code==30)?4+b:(h.code==31||h.code==22)?8+b:h.code==21?galley[b]:h.code==3?medium[b]:small[b]]='B';++out.guns;
     }
   }
   auto place=[&](char role,int n){
     int done=0;
     for(int priority=0;priority<3;priority++)for(int i=0;i<h.n && done<n;i++){
       if((priority<2 && out.cells[i]=='_' && (priority || h.cells[i].role==role)) ||
          (priority==2 && out.cells[i]=='X' && (role=='C'||role=='S'||slot>=Chart::First||h.code==20||h.code==30||h.code==31||h.code==32))){
          out.cells[i]=role;++done;
       }
     }
     return done;
   };
   // Both counts are already constrained. Keep the surviving heavy
   // holds at their designed stations before filling extra quarters.
   if(slot>=Chart::First){
     out.holds=place('C',holds);
     out.quarters=place('M',rooms);
   }else{
     out.quarters=place('M',rooms);
     out.holds=place('C',holds);
   }
   out.stores=place('S',std::min(h.supplies,total-out.quarters-out.guns-out.holds));
   for(int i=0;i<h.n;i++)if(out.cells[i]=='_')out.cells[i]='X';
   return out;
 }
};
struct Mass {
 float tonnes=0, moment=0,vertical=0;
 void add(float m,float x,float y){tonnes+=m;moment+=m*x;vertical+=m*y;}
};
struct Equilibrium {
 float sink=0,trim=0,kg=0,lcg=0,mass=0,draft=0,tonnesCargo=0;
 bool clipped=false;
};
struct ShipAccount{
 Loading input;Roster crew{};Arrangement rooms{};Equilibrium target{};
 float sink=0,trim=0,shortage=0;
 double waterCarry=0,foodCarry=0;
 int hull=-1;
 static Complement limits(unsigned h,const Outfit &kit,const Loading &state,const Arrangement &layout){
   auto const& spec=shipPlan[h];
   auto base=standardCrew[spec.code];
   int need=base.required+24*(layout.guns-spec.batteries)+kit.sailHands+
             // Slot 0 is the galleon. Fitted crews already subtract their stock end guns.
             ((h>=2||kit.rigFit)?2*__builtin_popcount(unsigned(kit.ends)&3u):0);
   // Project fallback. Use a fitted roster from the gameplay host when supplied.
   int cap=need+(base.capacity-base.required)+60*(layout.quarters-spec.marines);
   if(state.required>0)need=state.required;
   if(state.capacity>0)cap=state.capacity;
   return {std::max(1,need),std::max(1,cap)};
 }
 static float fill(const ShipPlan& plan,const Arrangement& a,const Loading& in,float x){
   float first=99,last=-99;
   for(int i=0;i<plan.n;i++)if(a.cells[i]=='C'){
     first=std::min(first,plan.cells[i].x);last=std::max(last,plan.cells[i].x);
   }
   return in.trade+in.bias*std::min(in.trade,1.f-in.trade)*((x==last)-(x==first));
 }
 static Mass weigh(unsigned h,const Arrangement &a,const Loading &in,Outfit kit,int men,float &cargo){
   auto& plan=shipPlan[h];
   float displacement=plane[h][24].mass;
   Mass m;
   float perHold=.31f*displacement/plan.trade;
   float perStore=.105f*displacement/plan.supplies;
   cargo=0;
   for(int i=0;i<plan.n;i++){
     auto c=plan.cells[i];
     switch(a.cells[i]){
       case 'C':{
         float tons=perHold*fill(plan,a,in,c.x);
         m.add(tons,c.x,c.y);cargo+=tons;break;
       }
       case 'S':m.add(perStore*(.62f*in.water+.38f*in.food),c.x,c.y);break;
       case 'B':m.add((.013f+.002f*Chart::heft(kit.gun))*displacement,c.x,c.y);break;
       case 'M':m.add(.002f*displacement,c.x,c.y);break;
     }
   }
   m.add(.085f*men,-1,plan.deck-.36f);
   m.add(.022f*kit.armor*displacement,0,.46f);
   if(kit.ends&1)m.add(.004f*displacement,14,plan.deck+.9f);
   if(kit.ends&2)m.add(.004f*displacement,-14,plan.deck+1.9f);
   if(kit.ends&4)m.add(.003f*displacement,16,.52f);
   if(kit.rigFit){
     for(int j=0;j<3;j++){
       int cell=Yard::mast(kit.rigFit,j);
       float scale=.001f*displacement;
       if(cell&2)m.add(.6f*scale,Chart::ship(h).x[j],11);
       if(cell&4)m.add(scale,Chart::ship(h).x[j],j==2?18:23);
       if(cell&8)m.add(.6f*scale,Chart::ship(h).x[j]+5,16);
     }
     if(kit.rigFit&0x1000)m.add(.001f*displacement,26,8);
     if(kit.rigFit&0x2000)m.add(.001f*displacement,-22,15);
   }else m.add(.001f*kit.sailHands*displacement,1,15);
   return m;
 }
 static Equilibrium solve(unsigned h,const Loading& in,const Arrangement& a,Outfit kit,int men){
   auto &plan=shipPlan[h];auto &lut=plane[h];
   float tons,refCargo;
   Loading standard;
   Outfit ref{0,(1<<plan.batteries)-1,h?0:2,Chart::gun(h),plan.trade,0,plan.marines};
   if(kit.rigFit){ref.rigFit=Yard::stock(h);ref.ends=Yard::guns(ref.rigFit);}
   Mass base=weigh(h,Arrangement::fit(plan,ref,standard),standard,ref,standardCrew[plan.code].required,refCargo);
   Mass actual=weigh(h,a,in,kit,men,tons);
   float mass=lut[24].mass+(actual.tonnes-base.tonnes);
   int lo=0,hi=54;
   while(hi-lo>1){int mid=(lo+hi)/2;if(lut[mid].mass<=mass)lo=mid;else hi=mid;}
   const auto& l=lut[lo];const auto& r=lut[hi];
   float f=std::clamp((mass-l.mass)/(r.mass-l.mass),0.f,1.f);
   float d=(lo-24+f)*.05f;
   float center=l.centre+(r.centre-l.centre)*f;
   float moment=actual.moment-base.moment-center*(actual.tonnes-base.tonnes);
   float pitch=-moment/(l.stiffness+(r.stiffness-l.stiffness)*f);
   bool clipped=std::abs(pitch)>.05f || mass<lut[0].mass || mass>lut[54].mass;
   pitch=std::clamp(pitch,-.05f,.05f);
   float sink=d+center*pitch;
   float kg=(actual.vertical-base.vertical+lut[24].mass*.45f)/mass;
   return {sink,pitch,kg,(actual.moment-base.moment)/mass,mass,plan.metres*(-plan.keel+sink),tons,clipped};
 }
 void update(unsigned h,Outfit kit,int aboard,float dt,bool reset){
   if(reset || hull!=int(h)){hull=h;reset=true;}
   auto& plan=shipPlan[h];
   rooms=Arrangement::fit(plan,kit,input);
   auto fit=limits(h,kit,input,rooms);
   crew=Muster::assign(fit,aboard,Chart::watch(h));
   shortage=1.f-std::min(1.f,crew.current/float(crew.required));
   if(input.use && dt>0 && crew.current && rooms.stores){
     // Trial day lasts 120 seconds. The game adapter can instead supply
     // remaining water and food separately at every navigation tick.
     // Carry the sub-ULP remainder. At 60 Hz a single meal can be
     // smaller than the resolution of a partly full stores meter.
     double fraction=crew.current*dt/(120.*rooms.stores*.105*plane[h][24].mass/plan.supplies);
     auto spend=[](float& level,double& remainder,double delta){
       double next=std::max(0.,double(level)-remainder-delta);
       level=float(next);remainder=double(level)-next;
     };
     spend(input.water,waterCarry,.004*fraction/.62);
     spend(input.food,foodCarry,.001*fraction/.38);
   }
   target=solve(h,input,rooms,kit,crew.current);
   float k=reset?1.f:1.f-std::exp(-dt*1.8f);
   sink+=k*(target.sink-sink);trim+=k*(target.trim-trim);
 }
 // The original's rule for a short-handed ship: (required + aboard) / (2 x required).
 float ability() const {return crew.current==0?0.f:1.f-.5f*shortage;}
};
