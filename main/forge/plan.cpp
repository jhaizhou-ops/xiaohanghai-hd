#include "plan.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <cmath>
namespace forge {
template<class T> static void clip(T &v,T a,T b){if(!(v>=a))v=a;if(v>b)v=b;}
void tidy(Plan &p){
  auto &h=p.hull;clip(h.length,14.f,66.f);const float L=h.length;
  for(int i=0;i<RIBS;i++){const bool end=i==0||i==RIBS-1;clip(h.half[i],end?.10f:L*.045f,L*(end?.17f:.215f));clip(h.top[i],L*.022f,L*.30f);}
  for(int k=0;k<3;k++)for(int i=1;i<RIBS;i++){                    // 相邻两道肋骨不能差太多，船板才弯得过去
    const float w=L*(i==RIBS-1||i==1?.17f:.065f),t=L*(i==RIBS-1||i==1?.085f:.055f);if(h.half[i]-h.half[i-1]>w)h.half[i]=h.half[i-1]+w;if(h.half[i-1]-h.half[i]>w)h.half[i-1]=h.half[i]+w;
    if(h.top[i]-h.top[i-1]>t)h.top[i]=h.top[i-1]+t;if(h.top[i-1]-h.top[i]>t)h.top[i-1]=h.top[i]+t;}
  clip(h.depth,L*.035f,L*.16f);clip(h.bow,0.f,L*.30f);clip(h.stern,0.f,L*.18f);clip(h.full,0.f,1.f);clip(h.tumble,0.f,.55f);
  if(p.masts.size()>6)p.masts.resize(6);std::sort(p.masts.begin(),p.masts.end(),[](auto&a,auto&b){return a.t<b.t;});
  for(size_t i=0;i<p.masts.size();i++){auto &m=p.masts[i];clip(m.t,.05f,.93f);if(i&&m.t<p.masts[i-1].t+.085f)m.t=std::min(.93f,p.masts[i-1].t+.085f);clip(m.height,L*.22f,L*1.02f);clip(m.rake,-14.f,14.f);clip(m.wide,.45f,1.6f);clip(m.rig,0,4);clip(m.tiers,1,4);clip(m.taper,.40f,1.25f);clip(m.bare,0,15);}
  if(p.cabins.size()>5)p.cabins.resize(5);
  for(auto &c:p.cabins){clip(c.t0,0.f,.94f);clip(c.t1,c.t0+.06f,1.f);clip(c.rise,1.5f,3.4f);clip(c.wide,.35f,1.f);clip(c.lean,-.35f,.35f);clip(c.reach,0.f,L*.10f);clip(c.levels,1,5);clip(c.roof,0,2);clip(c.windows,0,2);}
  if(p.ports.size()>90)p.ports.resize(90);for(auto &q:p.ports){clip(q.face,0,2);clip(q.t,q.face?-1.f:.04f,q.face?1.f:.95f);clip(q.v,.10f,.94f);clip(q.size,0,2);}
  clip(p.sprit.length,0.f,L*.42f);clip(p.sprit.angle,2.f,48.f);clip(p.sprit.jibs,0,3);clip(p.sprit.bare,0,7);clip(p.oars.banks,0,2);clip(p.oars.pairs,4,30);clip(p.oars.t0,.10f,.6f);clip(p.oars.t1,p.oars.t0+.15f,.88f);
  if(p.clay.size()>12)p.clay.resize(12);for(auto &c:p.clay){if(c.at.size()>24)c.at.resize(24);clip(c.pattern,0,3);clip(c.relief,0.f,1.f);clip(c.blend,.05f,1.f);for(auto &l:c.at){clip(l.r,.08f,L*.07f);clip(l.x,-L*.75f,L*.75f);clip(l.y,-h.depth,L*.6f);clip(l.z,-L*.3f,L*.3f);if(c.mirror)l.z=std::fabs(l.z);}}
  clip(p.look.gilt,0.f,1.f);clip(p.look.stripes,0,16);clip(p.look.rag,0.f,1.f);
  clip(p.hull.twin.kind,0,2);clip(p.hull.twin.gap,.6f,2.2f);clip(p.hull.twin.size,.6f,1.6f);clip(p.wheel.kind,0,2);clip(p.wheel.t,.18f,.80f);clip(p.wheel.size,L*.045f,L*.15f);
  if(p.stacks.size()>4)p.stacks.resize(4);for(auto &c:p.stacks){clip(c.t,.08f,.92f);clip(c.height,L*.06f,L*.42f);clip(c.wide,L*.007f,L*.035f);clip(c.rake,-20.f,25.f);}
  if(p.wings.size()>4)p.wings.resize(4);for(auto &c:p.wings){clip(c.kind,0,1);clip(c.t,.08f,.90f);clip(c.v,.05f,1.f);clip(c.span,L*.06f,L*.62f);clip(c.sweep,0.f,1.f);}
  if(p.flares.size()>12)p.flares.resize(12);for(auto &f:p.flares){clip(f.kind,0,4);clip(f.size,.3f,3.f);clip(f.x,-L*.8f,L*.8f);clip(f.y,-1.f,L*1.1f);clip(f.z,-L*.4f,L*.4f);const float l=std::sqrt(f.dx*f.dx+f.dy*f.dy+f.dz*f.dz);if(!(l>.01f))f.dx=0,f.dy=1,f.dz=0;else f.dx/=l,f.dy/=l,f.dz/=l;}
  auto &a=p.art;clip(a.mode,0,2);if(a.marks.size()>ART_MARKS)a.marks.resize(ART_MARKS);size_t dots=0;for(auto &m:a.marks){clip(m.kind,0,3);clip(m.wide,.004f,1.4f);if(m.at.size()>160)m.at.resize(160);if(dots+m.at.size()>ART_DOTS)m.at.resize(ART_DOTS-dots);dots+=m.at.size();for(auto &q:m.at)clip(q.first,-.1f,1.1f),clip(q.second,-.1f,1.1f);if(m.word.size()>36)m.word.resize(36);}
  a.marks.erase(std::remove_if(a.marks.begin(),a.marks.end(),[](auto &m){return m.at.empty();}),a.marks.end());
}
bool roomy(const Art &a,const std::vector<Stroke> &v){size_t dots=0;for(auto &m:a.marks)dots+=m.at.size();for(auto &m:v)dots+=m.at.size();return a.marks.size()+v.size()<=ART_MARKS&&dots<=ART_DOTS;}
static Mat mat(int k){return Mat(std::clamp(k,0,MATS-1));}
std::string write(const Plan &p){
  std::ostringstream o;o.precision(6);auto &h=p.hull;o<<"ship "<<VERSION<<"\nname "<<p.name<<"\nlength "<<h.length<<"\nhalf";for(float f:h.half)o<<' '<<f;o<<"\ntop";for(float f:h.top)o<<' '<<f;
  o<<"\nform "<<h.depth<<' '<<h.bow<<' '<<h.stern<<' '<<h.full<<' '<<h.tumble<<"\nsprit "<<p.sprit.length<<' '<<p.sprit.angle<<' '<<p.sprit.jibs;if(p.sprit.bare)o<<' '<<p.sprit.bare;o<<"\noars "<<p.oars.banks<<' '<<p.oars.pairs<<' '<<p.oars.t0<<' '<<p.oars.t1<<"\nsails "<<p.sails;
  auto &k=p.look;o<<"\nlook "<<k.hull<<' '<<k.wale<<' '<<k.band<<' '<<k.rail<<' '<<k.deck<<' '<<k.spar<<' '<<k.sail<<' '<<k.stripe<<' '<<k.stripes<<' '<<k.flag<<' '<<k.gilt<<' '<<k.plate<<'\n';
  o<<"more "<<k.bottom<<' '<<k.gun<<' '<<k.lamp<<' '<<k.oar;for(uint32_t c:k.ink)o<<' '<<c;o<<'\n';
  for(auto &m:p.masts){o<<"mast "<<m.t<<' '<<m.height<<' '<<m.rake<<' '<<m.wide<<' '<<m.rig<<' '<<m.tiers<<' '<<m.taper;if(m.bare)o<<' '<<m.bare;o<<'\n';}      // 每面都画的不多写一个字：从前捏的船，写出来还是原来那几行
  for(auto &c:p.cabins)o<<"cabin "<<c.t0<<' '<<c.t1<<' '<<c.rise<<' '<<c.wide<<' '<<c.lean<<' '<<c.reach<<' '<<c.levels<<' '<<c.roof<<' '<<c.windows<<' '<<c.mat<<' '<<c.trim<<' '<<c.ink<<' '<<c.ink2<<'\n';
  for(auto &q:p.ports)o<<"port "<<q.face<<' '<<q.t<<' '<<q.v<<' '<<q.size<<'\n';
  for(auto &c:p.clay){o<<"clay "<<c.pattern<<' '<<c.relief<<' '<<c.mat<<' '<<c.mirror<<' '<<c.blend<<' '<<c.at.size();for(auto &l:c.at)o<<' '<<l.x<<' '<<l.y<<' '<<l.z<<' '<<l.r;o<<' '<<c.ink<<'\n';}
  o<<"twin "<<p.hull.twin.kind<<' '<<p.hull.twin.gap<<' '<<p.hull.twin.size<<"\nwheel "<<p.wheel.kind<<' '<<p.wheel.t<<' '<<p.wheel.size<<"\nair "<<k.rag<<' '<<k.glow<<"\nworks "<<p.works.stack<<' '<<p.works.wheel<<' '<<p.works.bone<<' '<<p.works.ink[0]<<' '<<p.works.ink[1]<<' '<<p.works.ink[2]<<' '<<p.works.skin<<'\n';
  for(auto &c:p.stacks)o<<"stack "<<c.t<<' '<<c.height<<' '<<c.wide<<' '<<c.rake<<'\n';for(auto &c:p.wings)o<<"wing "<<c.t<<' '<<c.v<<' '<<c.span<<' '<<c.sweep<<' '<<c.kind<<'\n';
  for(auto &f:p.flares)o<<"flare "<<f.x<<' '<<f.y<<' '<<f.z<<' '<<f.dx<<' '<<f.dy<<' '<<f.dz<<' '<<f.kind<<' '<<f.size<<' '<<f.ink<<'\n';
  if(p.art.marks.size())o<<"art "<<p.art.mode<<' '<<p.art.flag<<'\n';for(auto &m:p.art.marks){o<<"mark "<<m.kind<<' '<<m.ink<<' '<<m.wide<<' ';static const char h[]="0123456789abcdef";for(auto &q:m.at)for(float v:{q.first,q.second}){const int n=std::clamp(int(std::lround((v+.1f)/1.2f*4095)),0,4095);o<<h[n>>8]<<h[n>>4&15]<<h[n&15];}o<<' '<<m.word<<'\n';}      // 一个点六个字，抽过稀的一笔也就一二十个点
  return o.str();
}
bool read(const std::string &s,Plan &out){
  std::istringstream f(s);std::string line;Plan p;p.masts.clear();int ver=0;
  while(std::getline(f,line)){std::istringstream i(line);std::string w;i>>w;int a=0,b=0;
    if(w=="ship")i>>ver;else if(w=="name"){p.name=line.size()>5?line.substr(5):"无名";}
    else if(w=="length")i>>p.hull.length;else if(w=="half"){for(float &v:p.hull.half)i>>v;}else if(w=="top"){for(float &v:p.hull.top)i>>v;}
    else if(w=="form")i>>p.hull.depth>>p.hull.bow>>p.hull.stern>>p.hull.full>>p.hull.tumble;else if(w=="sprit"){i>>p.sprit.length>>p.sprit.angle>>p.sprit.jibs;if(i>>a)p.sprit.bare=a;}
    else if(w=="oars")i>>p.oars.banks>>p.oars.pairs>>p.oars.t0>>p.oars.t1;else if(w=="sails")i>>p.sails;
    else if(w=="look"){int m[6]{};for(int &v:m)i>>v;auto &k=p.look;k.hull=mat(m[0]);k.wale=mat(m[1]);k.band=mat(m[2]);k.rail=mat(m[3]);k.deck=mat(m[4]);k.spar=mat(m[5]);i>>k.sail>>k.stripe>>k.stripes>>k.flag>>k.gilt>>k.plate;}
    else if(w=="more"){int m[4]{};for(int &v:m)i>>v;auto &k=p.look;k.bottom=mat(m[0]);k.gun=mat(m[1]);k.lamp=mat(m[2]);k.oar=mat(m[3]);for(uint32_t &c:k.ink)i>>c;}
    else if(w=="mast"){Mast m;i>>m.t>>m.height>>m.rake>>m.wide>>m.rig>>m.tiers;{float v;if(i>>v)m.taper=v;if(i>>a)m.bare=a;}p.masts.push_back(m);}
    else if(w=="cabin"){Cabin c;i>>c.t0>>c.t1>>c.rise>>c.wide>>c.lean>>c.reach>>c.levels>>c.roof>>c.windows>>a>>b;c.mat=mat(a);c.trim=mat(b);{uint32_t x,y;if(i>>x>>y)c.ink=x,c.ink2=y;}p.cabins.push_back(c);}
    else if(w=="port"){Port q;i>>q.face>>q.t>>q.v>>q.size;p.ports.push_back(q);}
    else if(w=="clay"){Clay c;size_t n=0;i>>c.pattern>>c.relief>>a>>c.mirror>>c.blend>>n;c.mat=mat(a);for(size_t k=0;k<n&&k<24;k++){Lump l{};i>>l.x>>l.y>>l.z>>l.r;c.at.push_back(l);}{uint32_t x;if(i>>x)c.ink=x;}if(c.at.size())p.clay.push_back(c);}
    else if(w=="twin")i>>p.hull.twin.kind>>p.hull.twin.gap>>p.hull.twin.size;else if(w=="wheel")i>>p.wheel.kind>>p.wheel.t>>p.wheel.size;else if(w=="air")i>>p.look.rag>>p.look.glow;
    else if(w=="works"){int m[3]{};for(int &v:m)i>>v;auto &k=p.works;k.stack=mat(m[0]);k.wheel=mat(m[1]);k.bone=mat(m[2]);i>>k.ink[0]>>k.ink[1]>>k.ink[2]>>k.skin;}
    else if(w=="stack"){Stack c;i>>c.t>>c.height>>c.wide>>c.rake;p.stacks.push_back(c);}else if(w=="wing"){Wing c;i>>c.t>>c.v>>c.span>>c.sweep>>c.kind;p.wings.push_back(c);}
    else if(w=="flare"){Flare c{};i>>c.x>>c.y>>c.z>>c.dx>>c.dy>>c.dz>>c.kind>>c.size>>c.ink;p.flares.push_back(c);}
    else if(w=="art")i>>p.art.mode>>p.art.flag;
    else if(w=="mark"){Stroke m;std::string h;i>>m.kind>>m.ink>>m.wide>>h;auto d=[](char c){return c>='a'?c-'a'+10:c-'0';};for(size_t j=0;j+5<h.size()&&m.at.size()<160;j+=6){auto v=[&](size_t e){return std::clamp(d(h[e])*256+d(h[e+1])*16+d(h[e+2]),0,4095)/4095.f*1.2f-.1f;};m.at.push_back({v(j),v(j+3)});}std::getline(i>>std::ws,m.word);p.art.marks.push_back(m);}
  }
  if(ver<1||ver>VERSION)return false;tidy(p);out=p;return true;
}
int mainMast(const Plan &p){int k=0;for(size_t i=0;i<p.masts.size();i++)if(p.masts[i].height>p.masts[k].height)k=int(i);return k;}
bool onlyMain(const Plan &p){const int k=mainMast(p);for(size_t i=0;i<p.masts.size();i++)for(int t=0;t<(p.masts[i].rig?1:p.masts[i].tiers);t++)if((p.masts[i].bare>>t&1)==(int(i)==k&&!t))return false;return (p.sprit.bare&((1<<p.sprit.jibs)-1))==(1<<p.sprit.jibs)-1;}
void artOn(Plan &p,bool every){const int k=mainMast(p);for(size_t i=0;i<p.masts.size();i++)p.masts[i].bare=every?0:int(i)==k?14:15;p.sprit.bare=every?0:7;}
Mat *matOf(Plan &p,int q){auto &k=p.look;switch(q){case HULL:return &k.hull;case BOTTOM:return &k.bottom;case WALE:return &k.wale;case BAND:return &k.band;case RAIL:return &k.rail;case DECK:return &k.deck;case SPAR:return &k.spar;case GUN:return &k.gun;case LAMP:return &k.lamp;case OARP:return &k.oar;case SAIL:case FLAG:return nullptr;}
  if(q>=HOUSE0&&q<TRIM0&&q-HOUSE0<int(p.cabins.size()))return &p.cabins[q-HOUSE0].mat;if(q>=TRIM0&&q<CLAY0&&q-TRIM0<int(p.cabins.size()))return &p.cabins[q-TRIM0].trim;if(q>=CLAY0&&q<STACKP&&q-CLAY0<int(p.clay.size()))return &p.clay[q-CLAY0].mat;return q==STACKP?&p.works.stack:q==WHEELP?&p.works.wheel:q==BONEP?&p.works.bone:nullptr;}
uint32_t *inkOf(Plan &p,int q){if(q==SAIL)return &p.look.sail;if(q==FLAG)return &p.look.flag;if(q==SKINP)return &p.works.skin;if(q>=STACKP&&q<SKINP)return &p.works.ink[q-STACKP];if(q>=0&&q<SAIL)return &p.look.ink[q];if(!matOf(p,q))return nullptr;return q<TRIM0?&p.cabins[q-HOUSE0].ink:q<CLAY0?&p.cabins[q-TRIM0].ink2:&p.clay[q-CLAY0].ink;}
void dressAll(Plan &p,Mat m,uint32_t c){for(int q=0;q<PARTS;q++)if(Mat *a=matOf(p,q)){*a=m;if(m==PAINT)*inkOf(p,q)=c;}p.look.plate=false;p.look.gilt=0;}
static void row(Plan &p,float v,float a,float b,int n,int size=1){for(int i=0;i<n;i++)p.ports.push_back({0,a+(b-a)*i/std::max(1,n-1),v,size});}
const char *starterName(int k){static const char *const n[]={"空龙骨","卡拉维尔","盖伦","桨帆船"};return n[std::clamp(k,0,STARTERS-1)];}
Plan starter(int k){
  Plan p;auto &h=p.hull;auto fill=[](float *to,std::initializer_list<float> v){std::copy(v.begin(),v.end(),to);};
  if(k==0){p.name="新船";p.sails=false;p.sprit.length=0;}                       // 只有龙骨和肋骨
  if(k==1){p.name="卡拉维尔";h.length=24;fill(h.half,{1.9f,2.9f,3.35f,3.4f,3.2f,2.35f,.12f});fill(h.top,{3.7f,2.9f,2.35f,2.15f,2.3f,2.8f,3.7f});h.depth=2.5f;h.bow=4.2f;h.stern=1.6f;h.full=.5f;h.tumble=.12f;
    p.masts={{.17f,13,2,.8f,1,1},{.50f,19,0,1,1,1},{.80f,13,-2,.85f,0,1}};p.cabins={{0,.24f,1.9f,1,-.04f,.5f,1,0,1,OAK,OAK}};p.sprit={5,26,0};p.look={TEAK,EBONY,RED,OAK,PINE,PINE,0xece0c8,0,0,0xa8301f,.2f,false};row(p,.62f,.34f,.66f,4,0);}
  if(k==2){p.name="盖伦";h.length=42;fill(h.half,{3.5f,4.9f,5.6f,5.75f,5.4f,4.0f,.16f});fill(h.top,{6.3f,5.2f,4.5f,4.2f,4.3f,4.9f,5.9f});h.depth=4.3f;h.bow=6.6f;h.stern=2.4f;h.full=.62f;h.tumble=.26f;
    p.masts={{.16f,21,1,.8f,1,1},{.47f,34,0,1,0,3},{.79f,29,-1,.94f,0,3}};p.cabins={{0,.30f,2.1f,1,-.05f,1.5f,2,0,1,OAK,GOLD},{.80f,.965f,2.0f,1,-.02f,0,1,0,0,OAK,GOLD}};p.sprit={13,30,1};p.look={OAK,EBONY,NAVY,GOLD,PINE,PINE,0xece0c8,0xa8301f,0,0xa8301f,.7f,false};
    p.clay={{{{18.6f,2.6f,0,.42f},{21.6f,3.7f,0,.55f},{24.1f,5.3f,0,.58f},{25.5f,7.0f,0,.52f},{26.5f,8.0f,0,.60f},{27.7f,8.0f,0,.42f},{28.7f,7.6f,0,.20f}},1,.7f,GOLD,true,.6f},
      {{{26.2f,8.3f,.22f,.20f},{25.5f,9.0f,.45f,.15f},{25.1f,9.8f,.62f,.06f}},3,.5f,GOLD,true,.4f},{{{26.4f,7.6f,0,.30f},{27.3f,7.15f,0,.24f},{28.1f,6.9f,0,.10f}},0,.4f,GOLD,true,.5f},
      {{{20.4f,4.7f,1.3f,.20f},{18.2f,5.1f,2.75f,.27f},{15.6f,4.6f,3.95f,.24f},{13.6f,4.9f,4.6f,.16f},{13.9f,5.4f,4.55f,.10f}},3,.6f,GOLD,true,.5f}};
    row(p,.34f,.17f,.83f,11,1);row(p,.66f,.20f,.76f,8,1);}
  if(k==3){p.name="桨帆船";h.length=44;fill(h.half,{1.9f,2.8f,3.3f,3.35f,3.15f,2.2f,.14f});fill(h.top,{3.7f,2.5f,2.0f,1.85f,1.95f,2.4f,3.1f});h.depth=1.9f;h.bow=5.5f;h.stern=2.6f;h.full=.6f;h.tumble=.02f;
    p.masts={{.40f,22,0,1.05f,1,1},{.72f,18,-2,.95f,1,1}};p.cabins={{0,.15f,2.1f,.96f,.05f,1.2f,1,2,1,RED,GOLD}};p.sprit={7,7,0};p.oars={1,19,.20f,.80f};p.look={TEAK,RED,RED,GOLD,PINE,PINE,0xefe6d2,0xa8301f,7,0xa8301f,.8f,false};
    p.ports.push_back({1,-.55f,.62f,1});p.ports.push_back({1,.55f,.62f,1});}
  tidy(p);return p;
}
}
// 四十七条船各自的起手图纸：玩家一上捏船台，先看见的就是自己那条船。starts/造.py 造的，别手改
extern "C" const char *forge_start(int type,int shell,int crest){
  static const struct{int type,shell;const char *plan;} all[]={
#include "starts.inc"
  };
  const char *base=nullptr;for(auto &a:all)if(a.type==type){if(a.shell==shell){base=a.plan;break;}if(!a.shell)base=a.plan;}
  using namespace forge;Plan p;if(!base||!crest||!read(base,p))return base;static std::string mine;p.art.marks.clear();artOn(p,true);mine=write(p);return mine.c_str();
}
