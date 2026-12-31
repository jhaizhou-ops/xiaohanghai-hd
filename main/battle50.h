#pragma once
#include <memory>
#include <array>
#include <simd/simd.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "seats97.h"
#include "duel105.h"
#include "helm120.h"
#include <map>
#include <string>
#include <vector>
// Coordinates follow the pilot's translating water grid. One unit is
// 1.55 metres on the 15. Velocity is relative to the same moving water.
#include "shark.h"
#include "sharkform.h"
namespace Shark{Form shape(int id);simd_float3 section(int kin,float s);}                                  // 见 sea_shapes.mm
namespace Duel {
using V=simd_float2;
using P=simd_float3;
using Q=simd_float4;
using std::min;using std::max;using std::clamp;
using float3=P;
#define constant static const
#define float3(...) simd_make_float3(__VA_ARGS__)
#include "model/lineChase.inc"
#include "model/frigateChase.inc"
#include "model/linePorts.inc"
#include "model/frigatePorts.inc"
#undef float3
#undef constant
constexpr float ratio=1.17f/1.55f, pi=3.14159265f;
inline V nose(float a){return {cosf(a),sinf(a)};}
inline V across(V a){return {-a.y,a.x};}
inline P lift(V x,float height){return {x.x,height,x.y};}
inline float dot(V a,V b){return simd_dot(a,b);}
inline float len(V a){return simd_length(a);}
inline float wrap(float a){return remainderf(a,2*pi);}
inline float sat(float x){return clamp(x,0.f,1.f);}
#include "hull52.h"
#include "damage51.h"
#include "gunnery101.h"
#include "play/lantern/goods.h"
#include "speed112.h"
#include "model/naval34/fleet.h"
struct Sample {
 Q a,b,c,o,ports[60];
};
static_assert(sizeof(Sample)==1024);
struct Boat {
 V at{},vel{};
 float yaw=0,scale=1;
 V f()const{return nose(yaw);}
 V side()const{return across(f());}
};
struct Aim {float angle=0,range=0;int side=0,open=0;bool bearing=false,inRange=false;float wait=0;int ready=0;};
#include "cloth55.h"
struct Health {
 float hull=100,rig=100,hit=0,flash=0;
 int fired=0,hits=0,splashes=0,volleys=0;
 int side=0;
 float firedAt[12]{},hitSide=0;
 P lastHit{},lastGun{};
 float missing55=0;
};
struct Ball {P pos{},vel{};int from=0;float life=0,bite=0;int to=-1,salvo=0;}; // bite: points of durability, a gun's share of the salvo; to: the ship it is bound for, -1 the sea
enum Kind {Flash=1,Ember,Wood,Water,Steam,Flame,Plank=10,Jet,Glow,Chip,SailScrap54=14,Gore};
struct Particle {P pos{},v{};float age=0,span=0,size=0,seed=0;int kind=0;};
#include "impact53.h"
struct Fight {
 // Ship 0 is the player's flagship, ship 1 the enemy's. The rest of both
 // fleets follow. Everybody fights whoever foe[] names.
 static constexpr int Ships=seats97;
 int n=2,side[Ships]={0,1},foe[Ships]={1,0};
 bool lost[Ships]{};float gone[Ships]{}; // out of it, and seconds since
 float went(int k)const{return sinking(k)?gone[k]:0.f;}
 Impact53 reaction[Ships];
 Casualty wreck[Ships];Q lipDepth[Ships][16]{};
 Boat b[Ships];Health hp[Ships];Sample sample[Ships]{};
 bool valid=false,bold=false,assist=false,paused=false; // bold: the player has opened the fight with a beast that would not begin it
 int enemySide[Ships]{},result=0;
 float clock=0,finish=0,dist=0;                    // clock 是自然秒，给画面和字幕
 double war=0;                                     // 战钟：装填、贴舷、炮弹、命令都看它。0.11 是一拍，一拍真过 brisk112 分之 .11 秒
 float kick=0;
 Aim sight[Ships];
 unsigned dice=27931;
 int count=0;
 std::array<Ball,480> balls;
 std::array<Particle,5184> particles;
 int live=0,peak=0,blocked=0;
 float sampleAge=10;
 bool log=false;
 void reset(bool trace){
   std::destroy_at(this);::new(static_cast<void*>(this)) Fight{};log=trace;      // 原地重建，花括号不能省：没写初值的成员靠它清零。写成 *this=Fight{} 要在栈上另摆一整份（680 KB），iPhone 主线程栈才 1 MB，一开战就停
   for(int k=0;k<Ships;k++)side[k]=k==1;
 }
 // Who else is in it: `ours` friends of the flagship, `theirs` of the enemy's.
 void muster97(int ours,int theirs,int allies=0){
   n=2+ours+theirs;
   for(int k=2;k<n;k++){
     side[k]=k>=2+ours;
     // A line lays itself against the ship abreast of it to begin with.
     int row=side[k]?k-2-ours:k-2;
     foe[k]=side[k]?(row<ours?2+row:0):(row<theirs?2+ours+row:1);
     const int aid=2+ours-allies;const bool friends=k>=aid&&!side[k];
     line111[k]=friends?2:side[k];head111[k]=friends?aid:side[k];mark111[k]=-1;
   }
 }
 bool sunk97(int k)const{return sinking(k)&&wreck[k].sink>6.f;}
 // 朝谁走和朝谁开炮是两回事。开炮照原版（ddc20、def80）：按座位从头数，打头一条够得着的，所以够得着旗舰就先打旗舰。
 // 只有玩家给僚舰定过打法、下过令的（作者 2026-12-23 要的），先打玩家点的那条，够不着再照原版。谁都够不着时，瞄着要去找的那条。
 bool bears97(int k,int j)const{
   V gap=b[j].at-b[k].at;if(!ranged102(k,len(gap)))return false;
   for(int i=0;i<ship(k).count;i++)if(mountedG(k,i)){
     auto a=toWorldG(k,localAxisG(k,i));
     if(dot(gap,V{a.x,a.z})>=len(gap)*cosf(traverseG(k,i)))return true;
   }
   return false;
 }
 float glance97[Ships]{};
 void aim97(){
   if(n==2||result)return;
   if(!beat111)for(int k=0;k<n;k++)glance97[k]=.055f*k;
   for(int k=0;k<n;k++){
     if(lost[k]||shipless(k))continue;
     // 每条船六拍看一眼，错开着看。
     if(k&&float(war)<glance97[k]&&!lost[foe[k]])continue;
     glance97[k]=max(glance97[k],float(war))+.66f;
     if(k)mark111[k]=choose111(k);
     const int fort=shore104.seat;const bool stone=shore104.on&&!side[k]&&!lost[fort]&&!order111[k].what&&bears97(k,fort);      // 打港口：炮口对得上港口就先打港口，对不上才打船（ddc20）
     int best=stone?fort:called111(k);if(best>=0&&!stone&&!bears97(k,best))best=-1;
     for(int j=0;best<0&&j<n;j++)if(side[j]!=side[k]&&!lost[j]&&bears97(k,j))best=j;
     if(best<0)best=k&&mark111[k]>=0?mark111[k]:nearest111(k);
     if(best>=0&&best!=foe[k]){
       if(const int c=called111(k);log)fprintf(stderr,"FOE97 %.4f %d %d %d 点名=%d%s\n",clock,k,foe[k],best,c,c>=0&&!bears97(k,c)?" 够不着":"");
       foe[k]=best;enemySide[k]=0;
     }
   }
 }
 // A friend, or a wreck not yet under, that lies across the line of fire.
 bool screened97(int k,V way,float reach)const{
   if(n==2)return false;
   for(int j=0;j<n;j++){
     if(j==k||j==foe[k]||sunk97(j)||(side[j]!=side[k]&&!lost[j]))continue;
     V gap=b[j].at-b[k].at;float along=dot(gap,way);
     if(along<0||along>reach)continue;
     float half=b[j].scale*(18.f*fabsf(dot(across(b[j].f()),way))+(5.f+flare102[j])*fabsf(dot(b[j].f(),way)))+1.5f;
     if(fabsf(dot(gap,across(way)))<half)return true;
   }
   return false;
 }
 float random(){dice=dice*1664525u+1013904223u;return (dice>>8)*(1.f/16777216.f);}
 float signedRandom(){return 2.f*random()-1.f;}
 float heave(int k)const{return valid&&!walled(k)?sample[k].o.y:0;}
 int deck105()const{const int s=shellOf(fit103[0].flags);return s&&!ownShell(s)?33+s:code[0];}      // 白刃战在哪副甲板上打：换了船壳的有自己的（melee/deck 34 起是 33＋船壳号），别的按船型
 int face102(int k)const{const int s=shellOf(fit103[k].flags);return s&&!ownShell(s)?100+s:int(code[k]);}      // 写名字、贴小图用的船号：换了整副船壳的是 100＋船壳号，见 instruments.h 的 sv_hullName
 // The original's interval (96910): (550 - gunnery)/10 + 5 - batteries, and 1100 for our
 // own flagship. Torn rigging and a thinned crew do not slow the guns.
 // 七件宝贝在海战里的四样，只管我方，数在 play/lantern/goods.h：标志字高位随旗舰的装配带进来
 int good(int k,int what)const{return side[k]||walled(k)||finned(k)?0:goodPct(fit103[0].flags,what);}
 float reload(int k)const{return walled(k)?loads104():.11f*(((k?550:1100)-captain[k].gunnery)/10+5-min(5,batteries103(k)))*goodBy(-good(k,GD_RULER));}
 // Everybody aboard. The original fires one shot per ship each time her guns
 // are laid, for all her batteries together, and a shot that strikes without
 // sinking kills none to five, never the last man. Here that shot is a whole
 // broadside: its first ball home settles how many.
 int men[Ships]{},fallen[Ships]{};unsigned lots=0x3d09u;
 float mourned[Ships]{};int toll[Ships]{};
 // 这一下掉了几点耐久，什么时候掉的（原版 d3584、d5088）；had 是挨之前剩几点
 float struck115[Ships]{};int chips115[Ships]{};
 void chip115(int k,int had){const int n=had-points102(k);if(n<=0)return;chips115[k]=n;struck115[k]=clock;if(log)fprintf(stderr,"CHIP115 %.3f %d -%d = %d\n",clock,k,n,points102(k));}
 // What each ship has done, for the experience the original pays: broadsides
 // that told (debe0), those of a lucky gunner (dedb0), ships sent down (de580).
 struct Deeds104 {int hits=0,tells=0,sunk=0;} deeds[Ships];
 void kill100(int k,int from){
   if(hp[k].hull<=0||lost[k])return;
   lots=lots*1664525u+1013904223u;
   int dead=min(int((lots>>16)%6),men[k]-1);if(dead<=0)dead=0;
   if(log)fprintf(stderr,"MEN %.3f %d<-%d -%d = %d\n",clock,k,from,dead,men[k]-dead);
   if(!dead)return;
   men[k]-=dead;fallen[k]+=dead;toll[k]=dead;mourned[k]=clock;waver102(k,false);
 }
 unsigned code[Ships]{15,14};
 const Vessel34& ship(int k)const{return ships34[code[k]];}
 int guns(int k)const{return ship(k).sides/2;}
 bool rowing(int k)const{return (code[k]>=20&&code[k]<=23)||code[k]>=30;}
 float beam54(int k,float x,float y=1.f)const{
   auto &s=ship(k);
   float t=clamp(x+18,0.f,36.f),u=clamp((y-.03f)*4/(s.deck-.06f),0.f,4.f);
   int j=min(35,int(t)),r=min(3,int(u));
   auto width=[&](int i){return s.beam[i][j]+(t-j)*(s.beam[i][j+1]-s.beam[i][j]);};
   float w=width(r)+(u-r)*(width(r+1)-width(r));
   if(rowing(k)&&y>s.deck-.26f){
      for(int i=0;i<s.sides;i+=2)if(fabsf(s.pins[i].x-x)<.58f)w=max(w,fabsf(s.pins[i].z));
   }
   return w;
 }
 float top34(int k,float x)const{
   auto &s=ship(k);
   if(!rowing(k))return s.top;
   return fabsf(x)>9.7f?s.top:s.deck;
 }
 // The frigate has an independent helm. Close from outside, rake at
 // medium range, turn away before crossing the opponent's stem.
 V orders(int k,V self,V target,V targetV,float yaw,V wind,float t){
   int &enemySide=this->enemySide[k];if(k>1)t+=2.3f*k;
   V gap=target-self;float d=max(.01f,len(gap));V n=gap/d,axis=nose(yaw);
   float side=dot(n,across(axis));
   if(!enemySide)enemySide=side>0?1:-1;
   if(side*enemySide<-.45f)enemySide=-enemySide;
   V parallel=across(n)*float(-enemySide);
   // At eight tenths of her guns' reach the original turns her broadside on.
   const float turn=near102(k);const int way=way111(k);
   V desired=n;
   canvas111[k]=1;if(way==Follow111)return follow111(k,self);
   if(runs102(k))desired=simd_normalize(self-b[0].at);          // run for it
   else if(way==Go111)desired=order111[k].to-self;
   else if(way==Dart111){
     // In to eight tenths of the reach, then off until half as far again (dda90, ddb60).
     // 我方僚舰炮打出去了才退，见 fleet.inc 和 spent111。
     if(mine111(k));else if(d<turn)drawn111[k]=true;else if(d>turn*1.875f)drawn111[k]=false;
     desired=drawn111[k]?-n:n;
   }
   else if(!charges102(k)){
     float radius=.75f*turn+7.f*sinf(.23f*t);
     float close=clamp((d-radius)*.049f/lens102(),-1.38f,1.52f);
     desired=d>turn?n+parallel*.39f:parallel+n*close;
   }
   if(mine111(k)&&!runs102(k))return seek111(k,yaw,desired,way==Go111?len(desired):d)*way112(k,yaw);
   return simd_normalize(tack111(desired,wind))*way112(k,yaw);
 }
 void fx(int kind,P pos,P vel,float life,float size){
   // Saturating the particle pool must never alter the next shot's spread.
   float seed=random();
   if(live==int(particles.size()))return;
   particles[live++]={pos,vel,0,life,size,seed,kind};peak=max(peak,live);
 }
 // Presentation samples never feed back into the hit test, crew, RNG
 // or damage.
 struct Entry81 { Q at{},drive{}; };
 static constexpr int rounds81=480;
 Entry81 shots81[rounds81]{};
 unsigned serial81=0;
 #include "smog84.h"
 #include "aftermath51.inc"
 // Preserve the v51 shot stream for existing duels. Visual layer counts
 // below may vary freely without moving the next ballistic draw.
 unsigned smokeSeed52=49171;
 bool ironSkin[Ships]{};int plates[Ships]{};
 Fit103 fit103[Ships]{};
 int stout101(int k)const{return walled(k)?shore104.whole:finned(k)?hide:fit103[k].any()?fit103[k].stout:durability101(code[k],plates[k]);}
// What her figurehead adds to each piece; a ship without a gun has no piece at all.
 int temper103(int k)const{return (fit103[k].figure==Dragon103?2:0)-(fit103[k].gun>5?piece101[std::clamp(gun57[k],0,5)]:0);}
 int batteries103(int k)const{return fit103[k].any()?fit103[k].banks:__builtin_popcount(mountedC[k]&15u);}
 void burst(P pos,V axis,V driftV,bool impact,bool iron=false,float size=1){
   // Solid shot: the much briefer strike and splinter fan reveal the
   // impact. A magazine vent retains the larger, slower combustion plume.
   float scale=clamp(size,.55f,1.45f);
   float flash=iron?1.29f:.88f;
   unsigned next=dice;
   for(int j=0;j<1+6*((impact?9:6)+13);j++)next=next*1664525u+1013904223u;
   dice=smokeSeed52;
   V tangent=across(axis);
   fx(Flash,pos,lift(axis*(impact?4.f:9.f)+driftV,1.3f),impact?.084f:.123f,impact?flash*scale:1.75f);
   // Fan of sparks. The long-lived tips cool into dull flecks as they fall.
   for(int i=0;i<(impact?13:9);++i){
     V out=axis*(4.f+random()*17.f)+tangent*signedRandom()*(impact?12.f:5.f);
     bool wood=impact&&!iron&&i%3!=0;
     fx(wood?Wood:Ember,pos,lift(out+driftV,random()*(impact?14.f:8.f)-1.f),
        .22f+random()*(wood?1.3f:impact?.76f:.37f),scale*(.04f+random()*(wood?.1f:iron?.095f:.046f)));
   }
   if(impact){
      // Fragments carried up over the far gunwale remain visible even
      // when solid timber occludes the point where a round struck.
      for(int j=0;j<3;++j){
         V side=axis*(2.f+4.f*random())+tangent*6.2f*signedRandom();
         P rise=lift(side+driftV,8.f+random()*8.f);
         if(iron)fx(Ember,pos,rise,.16f+.22f*random(),scale*.079f);
         fx(Ember,pos,rise*1.14f,.39f+random()*.35f,scale*(.047f+.064f*random()));
      }
   }
   smokeSeed52=dice;dice=next;
 }
 // One frame of acoustic events, kept independent of particle budgets
 // and ballistic RNG. ship is the emitter, position is in the pilot grid.
 int gun57[Ships]{4,0};
 float span102=1.5f;                                        // one of the original's units in ours, see grid102
 float lens102()const{return span102/1.5f;}                  // 1 with the 15, more the smaller she is
 struct Cue56 {int kind,ship,index;V at;int weapon;float station;};
 Cue56 cues56[512]{};
 unsigned notes56=0;
 void record56(int kind,int ship,int index,P pos,int from){
    if(notes56<512){
      float station=dot(pos.xz-b[ship].at,b[ship].f())/max(.5f,b[ship].scale);
      cues56[notes56++]={kind,ship,index,pos.xz,gun57[from],station};
    }
 }
 #include "launchC.h"
 #include "pierce54.h"
 #include "boarding102.h"
 #include "tactics111.h"
 // 稳定航速，我们的单位每秒。僚舰跟领头的走，起了逃意的凭自己的帆；海怪也是这一套，见 beast.h。
 Air112 air112;float windward112=0,order112=1;               // windward112：air112 里 128 对着我们坐标的哪个角度
 float unit112()const{return span102/(128*.11f);}
 // 战钟走多快，和航行同一个数（helm120.h）；船在战钟里走多少、转多少都照原版，变的只是真过了几秒。
 // 判混战时全场停一下（hold114）：船只剩二十分之一的速度，海、帆、火照常。
 float brisk112()const{return helm120::brisk()*(hold114>0?.05f:1);}
 // 此刻旗舰的帆摆在哪：自动永远最好，手动看玩家
 int head112(float yaw)const{return 128+int(lroundf(remainderf(yaw-windward112,2*pi)*128/pi));}
 int trim112()const{return best112(head112(b[0].yaw),air112.wind);}      // 自动会摆的角度
 void haul112(float by){if(hand112)yard112=wrap112(yard112+by),laid112=true;}
 static float wrap112(float y){return y-128*ceilf((y-64)/128);}      // 到头了从另一边接着转：差半圈的帆是同一个样子（cfe30）
 void take112(bool hand){if(hand&&!hand112)yard112=trim112();hand112=hand;}
 bool moor127=false;                                                       // 玩家旗舰停泊：一步不走，舵照样打得动（航行那头在 pilot.hpp 的 moor）。原版停泊时舵也不动，原地转是 作者 2026-12-27 要的
 bool hand112=false,laid112=false;float yard112=0;                         // 玩家自己调帆，和航行同一个开关、同一套规矩（trim120.inc）：只管帆朝哪边，摆到最好和自动一样快。yard112 是帆对船头的角度，一圈 256，左右各到 64；laid112：玩家动过手了
 // 这个角度吃到自动的几成；low、high：从最好的角度往两头，不少于九成五的有多宽，两头满 128 就是怎么摆都一样
 struct Trim112{int best=0,low=0,high=0;float share=1;};
 Trim112 reach112()const{
   Trim112 t;const float yaw=b[0].yaw;t.best=trim112();const int top=max(1,sail112(0,yaw,Best112));auto part=[&](float y){return sail112(0,yaw,int(lroundf(wrap112(y))));};t.share=float(part(yard112))/top;
   while(t.low<64&&part(t.best-t.low-1)*20>=top*19)t.low++;while(t.high<64&&t.high+t.low<128&&part(t.best+t.high+1)*20>=top*19)t.high++;return t;
 }
 Rig112 rig112(int k)const{return rigOf112(code[k],fit103[k]);}
 static Rig112 rigOf112(unsigned type,const Fit103 &f){
   Rig112 r=rigs112[type];if(!f.any())return r;
   const int size=hulls101[type].size;r={{f.mast[0],f.mast[1],f.mast[2]},f.flags,r.oars,f.banks};
   if(f.need>0)r.oars=max(0,f.need-hands112(r,size))/40;      // 账上没有桨舱这一项，从所需水手倒推：桨舱一间要 40 人
   return r;
 }
 int beat112(int k,float yaw)const{return sail112(k,yaw,k||!hand112?Best112:int(lroundf(yard112)));}      // 原版每拍走的 1/128 格
 int sail112(int k,float yaw,int yard)const{                // 帆摆在 yard 时走多快
   int h=runs102(k)?k:head111[k];if(walled(h))h=k;
   const int head=legendOf(fit103[h].flags)==LG_DUTCH?128+(remainderf(yaw-windward112,2*pi)<0?-32:32):head112(yaw),size=hulls101[code[h]].size;const auto r=rig112(h);
   if(h)return other112(r,size,head,air112);
   auto worn=[&](int what){for(int j=0;j<n;j++)if(!line111[j]&&!lost[j]&&fit103[j].figure==what)return true;return false;};
   auto under=[&](int y){return flagship112(r,size,head,air112,men[0],need102[0],k&&way111(k)!=Follow111?canvas111[k]:order112,worn(Eagle103),worn(Afloat103),y);};
   return yard==Best112?under(yard):min(under(yard),under(Best112));      // 原版自动那个角不总是最快的，封顶在自动：手动不比自动快（同 trim120.inc）
 }
 float way112(int k,float yaw)const{if(!k&&(moor127||hove128))return 0;return beat112(k,yaw)*unit112()*goodBy(good(k,GD_WIND));}
 float swing112(int k)const{return helm120::swing(hulls101[code[k]].size,k?0:captain[0].steer);}
 float turn112(int k,float off,float turn,float beat)const{return helm120::turn(swing112(k),off,turn,beat);}
 #include "fall111.h"
#include "beast.h"
#include "shore104.h"
 // Swept segment against an oriented, tapered hull. Hits use the
 // projectile track, never the target selected when the order was given.
 bool strike(int k,Ball &shot,P old,float dt){
   auto &a=b[k];V f=a.f(),s=a.side();
   V q=(old.xz-a.at+a.vel*dt)/a.scale;
   V step=(shot.pos.xz-old.xz-a.vel*dt)/a.scale;
   // Sweep in the moving target's own roll/pitch frame. The surface is
   // sampled from this hull's loft, including the raised end batteries.
   auto local=[&](V rel,float y){
     return valid?toLocalG(k,lift(rel,(y-heave(k))/a.scale)):P{dot(rel,f),(y-heave(k))/a.scale,dot(rel,s)};
   };
   P u=local(q,old.y),v=local(q+step,shot.pos.y)-u;
   if(fabsf(u.x)>19+fabsf(v.x)||fabsf(u.z)>8+fabsf(v.z))return false;
   auto inside=[&](P v){
      // Only a round settled as a hit comes here. A swell may lift her while it
      // flies: what would pass under her waterline strikes her there.
      if(v.y<-2.2f||fabsf(v.x)>17.97f||v.y>top34(k,v.x))return false;
      return fabsf(v.z)<=beam54(k,v.x,max(v.y,.03f));
   };
   int slices=1+int(simd_length(v)*4);float t0=0;
   while(t0<=1.f&&!inside(u+v*t0))t0+=1.f/slices;
   if(t0>1.f&&!inside(u+v))return false;
   float lo=max(0.f,t0-1.f/slices);t0=min(1.f,t0);
   for(int z=0;z<8;z++){float t=.5f*(lo+t0);if(inside(u+v*t))t0=t;else lo=t;}
   ++hp[shot.from].hits;
   P at=u+t0*v;at.y=max(at.y,.03f);
   land(k,shot,at,old+t0*(shot.pos-old),true);
   return true;
 }
 // What a blow does to her. A ram's come through here too; only a ball goes
 // on into the ship and kills.
 void land(int k,const Ball &shot,P hit,P p,bool ball){
   auto &a=b[k];V f=a.f(),s=a.side();
   auto &target=hp[k];
   const float had=lost[k]?0.f:target.hull;const bool first=ball&&home111(shot);const float bite=(!ball?shot.bite:first?salvo111[shot.salvo].points:0)*goodBy(-good(k,GD_OAK));
   if(!lost[k]){const int left=points102(k);target.hull=max(last103(k,true)?100.f/stout101(k):0.f,target.hull-100.f*bite/stout101(k));chip115(k,left);waver102(k,true);}
   target.rig=max(0.f,target.rig-.23f);
   if(first){if(had>0&&target.hull<=0)deeds[shot.from].sunk++;downed119=shot.from;kill100(k,shot.from);}
   record56(1,k,0,p,shot.from);
   target.hit=.52f;
   target.hitSide=hit.z>0?1.f:-1.f;
   target.lastHit=hit;
   auto &damage=wreck[k];
   if(log)fprintf(stderr,"BREACHC %.5f %d %.4f %.4f %.4f\n",clock,k,target.lastHit.x,target.lastHit.y,target.lastHit.z);
   damage.strike(target.lastHit,target.hitSide,jamb54(k,target.lastHit));
   if(ball)transit54(k,shot,target.lastHit,target.hitSide);
   V off=s*target.hitSide;
   auto &blow=reaction[k];
   blow.hit(target.lastHit,shot.vel-lift(a.vel,0),a,p.xz+off*(.44f*a.scale));
   unsigned saved=dice;dice=cosmetic51;
   {
      for(int j=0;j<11;j++){
         V vel=off*(1.5f+random()*7.f)+f*signedRandom()*6.8f;
         // Splinters driven into the gun deck follow the impact rather
         // than joining the two torn planks ejected off the entry side.
         if(j>=7)vel-=off*(7.f+dot(vel,off));
         // Two torn planks clear the powder cloud. Keep the chip budget fixed.
         bool plank=j<2;
         if(plank)vel+=off*2.7f+f*(j?5.f:-5.f);
         float up=plank?10.f+random()*4.8f:random()*11.f+1.4f;
         float size=plank?.34f+random()*.20f:.085f+random()*.205f;
         fx(Chip,p,lift(vel+a.vel,j>=7?up*.35f:up),j>=7?.39f:2.55f,size*a.scale);
      }
      // A fan of long splinters. It opens out from the hole and stays
      // readable against the sea after the flash has gone.
      for(int j=0;j<18;j++){
         float q=random();
         V vel=off*(3.f+12.f*q)+f*signedRandom()*(9.f-4.f*q);
         fx(Wood,p,lift(vel+a.vel,2.f+10.f*random()),.7f+.9f*random(),a.scale*(.045f+.075f*random()));
      }
      for(int j=0;j<3;j++)
         fx(Chip,p,lift(off*(3.f+5.f*random())+f*signedRandom()*6.f+a.vel,7.f+7.f*random()),2.7f,a.scale*(.26f+.26f*random()));
      if(blow.force>.43f)spray51(lift(blow.contact,0),off,.35f+.72f*blow.force);
   }
   fx(Glow,p,lift(a.vel,0),.16f,1.5f*a.scale);
   cosmetic51=dice;dice=saved;
   burst(p,off,a.vel,true,ironSkin[k],a.scale);
   dust84(k,p,off,a.scale,ironSkin[k]);
   if(first)spark117(k);if(first&&!k)wound118();
   if(log&&ball)fprintf(stderr,"HIT %.4f %d %.3f %.3f\n",clock,shot.from,target.hull,target.rig);
 }
 // Fine vapour thrown up by small splashes and wet timber.
 static void vapour55(Particle& e,V wind,float dt){
    float age=e.age/e.span,spin=sinf(5.f*e.age+6.283185f*e.seed);
    V drift=wind*.22f+across(wind)*(.065f*spin);
    e.v.xz+=(drift-e.v.xz)*(1-expf(-dt*1.52f));
    e.v.y+=(.61f*(1.f-.7f*age)+.9f*spin-e.v.y)*(1-expf(-dt*1.45f));
 }
 void update(float dt,V wind,bool demo){
   notes56=0;
   if(dt<=0||solo105.called)return;      // 单挑打起来了：原版在这里等它打完，别的船一动不动
   // Both sides open with their guns still to be loaded.
   if(clock<=0)for(int k=0;k<n;k++)for(auto &c:portG[k])c.ready=reload(k);
   const float beat=dt*brisk112();hold114=max(0.f,hold114-dt);clock+=dt;war+=beat;kick=max(0.f,kick-dt);
   column111();minding111();aim97();beat111++;
   if(log&&!result&&beat111%18==1)for(int k=0;k<n;k++)if(!lost[k]&&!walled(k))     // 期望每拍几个 1/128 格、真走每秒几米
     fprintf(stderr,"WAY112 %.4f %d code=%u head=%d force=%d flow=%d,%d oars=%d men=%d/%d want=%d is=%.3f at=%.2f,%.2f\n",clock,k,code[k],128+int(lroundf(remainderf(b[k].yaw-windward112,2*pi)*128/pi)),air112.force,air112.flow,air112.rate,rig112(k).oars,men[k],need102[k],beat112(k,b[k].yaw),len(b[k].vel)*brisk112()*2.325f/span102,b[k].at.x*2.325f/span102,b[k].at.y*2.325f/span102);
   for(int k=0;k<n;k++){
     reaction[k].step(dt);
     auto &a=hp[k];a.hit=max(0.f,a.hit-dt);a.flash=max(0.f,a.flash-dt);
   }
   second120=dt;fireControl(beat,demo);hush120(dt);man104(dt,wind);
   for(int j=count-1;j>=0;--j){
     auto &s=balls[j];P old=s.pos;
     s.life+=beat;s.pos+=s.vel*beat;s.pos.y-=.5f*fall102()*beat*beat;s.vel.y-=fall102()*beat;
     bool hit=false;
     if(const int k=s.to;k>=0&&!result&&!sinking(k))hit=finned(k)?strikeFish(s,old,beat):walled(k)?strikeWall104(s,old):strike(k,s,old,beat);
     bool wet=s.pos.y<0&&s.vel.y<0;
     if(!hit&&wet){
       float sub=sat(old.y/max(.00001f,old.y-s.pos.y));
       P contact=old+sub*(s.pos-old);
       float stamp=clock-dt*(1-sub);
       float weight=(.76f+.085f*Chart::heft(gun57[s.from]))*b[s.from].scale;
       shots81[serial81++%rounds81]={{contact.x,stamp,contact.z,clock},{s.vel.x,s.vel.y,s.vel.z,weight}};
       if(log)fprintf(stderr,"ENTRY81 %.5f %d %.5f %.5f %.5f %.5f %.5f %.5f\n",clock,s.from,contact.x,contact.z,s.vel.x,s.vel.y,s.vel.z,weight);
       record56(3,foe[s.from],0,s.pos,s.from);if(log)fprintf(stderr,"WATER %.4f %d\n",clock,s.from);++hp[s.from].splashes;}
     if(hit||wet||s.life>3.f)balls[j]=balls[--count];
   }
   for(int i=live-1;i>=0;--i){
     auto &e=particles[i];e.age+=dt;
     if(e.age>=e.span){e=particles[--live];continue;}
     if(e.kind==Steam){
        vapour55(e,wind,dt);
     }else if(e.kind==SailScrap54){
        float phase=e.seed*31.4f+e.age*(5.f+e.seed*5.f);
        V slip=wind*.40f+across(wind)*(.11f*sinf(phase));
        e.v.xz+=(slip-e.v.xz)*(1-expf(-dt*1.75f));
        e.v.y+=(-2.35f-4.f*e.size+1.63f*cosf(phase)-e.v.y)*(1-expf(-dt*2.5f));
     }else if(e.kind==Flame){
        e.v.xz+=(wind*.41f-e.v.xz)*(1-expf(-dt*2.6f));
     }else if(e.kind==Ember){
        e.v.xz+=(wind*.15f-e.v.xz)*(1-expf(-dt*2.15f));
        e.v.y-=dt*8.3f;
     }else if(e.kind==Plank){
        e.v.xz*=expf(-1.2f*dt);e.v.y=0;e.pos.y=.19f+.16f*sinf(2.8f*clock+6.f*e.seed);
     }else if(e.kind==Wood||e.kind==Water||e.kind==Chip||e.kind==Gore)e.v.y-=dt*(e.kind==Water||e.kind==Gore?22.f:13.f);
     e.pos+=e.v*dt;
     if(e.kind==Chip&&e.pos.y<=0&&e.v.y<0&&e.seed>.55f){
        e.pos.y=.12f;e.kind=Plank;e.v*=.3f;e.age=0;e.span=3.f+e.seed*4.f;
        unsigned save=dice;dice=cosmetic51;
        if(e.seed>.77f)spray51(e.pos,nose(e.seed*20.f),.35f);
        cosmetic51=dice;dice=save;
     }
     if(e.pos.y<-.4f&&e.kind!=Steam)e=particles[--live];
   }
   after51(dt,wind);
   smoke84(dt,wind);
   if(!result)rounds102();
   for(int k=0;k<n;k++){
     if(lost[k])gone[k]+=dt;
     else if(!result&&hp[k].hull<=0){
        lost[k]=true;if(finned(k)){fish.die();if(log)fprintf(stderr,"SLAIN %.3f nips=%d torn=%d\n",clock,nips,torn);continue;}
        fell119(k,downed119,false);
        auto &w=wreck[k];w.resolveLoss();
        if(log)fprintf(stderr,"SECTION %d primary=%.5f secondary=%.5f peak=%.5f demand=%.5f hits=%d\n",k,w.tearX(0),w.tearX(1),w.peakX,w.peakLoad,w.blowCount);
        if(log)fprintf(stderr,"LOSS %.4f %d %s cuts=%d bias=%.4f,%.4f joints=%.4f,%.4f delay=%.3f\n",clock,k,w.lossName(),w.cuts,w.sideBias,w.longBias,w.sectionLoad[0],w.sectionLoad[1],w.cutDelay);
     }
   }
   if(!result){
     // It is over when a flagship is beaten or has run, or the two have drawn apart.
     result=lost[0]?2:lost[1]||(shore104.on&&lost[shore104.seat])?1:adrift102?3:0;
     if(result)requested=0,over119();
     if(result)parting111();if(result&&log)fprintf(stderr,"END %.4f %d %.3f %.3f %d %d %d %d %d\n",clock,result,hp[0].hull,hp[1].hull,hp[0].fired,hp[1].fired,hp[0].hits,hp[1].hits,peak);
   }else finish+=dt;
 }
};
// What a ship keeps of a fight once the guns are silent: holes, scorched and
// torn canvas, spars over the side, the state of hull and rig. Fire, embers
// and smoke stay behind.
struct Scars98 {
 bool any=false;
 Health hp;Casualty wreck;
 Q burn[6]{},fuse[3]{};bool drowned[3]{};float scorched[6]{};
 Fight::Powder54 blast;Loom55::Loss55 loss;
 int men=0;               // how many are left aboard; 0: her full complement
};
inline Scars98 scars98(const Fight &g,int k){
 Scars98 s;s.hp=g.hp[k];s.wreck=g.wreck[k];s.blast=g.blast54[k];s.loss=g.loss55[k];
 auto &h=s.hp;auto &w=s.wreck;
 h.hit=h.flash=h.hitSide=0;h.fired=h.hits=h.splashes=h.volleys=0;for(auto &x:h.firedAt)x=0;
 for(auto &side:w.cell)for(auto &c:side)c.heat=c.burn=c.wash=c.intake=0;
 w.flame=w.kick=w.rate=0;
 for(int i=0;i<6;i++){s.burn[i]=g.burn53[6*k+i];s.burn[i].y=s.burn[i].w=0;s.scorched[i]=g.scorch53[6*k+i];}
 // A sheet that had only smouldered is sound; burnt canvas does not catch again.
 for(int i=0;i<3;i++){s.fuse[i]=g.fuse54[3*k+i];s.fuse[i].y=0;if(s.fuse[i].x<1)s.fuse[i]=Q{};else s.drowned[i]=true;}
 if(s.blast.count)s.blast.age=99;else s.blast=Fight::Powder54{};
 s.any=h.hull<99.9f||h.rig<99.9f||w.used||w.broken||s.blast.count;
 return s;
}
// Into the next fight as she came out of the last.
inline void rejoin98(Fight &g,int k,const Scars98 &s){
 if(!s.any)return;
 int side=g.hp[k].side;g.hp[k]=s.hp;g.hp[k].side=side;
 g.wreck[k]=s.wreck;g.blast54[k]=s.blast;g.loss55[k]=s.loss;
 for(int i=0;i<6;i++){g.burn53[6*k+i]=s.burn[i];g.scorch53[6*k+i]=s.scorched[i];}
 for(int i=0;i<3;i++){g.fuse54[3*k+i]=s.fuse[i];g.drowned54[3*k+i]=s.drowned[i];}
}
}
