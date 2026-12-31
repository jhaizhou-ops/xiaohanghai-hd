#pragma once
#include <functional>
#include <vector>
// How a great shark swims, hunts and dies. The snout goes where it wills; the
// rest of the spine is drawn along the path it took, joint by joint, and the
// tail beat runs down it as a wave. Heights are above the sea where it swims.
// Lengths are the water grid's, see battle50.h.
#include <cmath>
#include <algorithm>
#include <simd/simd.h>
namespace Shark {
using V=simd_float2;using P=simd_float3;
constexpr int joints=25;
enum Mood {Prowl,Charge,Lunge,Hold,Dive,Shy,Dying,Breach,Leave};
// What sets one beast apart from another. The first line is the shark.
struct Breed {
 int id=0xcc;float span=54,thick=.082f;             // all four stand to the ship as in the picture the author chose
 float brisk=1,cruise=-2.7f,ring=66,every=1;       // how fast it goes about, how deep, how wide it circles, how often it comes
 float reach=20,time=.80f,lay=.42f,leap=9;         // the last rush: from where, how long, how steep the head lies, how high it throws itself
 float shake=.30f,hertz=1.2f,draw=3.6f,wide=.30f;  // at her side: how it worries her, how far it draws back, how open the jaws stay
 float hang=1.2f,floor=-12,bend=.80f,open=.05f;       // how deep the body hangs meanwhile, how deep it passes under her, how supple it is
 bool fluke=false,meek=false;                      // beats its tail up and down; does not strike first
 float girth()const{return thick*span;}
};
inline Breed breed(int id){
 Breed b;b.id=id;
 // The mouth: slow and heavy. It heaves up alongside, gapes, and closes on her side.
 if(id==0xca){b.span=84;b.thick=.126f;b.brisk=.80f;b.cruise=-6.2f;b.ring=84;b.every=1.15f;b.reach=30;b.time=1.35f;b.lay=.30f;b.leap=7;b.shake=.09f;b.hertz=.45f;b.draw=5.5f;b.wide=.22f;b.hang=4;b.floor=-19;b.bend=.40f;b.open=.10f;}
 // The great squid. The span is that of its head; for the arms see kraken.h.
 if(id==0xcb){b.span=40;b.thick=.29f;b.ring=66;b.every=1.2f;b.hang=3;}
 // The white whale: rams with its brow, and leaps for no reason at all.
 if(id==0xcd){b.span=66;b.thick=.088f;b.brisk=1.1f;b.cruise=-4.1f;b.ring=72;b.reach=25;b.time=.90f;b.lay=.10f;b.leap=2;b.shake=.04f;b.hertz=.35f;b.draw=12;b.wide=.12f;b.hang=1.4f;b.floor=-15;b.bend=.46f;b.open=.02f;b.fluke=b.meek=true;}
 return b;
}
struct Hinge {float s,y,raise,wide,band,gorge;};                 // where the jaws turn, how much the upper one lifts, how far they open, how soft the corner is
inline Hinge hinged(int id){
 if(id==0xca)return {.305f,-.060f,.66f,1.02f,.075f,.045f};
 if(id==0xcd)return {.232f,-.046f,0,.62f,.030f,.040f};
 return {.142f,-.030f,.38f,.66f,.035f,.040f};
}
// The ship it is after: where she lies, and the piece of her rail it means to have.
// `shoal` points away from the land, and is as long as that matters.
struct Prey {V at{},vel{},f{1,0},s{0,1};P rail{};V out{},shoal{};float half=5,deck=4,touch=23;std::function<P(float,float,float)> place;
 std::function<float(P,bool,P&)> into;};                     // how deep a point lies in her timbers, and the shortest way out
// A place on its hide or the point of a tooth, that is felt for against her side.
struct Feeler {float s,y,z;bool lower,upper,tooth;};

struct Swim {
 Breed w0{};float span=54,link=54.f/(joints-1);
 bool roused=false,leaving=false,away=false,clings=false;      // clings：咬着，船还没把它甩脱
 float gait=8,mean=8,tow=1;        // 它自己此刻游多快，照原版；船带着它走几成，松了口就慢慢没有
 float calm=0,frolic=11;       // a meek one: whether it has been struck, and how long it has not
 P q[joints]{},dir{1,0,0},vel{};
 float speed=9,phase=0,beat=.6f,amp=1,jaw=0,roll=0,turn=0,tilt=0;
 float age=0,wait=8,clock=0,hold=0,lastBite=-99,shy=0,pain=0,limp=0,level=0,sway=0;
 int mood=Prowl,sense=1,bites=0,hand=1;
 float eyes=0,flush=0;       // how far the eyes are rolled back; how its colour has risen, or gone
 float fan=0,curl=0,twist[joints]{};     // the back drawn in; its arms spread; its flukes bent by the water; how far each joint has rolled
 P head_{};
 V carry{};                 // its way over the ground while it comes on with its mouth open
 float lean=1;              // which flank it falls on
 V toward_{1,0},spring{};float burst=0,aloft=0,loose=0;bool fathom=false,down=false,ready=false;std::vector<simd_float4> wake;     // which way it falls when it dies; the way a leap is to take, and its climb
 float thrust=0;             // how far a shark has pushed its upper jaw out of its face: last of all before it shuts, and for as long as it holds
 float flukes=0;             // how far the tail is thrown up as it goes under
 // Eyelids: a blink now and then, a wince when it is hurt, half shut for good in the end.
 float lids()const{if(dead())return .55f*ease(1,5,age);float u=std::fmod(clock+1.3f*std::sin(.37f*clock),5.3f);return std::max(1.2f*ease(0,.12f,clock-winced)*(1-ease(.45f,.9f,clock-winced)),u<.28f?std::sin(u*11.2f):0.f);}
 float jet=0;                // how hard the squid is driving water out of itself
 float squeeze()const{if(w0.id==0xcb&&!dead()&&jet>.02f&&pain<.2f)return 1.7f*jet;if(dead())return 2.3f*ease(1.4f,6.f,age);return std::max(std::min(1.f,pain*2),mood==Lunge?ease(0,.4f,age)*(1-ease(.6f,1.6f,age)):0.f);}
 float winced=-9;            // when it last screwed up its eyes
 bool under=false;           // whether it leaves beneath her keel or turns away on its own side
 float along=0;              // station of the rail it goes for, in her own measure
 unsigned dice=0x71c3u;
 // What happened in this step, for whoever makes the noise and the spray.
 bool bit=false,breach=false,plunge=false,slap=false,fell=false;
 float tailWas=0;float turned=-9;bool gone=false;int throe=0;            // the last blow, and the blows of its tail after it
 float random(){dice=dice*1664525u+1013904223u;return (dice>>8)*(1.f/16777216.f);}
 static float ease(float a,float b,float x){x=std::clamp((x-a)/(b-a),0.f,1.f);return x*x*(3-2*x);}
 static P lift(V a,float y){return {a.x,y,a.y};}
 static V flat(P a){return {a.x,a.z};}
 static V across(V a){return {-a.y,a.x};}
 static V unit2(V a){return a/std::max(1e-4f,simd_length(a));}
 static P unit(P a){float l=simd_length(a);return l>1e-6f?a/l:P{1,0,0};}
 // Turn a unit vector toward another, by no more than `most`.
 static P swing(P a,P b,float most){
   float c=std::clamp(simd_dot(a,b),-1.f,1.f),w=std::acos(c);if(w<=most||w<1e-4f)return b;
   P side=b-a*c;float l=simd_length(side);side=l>1e-4f?side/l:unit(simd_cross(a,P{0,1,0}));
   return unit(a*std::cos(most)+side*std::sin(most));
 }
 // Heading and pitch are turned each for itself: the shortest way round to what
 // lies behind it would lead straight down.
 static P veer(P a,P b,float most){
   const float ta=std::asin(std::clamp(a.y,-1.f,1.f)),tb=std::asin(std::clamp(b.y,-1.f,1.f)),t=ta+std::clamp(tb-ta,-most,most);
   const V f=flat(a),g=flat(b);const float yaw=simd_length(g)<.02f||simd_length(f)<.02f?0.f:std::atan2(f.x*g.y-f.y*g.x,simd_dot(f,g)),turn=std::clamp(yaw,-most,most),c=std::cos(turn),s=std::sin(turn);
   const V h=simd_length(f)<.02f?unit2(g):unit2(V{f.x*c-f.y*s,f.x*s+f.y*c});return {h.x*std::cos(t),std::sin(t),h.y*std::cos(t)};
 }
 // The mouth turns a little toward whoever is looking on.
 V show(V in)const{return w0.id==0xca?unit2(in+V{0,-.62f}):in;}
 void go(int next){mood=next;age=0;}
 bool dead()const{return mood==Dying;}
 // Middle of the fish, which stands for it wherever ships are reckoned with.
 V mid()const{return flat(q[joints/2-2]);}
 V heading()const{V v=flat(q[4]-q[joints-9]);float l=simd_length(v);return l>.01f?v/l:V{1,0};}
 void place(V at,V f,int side,int id=0xcc){
   *this=Swim{};w0=breed(id);span=w0.span;link=span/(joints-1);roused=!w0.meek;if(roused)wait=2.5f;dir=lift(f,0);sense=side;V head=at+f*(.42f*span);
   for(int i=0;i<joints;i++)q[i]=lift(head-f*(link*i),-2.8f-1.4f*w0.hang);
   vel=lift(f*speed,0);if(id==0xcb){q[0].y=-12;dir=lift(simd_dot(across(f),V{1,0})*0+f,0);for(int i=1;i<joints;i++)q[i]=q[0]+unit(lift(-f,.24f))*(link*i);amp=0;}
 }
 // The original strikes out three beats in five and lies still for two.
 float stroke()const{float u=std::fmod(clock,2.2f)/2.2f;return ease(0,.12f,u)*(1-ease(.56f,.86f,u));}
 void step(float dt,const Prey &w,bool idle){
   bit=breach=plunge=slap=false;
   if(dead()&&!gone){gone=true;breach=true;}
   if(dead()&&throe<(w0.fluke?5:3)&&age>(w0.fluke?.75f:.55f)*throe+.5f){throe++;slap=true;}
   const bool wild=mood==Lunge||mood==Hold;auto near=[&](float &v,float g,float r){v+=(g-v)*(1-std::exp(-dt*r));};
   near(eyes,wild?1.f:0.f,wild?9.f:2.f);near(thrust,(mood==Lunge&&age>.62f*w0.time)||(mood==Hold&&clock-lastBite<1.75f)?1.f:0.f,wild?11.f:5.f);
   near(flush,dead()?-ease(1,6,age):pain>.15f?-.62f:wild?1.f:mood==Charge?.8f:.15f,pain>.15f?14.f:dead()?3.f:1.8f);
   int n=std::clamp(int(std::ceil(dt*120)),1,24);for(int i=0;i<n;i++)if(w0.id==0xcb){grasp(dt/n,w,idle);settle(dt/n);lay(dt/n);}else{tick(dt/n,w,idle);firm=wild?0:firm+(1-firm)*(1-std::exp(-dt/n*3));if(!wild)clear(dt/n,w);settle(dt/n);
   if(w0.id!=0xcb){stay*=std::exp(-dt*(wild?.8f:1.6f));ajar*=std::exp(-dt*(mood==Hold?.35f:5.f));if(mood==Hold&&clock-lastBite>.05f)jaw=std::max(jaw,std::min(ajar,1.08f));if(wild||(mood==Dive&&age<3))meet(w,dt);}}
 }
 // She is oak: whatever of it lies abreast of her is pressed aside, toward the
 // side its middle is on, or beneath her keel where that is nearer. What its
 // backbone will not give, the whole of it gives.
 float stoutness(float u)const{return w0.girth()*(1.05f-.85f*u)+(w0.id==0xcc?.15f*span*ease(.28f,.36f,u)*(1-ease(.48f,.58f,u)):w0.id==0xca?.05f*span*ease(.3f,.4f,u)*(1-ease(.7f,.9f,u)):0.f)+(w0.fluke?0.f:.11f*span*ease(.85f,.97f,u));}
 V press(const Prey &w,int j,float side,float spare)const{
   const float u=float(j)/(joints-1);const V d=flat(q[j])-w.at;const float near=1-ease(19,27,std::fabs(simd_dot(d,w.f)));if(near<=0)return {0,0};
   const float beat=span*amp*(.010f*std::fabs(1-3*u)+.100f*std::pow(u,2.1f));                       // how far its tail sweeps to either side
   const float in=w.half+w0.girth()*(1.f-.8f*u)+(w0.fluke?.14f*span*ease(.86f,.96f,u):beat)+spare-side*simd_dot(d,w.s),down=q[j].y+3.f+stoutness(u)+(w0.fluke?beat:0)+spare;
   if(in<=0||down<=0)return {0,0};
   return down<in&&q[j].y<1.f?V{0,-down*near}:V{side*in*near,0};
 }
 void clear(float h,const Prey &w){
   const float side=simd_dot(mid()-w.at,w.s)<0?-1.f:1.f,soft=(1-std::exp(-h*7))*firm*firm;
   for(int j=1;j<joints;j++){const V v=press(w,j,side,1.5f)*soft;q[j]+=lift(w.s*v.x,v.y);}
   for(int j=1;j<joints;j++)bind(j);
   V most{0,0};for(int j=0;j<joints;j++){const V v=press(w,j,side,0);if(std::fabs(v.x)>std::fabs(most.x))most.x=v.x;most.y=std::min(most.y,v.y);}
   const P off=lift(w.s*most.x,most.y)*((1-std::exp(-h*3.5f))*firm*firm);for(auto &p:q)p+=off;
 }
 // What its mouth meets, stops it: the lower jaw closes only until it touches
 // her, and the head is held off by whatever of it would stand in her timbers.
 // The points of the teeth may bite in by a hand's breadth.
 // Once held off it stays so, and eases only slowly: pulled in and thrust back by turns, it would tremble.
 std::vector<Feeler> feelers;P stay{0,0,0};float ajar=0,firm=1;      // firm: how fully she presses it aside, let in by degrees when it lets go
 void meet(const Prey &w,float h){
   if(!w.into||feelers.empty())return;
   const P was=stay;const float shut=jaw;
   touch(w);
   const float k=1-std::exp(-h*60);stay=was+(stay-was)*k;if(jaw>shut)ajar=jaw=shut+(jaw-shut)*k;
 }
 void touch(const Prey &w){
   const Hinge H=hinged(w0.id);
   for(int pass=0;pass<3;pass++){
     const Rack r=rack();const P lift_{0,level,0};float open=0;P off{0,0,0};float most=0;
     for(auto &f:feelers){P way;const float d=w.into(skin(r,f.s,f.y,f.z,f.lower,f.upper,f.tooth)-lift_,f.upper,way)-.12f;if(d<=0)continue;
       if(f.lower)open=std::max(open,d/std::max(2.f,(H.s-f.s)*span*H.wide));
       if((!f.lower||jaw>1.05f)&&d>most){most=d;off=way*d;}}
     if(open<=0&&most<=0)return;
     if(open>0)jaw=std::min(1.08f,jaw+open);
     stay+=off;
   }
 }
 static P drawn(simd_float4 v){return simd_make_float3(v);}
 // Whether there is room for a leap from here: clear of her all the way.
 // 从船头船尾来的，哪一舷都够得着：挑朝着镜头的那一舷（镜头在 -y 那边），扑咬不叫船挡住
 static int beside(V rel,const Prey &w){const float s=simd_dot(rel,w.s);return std::fabs(s)<14?(w.s.y<0?1:-1):s>0?1:-1;}
 bool room(V rel,V seaway)const{
   const V way=flat(dir)*21.f-seaway*.5f;float near=1e9f;for(float t=0;t<8.f;t+=.4f)near=std::min(near,simd_length(rel+way*t));
   return near>36;
 }
 // It makes ready to leap: from here on its brow leaves a wake for the rest to follow.
 void leap(V seaway){spring=flat(dir)*24.f+seaway*.5f;burst=33.f;aloft=0;fathom=true;down=false;vel=dir*speed;wake.clear();for(int j=joints-1;j>=0;j--)wake.push_back(simd_make_float4(q[j],0));}
 // The backbone laid along that wake, a joint to every link of it, and stiffened:
 // so great a back does not take every bend its brow has taken.
 void lay_(float stiff){
   P at[joints];at[0]=drawn(wake.back());int j=1;float gone_=0;size_t i=wake.size()-1;
   for(;i>0&&j<joints;i--){const P a=drawn(wake[i]),b=drawn(wake[i-1]);const float l=simd_length(b-a);while(j<joints&&gone_+l>=j*link){at[j]=a+(b-a)*((j*link-gone_)/std::max(1e-5f,l));j++;}gone_+=l;}
   for(;j<joints;j++)at[j]=at[j-1]+unit(at[j-1]-(j>1?at[j-2]:at[j-1]+dir))*link;
   if(i>400)wake.erase(wake.begin(),wake.begin()+200);
   P mid{0,0,0};for(auto &p:at)mid+=p/float(joints);const P axis=unit(at[0]-at[joints-1]);
   P want[joints];for(int k=0;k<joints;k++){P sum{0,0,0};float n=0;for(int m=std::max(0,k-3);m<=std::min(joints-1,k+3);m++){const float g=4-std::abs(m-k);sum+=at[m]*g;n+=g;}want[k]=sum/n+(mid+axis*((joints/2-k)*link)-sum/n)*(.42f*stiff);}
   const P first=q[0]+(want[0]-q[0])*std::min(1.f,.02f+stiff);q[0]=first;for(int k=1;k<joints;k++)q[k]=q[k-1]+unit(want[k]-want[k-1])*link;
 }
 // No joint turns further than its backbone lets it.
 void bind(int j){
   P d=unit(q[j]-q[j-1]),e=j>1?unit(q[j-1]-q[j-2]):-dir;
   float most=(w0.fluke?(j<7?.030f:.115f):j<5?.075f:.155f)*w0.bend;if(dead()&&w0.id==0xcc)most*=.32f;if(flukes>.02f)most*=1.f+.9f*flukes;if(loose>.01f)most*=1+1.5f*loose;if(w0.fluke&&mood==Dive)most*=1.f+.8f*(1-ease(3.6f,5.f,age));
   q[j]=q[j-1]+swing(e,d,most)*link;
 }
 void tick(float h,const Prey &w,bool idle){
   clock+=h;age+=h;pain=std::max(0.f,pain-h);head_=q[0];
   V nose=flat(q[0]),rel=nose-w.at;float far=std::max(.1f,simd_length(rel));V n=rel/far;
   tow+=((!roused||mood==Charge||mood==Lunge||mood==Hold?1.f:0.f)-tow)*(1-std::exp(-h*1.1f));V seaway=w.vel*tow;P want=dir;float pace=10,quick=1.0f,jawGoal=0,heave=0;bool gaping=false;amp+=(1.f-amp)*(1-std::exp(-h*1.5f));
   const float cruise=w0.cruise+.22f*std::sin(.7f*clock)-1.3f*ease(.80f,.97f,std::sin(.31f*clock+1.f));
   auto level_=[&](float y,float steep){return std::clamp((y-q[0].y)/9.f,-steep,steep);};
   // Way over the ground needed to move by `v` past a ship that is under way.
   const float shy_=simd_length(w.shoal);if(shy_>.3f&&mood==Prowl&&clock-turned>5){sense=-sense;turned=clock;}
   auto steer=[&](V v,float y,float steep){v=v*(1-.7f*shy_)+w.shoal*14.f;float l=simd_length(v);pace=l;V d=l>.01f?v/l:flat(dir);want=unit(lift(d,level_(y,steep)));};
   switch(mood){
   case Prowl:{
     // 惹起来的，照原版直着朝她去，不绕圈；贴上了就扑
     if(roused){
       steer(-n*gait,far<.45f*span+10?std::min(cruise,.75f*w0.floor):cruise,.35f);pace=std::max(gait,1.5f);quick=1.1f*w0.bend;
       // 离得够近就动身。船慢：绕到舷外，摆正了扑上来；船快，从它跟前掠过：正对着她那一舷，嘴又够得着，才扑得上
       const bool slow=simd_length(w.vel)<1.5f*mean;const float off=simd_length(mid()-w.at),s=simd_dot(rel,w.s);if(!slow)hand=s>0?1:-1;
       if(idle)age=0;                                      // 开战前的倒数不算
       if(!idle&&age>wait&&off<w.touch+22){
         const bool maw=w0.id==0xca;along=std::clamp(simd_dot(rel,w.f)*(slow?.35f:.8f),-8.f,8.f)+(slow?3.f*(random()-.5f):0);if(maw&&slow)along=along>-1.5f?3.6f:-6.6f;
         if(slow){go(Charge);hand=beside(rel,w);}
         else if(simd_length(nose-flat(w.rail))<w0.reach&&s*hand>6&&-simd_dot(flat(dir),w.out)>(w0.span>60?0.f:.35f)){go(Lunge);breach=true;vel=dir*speed;}}
       break;}
     float ring=58.f+4.f*std::sin(.23f*clock);
     V round=across(n)*float(sense)+n*std::clamp((ring-far)/15.f,-1.2f,1.2f);round/=std::max(.1f,simd_length(round));
     steer(round*(8.5f+5.f*stroke())+seaway*.92f,far<.45f*span+10?std::min(cruise,.75f*w0.floor):cruise,.35f);   // under her keel, never through it
     pace=std::clamp(pace*w0.brisk,7.f,22.f+simd_length(seaway));quick=.85f*w0.bend;
     {                                                   // it keeps her company, and leaps for joy
       calm+=h;if(leaving||calm>=132){leaving=true;go(Leave);break;}
       
       // It leaps alongside of her, the way she goes, on the side it is seen from: first round astern of her, then up abreast.
       if(age>frolic-9){
         const float way=simd_length(seaway)>1?(seaway.x<0?-1.f:1.f):(dir.x<0?-1.f:1.f);const bool wrong=rel.y>-26;
         const V spot=wrong?V{-78*way,-34}:V{-46*way,-50},to=spot-rel;const float d=simd_length(to),k=wrong?1.f:std::min(1.f,d/34);
         steer(unit2(unit2(to)*k+V{way*(1.02f-k),0})*std::min(17.f,8+.4f*d)+seaway*.95f,cruise,.35f);pace=std::clamp(pace,8.f,26.f+simd_length(seaway));quick=1.5f*w0.bend;
         ready=!wrong&&dir.x*way>.93f&&d<26;}
       if(age>frolic&&(ready||age>frolic+22)&&room(rel,seaway)){ready=false;frolic=30+14*random();go(Breach);leap(seaway);}
       break;
     }
     break;}
   case Charge:{
     // She turns while it comes: the side it is after is the one it is on.
     if(const float s=simd_dot(rel,w.s);s*hand<-14)hand=-hand;
     const float square_=-simd_dot(flat(dir),w.out);
     // Comes in square to her side: aims off by as much as it still has to go.
     V mark=flat(w.rail)+w.out*(square_<.35f&&simd_length(nose-flat(w.rail))<34?40.f:std::min(.62f*simd_length(nose-flat(w.rail)),4.67f*std::sqrt(span)))+seaway*.25f;      // 离得近却没摆正：先往舷外让开
     V go_=mark-nose;float gap=simd_length(nose-flat(w.rail));go_/=std::max(.1f,simd_length(go_));
     float rush=(17.f+8.f*(1-ease(16,46,gap)))*(.45f+.55f*w0.brisk);
     // The mouth comes on slowly, its head out of the sea and everything in it on show.
     const bool maw=w0.id==0xca&&gap<72;if(maw){rush*=.66f;gaping=true;}
     steer(go_*rush+(maw?across(go_)*(5.f*std::sin(1.35f*clock)):V{0,0})+seaway,maw?2.4f+1.3f*std::sin(.9f*clock):gap<24?-3.0f-w0.hang:cruise,.4f);quick=(maw?2.3f:1.55f)*w0.bend;amp=1.15f;
     // Its face is to her all the while, even where she bears down on it faster than it swims.
     if(maw){carry+=(go_*rush+seaway-carry)*(1-std::exp(-h*1.7f));want=unit(lift(unit2(go_+across(go_)*(.30f*std::sin(1.35f*clock))),want.y));}else carry=flat(dir)*speed;
     float square=-simd_dot(flat(dir),w.out);
     if(gap<w0.reach&&square>(w0.span>60?-.10f:.35f)&&simd_dot(rel,w.s)*hand>4){go(Lunge);breach=true;vel=dir*speed;}
     else if(simd_length(w.vel)>2.2f*mean&&gap>w0.reach+22)go(Prowl);                  // 她跑过去了，追不上
     else if(age>16/w0.brisk){go(Dive);}
     break;}
   case Lunge:{
     // Out of the water in one stroke and over the rail.
     const float time=w0.time;float left=std::max(.02f,time-age);
     P goal=w.rail+lift(w.out,0)*.3f+lift(seaway,0)*left;
     P need=(goal-q[0])/left;float up=std::max(0.f,1-age/time);
     need.y+=w0.leap*up*up;vel+=(need-vel)*(1-std::exp(-h*15));
     q[0]+=vel*h;P lay=unit(lift(show(-w.out),w0.lay));
     dir=swing(dir,unit(vel*(.3f+.7f*up)+lay*22.f*(1-up)),7.f*h);
     jaw+=(1.f-jaw)*(1-std::exp(-h*9));amp=1.3f;speed=simd_length(vel);
     if(age>=time){go(Hold);hold=0;bites=1+int(random()*3);lastBite=std::min(lastBite,clock-9);snap();}
     break;}
   case Hold:{
     // Hangs on her rail by its teeth and shakes. Every 2.2 s it bites again.
     hold+=h;float since=clock-lastBite,worry=ease(.12f,.45f,since)*(1-ease(1.35f,1.7f,since));
     float swing_=worry*w0.shake*std::sin(6.2832f*w0.hertz*since),nod=worry*.382f*w0.shake*std::sin(6.2832f*2*w0.hertz*since+.8f);
     float draw=ease(1.55f,1.95f,since)*(1-ease(2.04f,2.2f,since));
     V in=show(-w.out);V d=in*std::cos(swing_)+across(in)*std::sin(swing_);
     P goal=w.rail+lift(across(in)*(1.6f*swing_),.5f*nod)+lift(w.out,0)*(w0.draw*draw)+P{0,1.1f*draw,0};
     P was=q[0];q[0]+=(goal-q[0])*(1-std::exp(-h*22));vel=(q[0]-was)/h;
     dir=swing(dir,unit(lift(d,.38f*w0.lay+nod+w0.lay*draw)),5.f*h);
     roll+=(.55f*swing_-roll)*(1-std::exp(-h*9));
     jawGoal=draw>.02f||(w0.id==0xca&&since<.10f)?1.f:w0.wide;          // it is about her before it shuts
     jaw+=(jawGoal-jaw)*(1-std::exp(-h*(jawGoal<jaw?26:12)));
     amp=1.15f;speed=8;
     if(since>=2.2f&&!idle){if(--bites>0||clings)snap();else{go(Dive);vel=lift(seaway+w.out*4.5f,1.f);under=random()<.35f;}}
     else if(idle&&since>1.6f){go(Dive);vel=lift(seaway+w.out*4.5f,1.f);}
     break;}
   case Dive:{
     // Lets go, falls back and passes under her keel to the other side.
     const float slide=w0.fluke?2.6f:4.2f,fall=2.4f;if(age<=h)lean=simd_dot(across(-w.out),V{0,-1})>0?1.f:-1.f;
                   // a whale is head down before its tail has sunk
     if(w0.span>60&&age<slide){
       // Too long to turn over beside her: it lets go, slides back and settles.
       const float down=w0.fluke?std::clamp((-2.2f-w0.hang-q[0].y)*1.1f,-5.4f,1.5f):-5.4f;vel.y+=(down*ease(.2f,1.4f,age)-vel.y)*(1-std::exp(-h*2.2f));V side=seaway+w.out*9.f;vel.x+=(side.x-vel.x)*(1-std::exp(-h*1.6f));vel.z+=(side.y-vel.z)*(1-std::exp(-h*1.6f));
       float was=q[0].y;q[0]+=vel*h;if(was>0&&q[0].y<=0)plunge=true;under=false;sounding=w0.fluke;
       dir=swing(dir,unit(lift(-w.out,-.05f)),.5f*h);speed=8;jaw+=(.12f-jaw)*(1-std::exp(-h*2.5f));
       chain(h,true);return;
     }
     if(w0.span<60&&age<fall){
       // The shark lets go and drops where it hangs, over on its flank, all of it
       // at once: one fall, one splash, and it is only under water that it turns.
       vel.y+=(-(age<.12f?0.f:10.5f)-vel.y)*(1-std::exp(-h*2.6f));if(q[0].y<-4)vel.y*=std::exp(-h*1.2f);
       V side=seaway+w.out*(6.5f+3.f*ease(.5f,1.6f,age));vel.x+=(side.x-vel.x)*(1-std::exp(-h*2.4f));vel.z+=(side.y-vel.z)*(1-std::exp(-h*2.4f));
       const float was=q[0].y;q[0]+=vel*h;if(was>1&&q[0].y<=1)plunge=true;
       dir=swing(dir,unit(lift(unit2(-w.out-w.f*(.8f*lean)),-.12f)),.55f*h);roll+=(1.25f*lean*ease(0,.7f,age)*(1-ease(1.5f,fall,age))-roll)*(1-std::exp(-h*3.4f));
       speed=8;amp+=(.35f-amp)*(1-std::exp(-h*4));jaw+=(.10f-jaw)*(1-std::exp(-h*4.5f));chain(h,true);return;
     }
     if(q[0].y>-3.6f-w0.hang&&age<2.5f){
       vel.y-=17.f*h;V side=seaway+w.out*3.2f;vel.x+=(side.x-vel.x)*(1-std::exp(-h*2));vel.z+=(side.y-vel.z)*(1-std::exp(-h*2));
       float was=q[0].y;q[0]+=vel*h;if(was>0&&q[0].y<=0)plunge=true;
       dir=swing(dir,unit(lift(-w.out*.8f,-.16f)),.8f*h);speed=9;jaw+=(.12f-jaw)*(1-std::exp(-h*5));
       chain(h,true);return;
     }
     V away=under&&q[joints-1].y<-1.5f?(simd_dot(rel,w.out)>-20?-w.out:n):unit2(n*.9f+w.out*.3f-w.f*.35f);
     steer(away*(9.f+9.f*ease(0,2,age))+seaway*.9f,far<30+.3f*(span-31)||(w0.span<60&&age<fall+3)?w0.floor:-4.2f-w0.hang,w0.span>60?.34f:.42f);quick=1.5f*w0.bend;sound(age-slide);
     if(far>w0.ring-13&&age>1.5f){go(Prowl);wait=1.f+random();}
     break;}
   case Breach:{
     // First down, to gather way; then up. From the moment its brow is out nothing
     // moves it but its weight, and all of it goes through the air by the way the
     // brow went: no part of it can stop or be flung about by another.
     P brow=drawn(wake.back());const float was=brow.y;
     if(fathom){vel+=(lift(spring*.6f,-13.f)-vel)*(1-std::exp(-h*2.4f));if(brow.y<-15||age>2.4f)fathom=false;}
     else if(burst>0){vel+=(lift(spring,burst)-vel)*(1-std::exp(-h*3.2f));if(brow.y>0||age>5){burst=0;breach=true;}}
     else{aloft+=h;if(!down)vel.y-=26.f*h;else{const P swims=lift(unit2(flat(vel))*10.f+seaway*.5f,(-6.5f-brow.y)*.9f);vel+=(swims-vel)*(1-std::exp(-h*1.7f));}}
     brow+=vel*h;if(was>0&&brow.y<=0&&vel.y<0){down=plunge=true;}
     float high=-99,low=99;for(auto &v:wake){if(down&&v.y>-3.5f){v.w+=26.f*h;v.y-=v.w*h;}else{v.w*=std::exp(-h*4);v.y-=v.w*h;if(down)v.y+=(-5.5f-v.y)*(1-std::exp(-h*.8f));}}
     wake.push_back(simd_make_float4(brow,0));
     lay_(ease(0,1.2f,age));for(auto &p:q){high=std::max(high,p.y);low=std::min(low,p.y);}
     dir=unit(q[0]-q[1]);speed=std::min(24.f,simd_length(vel));loose=1;
     roll+=(2.0f*sense*ease(.05f,2.1f,aloft)-roll)*(1-std::exp(-h*7));amp+=((burst>0?1.f:.06f)-amp)*(1-std::exp(-h*4));
     if(down&&high<-1.5f&&high-low<3.5f){speed=10;go(Prowl);wake.clear();if(!roused)age=0;}
     chain(h,true);return;}
   case Leave:{
     // It has had enough of them: a last blow, flukes up, and gone.
     steer(n*(11.f+5.f*ease(1,5,age))+seaway*.4f,age<4?cruise+.5f:-16.f,age<4?.3f:.8f);quick=.9f;sounding=true;sound(age-3.f);
     if(age>13)away=true;
     break;}
   case Shy:{
     steer((flat(dir)*15.f+n*7.f+across(flat(dir))*(9.f*sway))*w0.brisk+seaway*.5f,-7.2f-w0.hang,.8f);quick=1.7f*w0.bend;amp=1.35f;
     if(age>2.3f){go(Prowl);wait=1.f+random();if(random()<.5f)sense=-sense;}
     break;}
   case Dying:{
     // One last arch, over on its back, then it settles, turning slowly.
     limp=ease(.3f,3.2f,age);amp=(1-.93f*limp)*1.3f;jaw+=(.42f-jaw)*(1-std::exp(-h));
     if(w0.id==0xca){
       if(age<=h)toward_=unit2(flat(dir)+V{dir.x>0?.9f:-.9f,-1.1f});
       // It rears out of the sea with everything open, stands a moment, and falls like a wall.
       const float rear=ease(0,1.5f,age)*(1-ease(2.0f,3.1f,age));jaw+=((age<2.4f?1.0f:.45f)-jaw)*(1-std::exp(-h*4));amp=(1-.93f*limp)*.9f;
       const V look=toward_;                       // toward whoever is looking on
       want=unit(lift(look,.95f*rear-.10f*limp));dir=swing(dir,want,1.35f*h);speed+=(1.f-speed)*(1-std::exp(-h*1.2f));
       const float high=age<2.0f?-1.f+12.5f*ease(0,1.6f,age):age<3.2f?11.5f-13.f*ease(2.0f,3.1f,age):-1.5f-.35f*(age-3.2f)-.13f*(age-3.2f)*(age-3.2f);
       if(q[0].y>1.5f&&high<1.5f&&age>2&&!fell){fell=true;plunge=true;}
       q[0]+=dir*speed*h;q[0].y+=(high-q[0].y)*(1-std::exp(-h*4.5f));const float over=2.7f*ease(2.1f,5.5f,age)*sense+.08f*std::sin(.8f*age);roll+=(over-roll)*(1-std::exp(-h*3));
       chain(h,false);return;}
     if(w0.fluke){
       // The flurry: round in a tight ring as fast as it can go, beating the sea and
       // blowing blood; then its strength is gone and it rolls out on its side, one arm to the sky.
       if(age<=h)toward_=unit2(flat(dir));
       limp=ease(3.6f,6.4f,age);amp=1.55f*(1-limp)*ease(0,.5f,age)+.05f;jaw+=(.10f+.55f*ease(3.8f,6.5f,age)-jaw)*(1-std::exp(-h*1.6f));
       const float mad=ease(0,.6f,age)*(1-ease(3.0f,5.2f,age)),lies=age<3.6f?-2.2f+1.5f*std::sin(2.6f*age):age<11?-1.6f+.35f*std::sin(.9f*age):-1.6f-.30f*(age-11)-.16f*(age-11)*(age-11);
       speed+=(1.2f+14.f*mad-speed)*(1-std::exp(-h*1.6f));
       want=unit(lift(flat(dir)+across(flat(dir))*(1.2f*mad*sense),std::clamp((lies-q[0].y)/9.f,-.5f,.5f)));dir=swing(dir,want,(.10f+.75f*mad)*h);
       q[0]+=dir*speed*h;q[0].y+=(std::max(lies,-60.f)-q[0].y)*(1-std::exp(-h*1.2f));
       const float over=(1.52f*ease(3.4f,6.6f,age)+.30f*mad*std::sin(3.1f*age))*sense+.05f*std::sin(.8f*age);roll+=(over-roll)*(1-std::exp(-h*3));
       chain(h,false);return;}
     float rest=age<1.5f?2.6f*std::sin(2.1f*age):age<6?-1.5f:-1.5f-.42f*(age-6)*(age-6)*.5f-.5f*(age-6);
     heave=std::max(rest,-60.f);speed+=(1.2f-speed)*(1-std::exp(-h*.8f));
     want=unit(lift(flat(dir)+across(flat(dir))*(1.1f*(1-limp)*std::sin(5.2f*age)),std::clamp((heave-q[0].y)/7.f,-.75f,.7f)));
     dir=swing(dir,want,(.9f+2.4f*(1-limp))*h);q[0]+=dir*speed*h;q[0].y+=(heave-q[0].y)*(1-std::exp(-h*(age<1.5f?3.5f:.9f)));
     float over=3.02f*ease(.4f,3.6f,age)*sense+.10f*std::sin(.9f*age);roll+=(over-roll)*(1-std::exp(-h*4));
     chain(h,false);return;}
   }
   if(mood==Lunge||mood==Hold||(mood==Dive&&age==0)){chain(h,true);return;}
   if(mood!=Charge||true){
     if(sounding&&simd_length(want_)>.5f){want=want_;pace=11;quick=.62f;}
     P was=dir;dir=veer(dir,want,quick*h);
     float bend=(dir.z*was.x-dir.x*was.z)/h;               // positive to starboard
     turn+=(bend-turn)*(1-std::exp(-h*3));
     speed+=(pace-speed)*(1-std::exp(-h*1.7f));
     q[0]+=(gaping?lift(carry,dir.y*speed):dir*speed)*h;q[0].y=std::min(q[0].y,gaping?3.f:-1.9f-.6f*w0.hang);
     roll+=(std::clamp(.42f*turn,-.5f,.5f)-roll)*(1-std::exp(-h*2.6f*(1-.65f*loose)));
     jawGoal=gaping?.92f+.08f*std::sin(1.3f*clock):mood==Charge?.05f+w0.open:.03f;if(pain>0&&w0.id!=0xcd)jawGoal=std::max(jawGoal,1.1f*pain);jaw+=(jawGoal-jaw)*(1-std::exp(-h*3));
   }
   chain(h,false);
 }
 // A whale sounds: head straight down, the back an arch, and the flukes stand
 // clear of the sea, hang there streaming, and slide under.
 bool sounding=false;P want_{};
 void sound(float t){if(!w0.fluke||!sounding)return;if(t>6.2f){sounding=false;return;}if(t<0)return;want_=unit(lift(flat(dir),-1.25f*ease(0,1.3f,t)*(1-ease(4.6f,6.2f,t))));}
 void snap(){bit=true;lastBite=clock;jaw=std::max(jaw,.75f);}
 void chain(float h,bool out){
   if(w0.fluke){
     // A roll runs down it from the head: the flukes come round last.
     twist[0]=roll;for(int j=1;j<joints;j++)twist[j]+=(twist[j-1]-twist[j])*(1-std::exp(-h*26));
     fan+=((mood==Breach?ease(0,.7f,aloft)-.6f*ease(1.5f,2.6f,aloft):dead()?.35f+.55f*limp:.16f+.16f*std::sin(.9f*clock)+.5f*std::min(1.f,std::fabs(turn)))-fan)*(1-std::exp(-h*3));
     const float rise=q[joints-1].y,rate=(rise-tailWas)/h;tailWas=rise;curl+=(std::clamp(-.055f*rate-.35f*std::cos(phase-3.9f)*std::min(1.f,amp),-.8f,.8f)-curl)*(1-std::exp(-h*6));
   }
   // Tail beats: about one body length to a beat, faster when it strains.
   float goal=mood==Hold?1.5f*std::pow(54/span,1.5f):std::clamp(speed/(.80f*span),.22f,1.25f);if(dead())goal=(w0.fluke?.75f:.5f)*(1-limp)+(w0.fluke?.03f:.1f);
   beat+=(goal-beat)*(1-std::exp(-h*2.5f));phase+=6.2832f*beat*h;
   flukes+=((sounding&&dir.y<-.25f&&q[joints-1].y>-13?1.f:0.f)-flukes)*(1-std::exp(-h*(sounding?1.6f:.9f)));if(!sounding)want_=P{0,0,0};
   if(mood==Breach)return;
   loose*=std::exp(-h*.8f);
   // Going astern it moves as one: a backbone is drawn along, it cannot be pushed.
   if(const float astern=simd_dot(q[0]-head_,dir);astern<0)for(int j=1;j<joints;j++)q[j]+=dir*astern;
   for(int j=1;j<joints;j++){
     // Whatever hangs in the air falls back into the water.
     const bool held=mood==Hold||mood==Lunge;
     const bool drops=mood==Dive&&w0.span<60;                // the whole of it goes down together
     float sink=drops?1.f:held?1.7f*ease(0,.22f,float(j)/joints):w0.fluke&&mood==Dive&&age<5?ease(.0f,.5f,float(j)/joints)*1.3f:out?ease(.06f,.5f,float(j)/joints):.35f,rest=drops?std::min(-2.5f-w0.hang,std::max(-9.f,q[0].y-1.5f)-3.f*ease(.2f,1.6f,age)):held?-.9f-w0.hang-.4f*std::sin(3.1f*j/joints)+(w0.span<60?1.1f+.5f*std::sin(phase*.5f):0.f)*ease(.5f,.9f,float(j)/joints):-2.5f-w0.hang;
     // A long stiff back cannot drop from her rail to its depth within a fathom: it slopes. And whatever sinks below its head floats up again.
     // At her side only head and shoulders are out: nothing so heavy hangs in the air by its teeth.
     if((w0.span>60||held)&&!dead()&&mood!=Breach){const float line=q[0].y+(rest-q[0].y)*ease(0,held?.40f:.8f,float(j)/joints);if(q[0].y>rest)rest=line;const float low=std::min(rest,q[0].y);if(!held&&q[j].y<low)q[j].y+=(low-q[j].y)*(1-std::exp(-h*1.6f));}
     if(held&&q[j].y<rest)q[j].y+=(rest-q[j].y)*(1-std::exp(-h*4.5f));
     if(q[j].y>rest)q[j].y+=(rest-q[j].y)*(1-std::exp(-h*3.6f*sink))*(1-flukes);
     if(flukes>.02f)q[j].y+=flukes*7.5f*h*ease(.42f,.9f,float(j)/joints)*(q[j].y<13.f?1.f:0.f);
     if(dead()){float hang=q[0].y-.9f*std::sin(3.1f*j/joints)*(1-limp);q[j].y+=(hang-q[j].y)*(1-std::exp(-h*(w0.fluke?2.6f:1.1f)));}
     bind(j);
   }
 }
 // A ball went home.
 void hurt(P from,float worth){
   if(!roused){roused=true;leaving=false;wait=2.5f;if(mood==Leave)go(Prowl);}
   if(clock-winced>3)winced=clock;pain=.6f;sway=random()<.5f?-1.f:1.f;amp=span>60?std::max(amp,1.35f):1.9f;roll+=sway*(span>60?.10f:.35f);
   if(w0.id==0xcb&&mood!=Prowl&&mood!=Charge&&mood!=Dying){if(mood==Hold&&++grips>5)go(Dive);return;}
   if(mood==Hold){bites=0;go(Dive);vel=P{0,2,0};}
   else if((mood==Prowl||mood==Charge)&&clock-shy>(w0.span>60?24.f:11.f)&&!(w0.id==0xca&&mood==Charge)){shy=clock;go(Shy);}
 }
 void die(){if(dead())return;go(Dying);amp=1.8f;breach=true;}
#include "kraken.h"
 // Weight: what is behind comes after what is before, the later the nearer the
 // tail. q is where the backbone would be; this is where so much flesh has got to.
 P flesh[joints]{},lag1[joints]{},lag2[joints]{};bool still=true;
 float stroke_=1,heel=0;                             // its beat and its roll as they are seen: neither starts at once
 static P toward(P a,P b,float k){return swing(a,b,std::acos(std::clamp(simd_dot(a,b),-1.f,1.f))*k);}
 void settle(float h){
   stroke_+=(amp-stroke_)*(1-std::exp(-h*6));heel+=(roll-heel)*(1-std::exp(-h*12));
   flesh[0]=q[0];
   for(int j=1;j<joints;j++){const P d=unit(q[j]-q[j-1]);if(still||w0.id==0xcb){lag1[j]=lag2[j]=d;flesh[j]=q[j];continue;}
     const float k=1-std::exp(-h/((.020f+.085f*float(j)/joints)*std::sqrt(span/54)));
     lag1[j]=toward(lag1[j],d,k);lag2[j]=toward(lag2[j],lag1[j],k);
     if(j>1)lag2[j]=swing(lag2[j-1],lag2[j],.34f);                                            // flesh does not fold on itself
     flesh[j]=flesh[j-1]+lag2[j]*link;}
   frame(h);still=false;
 }
 // Which way is its left. Worked out joint by joint from its neighbour, for a
 // back that stands on end has no left of its own to be read off the sky.
 P port[joints]{};
 P run_(int j)const{return unit(flesh[std::max(0,j-1)]-flesh[std::min(joints-1,j+1)]);}
 // Turned about t toward `to`, by no more than its rate allows: whatever happens, it never jumps.
 static P turned_(P s,P t,P to,float k,float most){s=unit(s-t*simd_dot(s,t));const P y=simd_cross(s,t);const float a=std::atan2(simd_dot(to,y),simd_dot(to,s));const float b=std::clamp(a*k,-most,most);return s*std::cos(b)+y*std::sin(b);}
 void frame(float h){
   for(int j=0;j<joints;j++){
     const P t=run_(j),flat_=simd_cross(t,P{0,1,0});if(still){port[j]=unit(flat_);continue;}
     const float lies=simd_length(flat_);port[j]=turned_(port[j],t,unit(flat_),(1-std::exp(-h*5))*lies*lies,2.4f*h);
     if(j)port[j]=turned_(port[j],t,port[j-1],1-std::exp(-h*14),6*h);
   }
 }
 // Joint j as it is drawn, with the beat of the tail in it.
 P bone(int j)const{
   float u=float(j)/(joints-1);P t=unit(flesh[std::max(0,j-1)]-flesh[std::min(joints-1,j+1)]);
   P side=w0.id==0xcb||still?unit(simd_cross(t,P{0,1,0})):port[j];
   float wide=w0.id==0xcb?0:span*stroke_*(.010f*(1-3*u)+.100f*std::pow(u,2.1f));
   if(w0.fluke)side=simd_cross(side,t)*.8f;                 // a whale beats up and down
   return flesh[j]+side*(wide*std::sin(phase-(w0.fluke?3.9f:5.4f)*u))+stay*(1-ease(.25f,.8f,u))+P{0,level,0};
 }
 P up(int j)const{
   float u=float(j)/(joints-1);P t=unit(flesh[std::max(0,j-1)]-flesh[std::min(joints-1,j+1)]);
   P side=w0.id==0xcb||still?unit(simd_cross(t,P{0,1,0})):port[j],y=simd_cross(side,t);
   float lag=w0.fluke?twist[j]:heel*(dead()?ease(0,1,std::min(1.f,.5f+limp-.4f*u)):1.f-.35f*u);
   return y*std::cos(lag)+side*std::sin(lag);
 }
 // A point of either lip as it hangs: how far along, and how far out to one side.
 P lip(float s,float side,bool upper,float hs,float hy,float raise,float open)const{
   const float a=jaw*open*(upper?-raise:1.f),x=s-hs,c=std::cos(a),d=std::sin(a);const P root=spine(hs),t=unit(spine(hs+.05f)-spine(std::max(0.f,hs-.05f))),u=up(int(hs*(joints-1))),z=simd_cross(u,t);
   return root+(t*(c*x)+u*(hy+d*x)+z*side)*span;
 }
 // A point of its skin or of a tooth, where it is drawn: the reckoning of
 // beastPoint in beast.metal.inc, for whoever must know what it touches.
 struct Rack {P at[joints],up[joints];};
 Rack rack()const{Rack r;for(int j=0;j<joints;j++){r.at[j]=bone(j);r.up[j]=up(j);}return r;}
 P skin(const Rack &r,float s,float y,float z,bool lower,bool upper,bool tooth,float gum=0)const{
   const Hinge H=hinged(w0.id);const float nape=std::clamp((y-H.y-.024f)/.060f,0.f,1.f),t=std::clamp((s-H.s+1.057f*H.band)/(3.286f*H.band*(1+1.1f*nape)),0.f,1.f),w=1-t*t*(3-2*t);float k=std::clamp((tooth?.571f*H.band:y-H.y+.571f*H.band)/H.band,0.f,1.f);k=k*k*(3-2*k);
   const float n=std::clamp((s-H.s)/(1.4f*H.band)+1,0.f,1.f),corner=n*n*(3-2*n),cheek=1-(1+H.raise)*k,a=jaw*H.wide*w*(lower?1+(cheek-1)*corner:upper?-H.raise+(cheek+H.raise)*corner:cheek),c=std::cos(a),d=std::sin(a),dx=s-H.s,dy=y-H.y;const float under=std::clamp((H.y-y)/.030f,0.f,1.f),throat=tooth?0.f:jaw*H.wide*H.gorge*under*under*(3-2*under)*std::exp(-std::pow((s-H.s-.35f*H.band)/(1.75f*H.band),2.f));
   s=H.s+c*dx-d*dy;y=H.y+d*dx+c*dy-throat;
   if(w0.id==0xcc&&tooth){const float shut=1-ease(.04f,.24f,jaw);y+=(lower?-.0065f:.0055f)*shut;if(lower)z*=1-.08f*shut;}        // shut, the gums cover half of every tooth and the lower ones lie within the upper
   if(w0.id==0xcc&&upper&&(tooth||gum>0)){const float out=thrust*w*(tooth?1.f:gum);y-=.0105f*out;s-=.0050f*out;}         // a shark thrusts its upper jaw out of its face to bite
   const float x=std::clamp(s,0.f,1.f)*(joints-1);const int j=std::min(joints-2,int(x));const float f=x-j,f2=f*f,f3=f2*f;const P p1=r.at[j],p2=r.at[j+1],p0=j?r.at[j-1]:2*p1-p2,p3=j<joints-2?r.at[j+2]:2*p2-p1,m1=.5f*(p2-p0),m2=.5f*(p3-p1);
   const P at=(2*f3-3*f2+1)*p1+(f3-2*f2+f)*m1+(3*f2-2*f3)*p2+(f3-f2)*m2,T=unit((6*f2-6*f)*p1+(3*f2-4*f+1)*m1+(6*f-6*f2)*p2+(3*f2-2*f)*m2);P U=r.up[j]+(r.up[j+1]-r.up[j])*f;U=unit(U-T*simd_dot(U,T));
   return at+span*(T*(s-std::clamp(s,0.f,1.f))+U*y+simd_cross(U,T)*z);
 }
 // Point `u` of the way from snout to tail.
 P spine(float u)const{float x=std::clamp(u,0.f,1.f)*(joints-1);int j=std::min(joints-2,int(x));P a=bone(j),b=bone(j+1);return a+(b-a)*(x-j);}
};
}
