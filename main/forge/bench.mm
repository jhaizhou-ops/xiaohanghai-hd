// 捏船台的里子：把手、拖拽、一件件东西、撤销、画帆。不碰任何一家系统的界面，手机、电脑、Windows、安卓同一份。说明见 bench.h
#include "share.h"
#include "bench.h"
#include "stage.h"
#include "paint.h"
#import <ImageIO/ImageIO.h>
#import <CoreText/CoreText.h>
#include <atomic>
#include <mutex>
#include <algorithm>
#include <functional>
#include <cstdarg>
namespace forge {
static std::atomic<float> edge{0};                                       // 画面左边这么宽压在灵动岛底下，布让开。界面坐标，高 402
static std::atomic<int> swaps{0};
static std::atomic<int> extras{0};                                         // 1 有“收图纸”，2 有“原来的船”
enum Page{P_BONES,P_SAILS,P_POWER,P_HOUSE,P_CLAY,P_GUNS,P_LIGHT,P_SKIN,P_SEA,PAGES};
enum Hold{RIB,BELLY,BOW,FOOT,STERN,SFOOT,CORNER,KEEL,MTOP,MFOOT,MYARD,TIP,OARA,OARB,CTOP,CFRONT,CBACK,CSIDE,BEAD,HATCH,TWN,TAPER,STK,STKF,WHL,WHR,WNG,WNGF,FLR};
struct Grip{Hold kind;int a=0,b=0;V3 at;bool small=false;};
struct Dab{int kind;int n=0;uint32_t a=0,b=0;};static Dab cloth(uint32_t a,uint32_t b,int n){return {BENCH_CLOTH,n,a,b};}
struct Item{std::string word,ink;int kind=0;bool on=false;int n=0;uint32_t a=0,b=0;std::function<void()> act;};
static std::string fmt(const char *f,...){char b[400];va_list v;va_start(v,f);vsnprintf(b,sizeof b,f,v);va_end(v);return b;}
static const char *const MATNAME[]={"橡木","松木","柚木","乌木","白漆","红漆","绿漆","蓝漆","黑铁","铜","黄金","钢","银","玉","冰","白骨","琉璃","熔岩","鬼火","焦油","自己调"};static const char *matName(Mat m){return MATNAME[m];}
static double now_(){return CACurrentMediaTime();}
static void fill_(CGContextRef c,uint32_t k,double a=1){CGContextSetRGBFillColor(c,(k>>16&255)/255.,(k>>8&255)/255.,(k&255)/255.,a);}
static void line_(CGContextRef c,uint32_t k,double a=1){CGContextSetRGBStrokeColor(c,(k>>16&255)/255.,(k>>8&255)/255.,(k&255)/255.,a);}
static void shine_(CGContextRef c,CGFloat z,CGPoint a,CGPoint b,double r,uint32_t k0,double a0,uint32_t k1,double a1,uint32_t k2,double a2,double mid){
  CGFloat v[12];const uint32_t K[]={k0,k1,k2};const double A[]={a0,a1,a2};for(int i=0;i<3;i++)v[4*i]=(K[i]>>16&255)/255.,v[4*i+1]=(K[i]>>8&255)/255.,v[4*i+2]=(K[i]&255)/255.,v[4*i+3]=A[i];const CGFloat at[]={0,mid,1};CGColorSpaceRef cs=CGColorSpaceCreateDeviceRGB();CGGradientRef g=CGGradientCreateWithColorComponents(cs,v,at,3);
  CGContextDrawRadialGradient(c,g,CGPointMake(z*a.x,z*a.y),0,CGPointMake(z*b.x,z*b.y),z*r,kCGGradientDrawsAfterEndLocation);CGGradientRelease(g);CGColorSpaceRelease(cs);}
static void swatch(CGContextRef c,Mat m,CGFloat z){
  static const unsigned base[]={0x7d4c2e,0xb08150,0x93602f,0x2e2622,0xd9cfb8,0x8c2f22,0x2f5c49,0x1f3654,0x4a5054,0xb0603a,0xd9a030,0x7f8a92,0xc4c8cc,0x3f8f66,0x9fcbe0,0xd9cdaa,0x2a6fb0,0x1c100c,0x14201c,0x3a2c24,0x808080};const unsigned k=base[m];fill_(c,k);CGContextFillRect(c,CGRectMake(0,0,z,z));
    if(m<=EBONY){for(int i=0;i<7;i++){line_(c,0x1a0d05,i%2?.38:.20);CGContextSetLineWidth(c,i%2?1.3:.7);const CGFloat x=z*(.06+.15*i);CGContextMoveToPoint(c,x,0);CGContextAddCurveToPoint(c,x+3,z*.3,x-2,z*.6,x+1.5,z);CGContextStrokePath(c);}}
    if(m==LAVA||m==GHOST||m==BONE||m==JADE||m==ICE){const unsigned v=m==LAVA?0xff6a1c:m==GHOST?0x35e8b0:m==BONE?0x8d7f5e:m==JADE?0xa5d6b2:0xf2fbff;const CGFloat q[][6]={{.05,.35,.30,.22,.48,.48},{.48,.48,.62,.66,.95,.56},{.48,.48,.42,.72,.55,.98},{.30,.27,.36,.12,.55,.02},{.70,.60,.78,.36,.98,.28}};line_(c,v,m==JADE||m==BONE?.6:1);CGContextSetLineWidth(c,m==LAVA||m==GHOST?2.2:1.2);for(auto &a:q){CGContextMoveToPoint(c,a[0]*z,a[1]*z);CGContextAddLineToPoint(c,a[2]*z,a[3]*z);CGContextAddLineToPoint(c,a[4]*z,a[5]*z);}CGContextStrokePath(c);}
    if((m>=IRON&&m<=JADE)||m==ICE||m==GLASSY){static const unsigned H[]={0x9aa4a8,0xf5b48a,0xffeaa8,0xe2e9ee,0xffffff,0xd6f2de,0xffffff,0,0xc8f0ff},L[]={0x1c2022,0x5a2a15,0x74480a,0x353c42,0x6c7076,0x14442c,0x4f86a4,0,0x1a1a5c};const unsigned hi=H[m-IRON],lo=L[m-IRON];const CGFloat soft=m>=JADE?.55:1;shine_(c,z,{.35,.30},{.42,.40},.68,hi,soft,k,soft<1?0:1,lo,soft,.5);}}
static void hue_(double h,double s,double v,double *o){const double q=h*6,c=v*s,m=v-c,x=c*(1-fabs(fmod(q,2)-1));const int k=int(q)%6;o[0]=m+(k==0||k==5?c:k==1||k==4?x:0);o[1]=m+(k==1||k==2?c:k==0||k==3?x:0);o[2]=m+(k==3||k==4?c:k==2||k==5?x:0);}
// 抽稀：直的地方不用那么多点，弯的地方留着
static std::vector<std::pair<float,float>> thin(const std::vector<std::pair<float,float>> &a){
  if(a.size()<3)return a;std::vector<char> keep(a.size());keep.front()=keep.back()=1;std::vector<std::pair<size_t,size_t>> todo{{0,a.size()-1}};
  while(todo.size()){auto [i,j]=todo.back();todo.pop_back();float far=0;size_t at=0;const float x=a[j].first-a[i].first,y=a[j].second-a[i].second,l=std::max(1e-5f,hypotf(x,y));for(size_t k=i+1;k<j;k++){const float d=fabsf((a[k].first-a[i].first)*y-(a[k].second-a[i].second)*x)/l;if(d>far)far=d,at=k;}if(far>.0022f)keep[at]=1,todo.push_back({i,at}),todo.push_back({at,j});}
  std::vector<std::pair<float,float>> o;for(size_t i=0;i<a.size();i++)if(keep[i]||i%6==0)o.push_back(a[i]);return o;}
// 界面坐标：高总是 402，宽照屏幕的比例。手指多粗、把手多大都按这把尺子
constexpr double TALL=402;
static std::string home_;                                    // 这条船自己的起手图纸
struct Bench{
  std::unique_ptr<Stage> stage;Plan plan;int page=P_BONES;std::vector<std::string> past,ahead;std::string kept,inked;
  std::shared_ptr<const Built> near,far;int want=0,made=0,fineOf=0;bool busy=false,fineBusy=false,skinned=true,gone=false;float planks=1,planksTo=1;
  Eye eye,eyeTo;bool follow=true;double was=0,stir=0;Show show;int mast=0,cabin=0,lump=0,bead=0,part=0,stk=0,wng=0,flr=0,lighting=-1,striping=0;bool picking=false,allOver=false,mixing=false,drawing=false,gunOff=false;
  std::vector<V3> stroke;std::vector<Grip> grips;int held=-1;std::vector<Item> items;std::vector<BenchItem> shown;unsigned seq=1;std::string told;double toldAt=0;CGSize view_={870,TALL};
  bool easel=false,twin=false;int asks=0;int tool=0;std::string word;uint32_t pen=0x25201c;float thickPen=.05f;Stroke line;bool lining=false;CGPoint lineAt{};
  dispatch_queue_t shop=dispatch_queue_create("捏船",DISPATCH_QUEUE_CONCURRENT);id<MTLTexture> page_[3]{};int face=0;id<MTLCommandBuffer> last;
  std::vector<std::array<float,4>> shields;int one=0,two=0;CGPoint p1{},p2{},at0{},at1{};bool moved=false;float span=0;double lifted=0;CGPoint liftedAt{};
  static float lerp_(float a,float b,float t){return a+(b-a)*t;}
  void rewind(){}
  void say(const std::string &s){told=s;toldAt=now_();seq++;}
  void lay(std::vector<Item> &a){items=std::move(a);seq++;}
  void touchUp(){order();fill();}
  Step step()const{return page==P_BONES&&!(skinned&&planks>=1)?PLANKED:WHOLE;}
  // 造：手指在动时先造一份快的，停手再把遮挡和远看那份补上。造的活在后头做，做完回来再换上
  void order(){if(stage){const auto s=write(plan);const auto a=s.find("\nart ");const auto k=a==std::string::npos?std::string():s.substr(a);if(k!=inked)inked=k,stage->art(plan.art);}want++;stir=2;kick();}
  void kick();void finish();
  CGPoint spot(V3 p){float a[2]={-999,-999};if(stage)stage->place(p.x,p.y,p.z,a);return {a[0]/stage->width()*view_.width,a[1]/stage->height()*view_.height};}
void commit(){tidy(plan);const auto now=write(plan);if(now!=kept){past.push_back(kept);if(past.size()>200)past.erase(past.begin());ahead.clear();kept=now;}touchUp();}

void change(){tidy(plan);order();}

void restore(const std::string s){Plan q;if(!read(s,q))return;plan=q;kept=s;mast=std::min(mast,std::max(0,int(plan.masts.size())-1));stk=std::min(stk,std::max(0,int(plan.stacks.size())-1));wng=std::min(wng,std::max(0,int(plan.wings.size())-1));flr=std::min(flr,std::max(0,int(plan.flares.size())-1));cabin=std::min(cabin,std::max(0,int(plan.cabins.size())-1));lump=std::min(lump,std::max(0,int(plan.clay.size())-1));bead=0;touchUp();}

void goBack(){if(past.empty())return;ahead.push_back(kept);const auto s=past.back();past.pop_back();restore(s);}
void goAhead(){if(ahead.empty())return;past.push_back(kept);const auto s=ahead.back();ahead.pop_back();restore(s);}

// 船上此刻有哪些把手
void collect(){
  grips.clear();if(page==P_SEA||!near||easel)return;const Shape s(plan.hull);const float k=1/s.metre,near_=cosf(eye.turn)>0?-1.f:1.f;auto add=[&](Hold h,V3 p,int a=0,int b=0,bool small=false){grips.push_back({h,a,b,p,small});};auto tx=[&](float t){return s.at(t,s.top(t),1).x;};
  if(page==P_BONES){for(int i=1;i<RIBS-1;i++){const float t=i/float(RIBS-1);add(RIB,s.at(t,s.top(t),near_,.15f*k),i,int(near_));}const float y=s.keel*.45f;add(BELLY,s.at(.5f,y,near_,.1f*k),0,int(near_));add(BOW,{s.bow(s.top(1))+.3f*k,s.top(1),0});add(FOOT,{s.bow(s.keel*.8f)+.2f*k,s.keel*.8f,0});add(STERN,{s.stern(s.top(0))-.2f*k,s.top(0)+.3f*k,0});add(SFOOT,{s.stern(s.keel*.8f)-.2f*k,s.keel*.8f,0});add(CORNER,s.at(0,s.top(0)-.4f*k,near_,.1f*k),0,int(near_));add(KEEL,{0,(s.keel>0?near->form[4]:s.keel)-.2f*k,0});if(plan.hull.twin.kind)add(TWN,{2,s.keel>0?s.keel*.6f:1.f*k,near_*(s.apart()+s.slim())},0,int(near_));}
  if(page==P_SAILS){for(size_t i=0;i<plan.masts.size();i++){auto &m=plan.masts[i];const float x=lerp_(s.stern(s.deck(m.t)),s.bow(s.deck(m.t)),m.t),y=s.deck(m.t),H=m.height*k,lean=-tanf(m.rake*float(M_PI)/180);const bool on=int(i)==mast;add(MTOP,{x+H*lean,y+H,0},int(i),0,!on);if(on){add(MFOOT,{x,y+1.0f*k,0},int(i));if(m.rig==2){const float T=H*.93f,f=std::max(2.f*k,H*.10f),W=m.height*.52f*m.wide*k;add(MYARD,{std::max(x-.76f*W,s.x0-6*k),y+f+.05f*T,.3f*k},int(i),0);add(TAPER,{x-.60f*W*m.taper/.76f,y+T,.3f*k},int(i),0);}else if(m.rig>2){const float cy=y+H*.20f,R=std::min(H*.76f,H*.80f),A=std::clamp((m.rig==4?1.32f:1.08f)*m.wide,.5f,1.62f);add(MYARD,{x+.4f*k,cy+R*cosf(A),near_*R*sinf(A)},int(i),int(near_));}else if(m.rig==0)add(MYARD,{x+.4f*k,y+H*.10f+(m.tiers==1?.56f:m.tiers==2?.42f:.38f)*H,near_*m.height*.30f*m.wide*k},int(i),int(near_));else add(MYARD,{x-cosf(.9076f)*m.height*.56f*m.wide*k,y+H*.80f+sinf(.9076f)*m.height*.56f*m.wide*k,.3f*k},int(i),0);}}
    if(mast<int(plan.masts.size())&&plan.masts[mast].rig==0&&plan.masts[mast].tiers>1){auto &m=plan.masts[mast];const float x=lerp_(s.stern(s.deck(m.t)),s.bow(s.deck(m.t)),m.t),H=m.height*k,yy=H*(m.tiers==2?.80f:.95f);add(TAPER,{x-tanf(m.rake*float(M_PI)/180)*yy+.4f*k,s.deck(m.t)+yy,near_*m.height*.30f*m.wide*powf(m.taper,m.tiers-1)*k},mast,int(near_));}
    if(plan.sprit.length>=1){const float a=plan.sprit.angle*float(M_PI)/180;add(TIP,{s.bow(s.top(1))+cosf(a)*plan.sprit.length*k,s.top(1)+.5f*k+sinf(a)*plan.sprit.length*k,0});}
  }
  if(page==P_POWER){
    for(size_t i=0;i<plan.stacks.size()&&i<near->puffs.size();i++){auto &c=plan.stacks[i];const bool on=int(i)==stk;const V3 q=near->puffs[i].at,d=near->puffs[i].dir;add(STK,q,int(i),0,!on);if(on)add(STKF,q-d*(c.height*.9f*k),int(i));}
    for(size_t i=0;i<plan.wings.size();i++){const bool on=int(i)==wng;const Sheet q=wingSheet(s,plan.wings[i],near_);add(WNG,q.flat(0,0),int(i),int(near_),!on);if(on)add(WNGF,q.a,int(i),int(near_));}
    if(plan.wheel.kind){auto &w=plan.wheel;const float R=w.size*k,cy=R*.52f;if(w.kind==1){const float x=lerp_(s.stern(cy),s.bow(cy),w.t),z=near_*(s.half(w.t,cy)+.34f*R+.5f*k);add(WHL,{x,cy,z},0,int(near_));add(WHR,{x,cy+1.2f*R,z},0,int(near_));}else add(WHR,{s.stern(0)-1.9f*k-R,cy+R*1.05f,0});}
    if(plan.oars.banks){auto o=[&](float t){V3 q=s.at(t,1.1f*k,near_,1.6f*k);return q;};add(OARA,o(plan.oars.t0));add(OARB,o(plan.oars.t1));}}
  if(page==P_HOUSE)for(size_t i=0;i<plan.cabins.size();i++){auto &c=plan.cabins[i];const float t=(c.t0+c.t1)/2,base=c.wide>.93f?s.top(t):s.deck(t),H=c.rise*c.levels*k;const bool aft=c.t0<.16f,fore=c.t1>.84f,on=int(i)==cabin;const float r=c.reach*k,a=tx(c.t0)-(aft?r:0),b=tx(c.t1)+(fore?r:0);const float back_=(c.t1-c.t0)*.30f*(c.levels-1),mid=aft?(c.t0+c.t1-back_)/2:fore?(c.t0+back_+c.t1)/2:t;add(CTOP,{tx(mid),base+H+(c.roof?1.3f:1.1f)*k,0},int(i),0,!on);if(on){add(CBACK,{a-.2f*k,base+c.rise*.5f*k,0},int(i));add(CFRONT,{b+.2f*k,base+c.rise*.5f*k,0},int(i));add(CSIDE,{tx(mid),base+H,near_*(s.half(mid,base)*c.wide*(1+c.lean*c.rise*c.levels/3)+.1f*k)},int(i),int(near_));}}
  if(page==P_CLAY)for(size_t i=0;i<plan.clay.size();i++)for(size_t j=0;j<plan.clay[i].at.size();j++){auto &l=plan.clay[i].at[j];const bool on=int(i)==lump;if(!on&&j)continue;const float side=plan.clay[i].mirror&&fabsf(l.z)>.05f?near_:1;add(BEAD,{l.x*k,l.y*k,l.z*k*(plan.clay[i].mirror?side:1)},int(i),int(j),!on);}
  if(page==P_LIGHT)for(size_t i=0;i<plan.flares.size();i++){auto &f=plan.flares[i];add(FLR,V3{f.x,f.y,f.z}*k,int(i),0,int(i)!=flr);}
  if(page==P_GUNS)for(size_t i=0;i<plan.ports.size();i++){auto &q=plan.ports[i];if(q.face){const bool bow=q.face==1;if(bow!=(sinf(eye.turn)<0)&&fabsf(sinf(eye.turn))>.2f)continue;const float e=bow?1:0,y=lerp_(s.low(),s.top(e)-.75f*k,q.v),w=bow?s.half(.9f,y)*.92f:s.half(0,y)*.86f;float t=1;if(bow){float a=.6f,b=1;for(int j=0;j<14;j++){const float m=(a+b)/2;(s.half(m,y)>fabsf(q.t*w)?a:b)=m;}t=a;}add(HATCH,{bow?s.at(t,y,1).x+.8f*k:s.stern(y)-.8f*k,y,q.t*w},int(i),0,true);continue;}const float y=lerp_(s.low(),s.top(q.t)-.62f*k,q.v);add(HATCH,s.at(q.t,y,near_,.7f*k),int(i),int(near_),true);}
}
static const char *hint(Hold k){switch(k){case TWN:return "两边的船离多远";case TAPER:return "上头收多窄";case STK:return "往上拉高，左右拉斜";case STKF:return "沿着甲板挪";case WHL:return "前后挪";case WHR:return "轮子多大";case WNG:return "往外拉变大，往后拉往后掠";case WNGF:return "换个地方长";case FLR:return "拖到哪儿就在哪儿";case RIB:return "往外拉变宽，往上拉变高";case BELLY:return "往外拉肚子变平，往里推变尖";case BOW:return "往前拉变长，往上拉翘起来";case STERN:return "往后拉变长，往上拉翘起来";case FOOT:return "船头往前斜多少";case SFOOT:return "船尾往后斜多少";case CORNER:return "船尾宽窄";case KEEL:return "吃水深浅";case MTOP:return "往上拉高，左右拉斜";case MFOOT:return "沿着甲板挪";case MYARD:return "帆的大小";case TIP:return "船头斜桅的长短和角度";case OARA:case OARB:return "桨从哪儿排到哪儿";case CTOP:return "往上拉，高了自己加一层";case CFRONT:case CBACK:return "拉长、缩短";case CSIDE:return "上头往外张，还是往里收";case BEAD:return "拖着弯，两指捏粗细";case HATCH:return "拖着挪，拖下船就拿掉";}return "";}
// 手指在屏上走了多少，换成沿着哪几个方向走了几米
bool solve(V3 at,const V3 *d,int n,CGPoint m,float *out){
  const CGPoint o=spot(at);double J[2][2]={};for(int i=0;i<n;i++){const CGPoint q=spot(at+d[i]*.5f);J[0][i]=(q.x-o.x)*2;J[1][i]=(q.y-o.y)*2;}const float k=near->metre;
  if(n==1){const double l=J[0][0]*J[0][0]+J[1][0]*J[1][0];if(l<9)return false;out[0]=float((m.x*J[0][0]+m.y*J[1][0])/l)*k;return true;}
  // 迎着船头看时“往外”和“往前”在屏上几乎没有长度，那个方向就不动，免得一碰飞出去
  const double a=J[0][0]*J[0][0]+J[1][0]*J[1][0],b=J[0][1]*J[0][1]+J[1][1]*J[1][1],c=J[0][0]*J[0][1]+J[1][0]*J[1][1],u=m.x*J[0][0]+m.y*J[1][0],v=m.x*J[0][1]+m.y*J[1][1],r=.04*std::max(a,b)+4,D=(a+r)*(b+r)-c*c;out[0]=float((u*(b+r)-v*c)/D)*k;out[1]=float((v*(a+r)-u*c)/D)*k;return true;}
void pull(double dx,double dy,CGPoint p){
  if(held>=int(grips.size()))return;const Grip g=grips[held];const float side=g.b<0?-1:1;const V3 X{1,0,0},Y{0,1,0},Z{0,0,side};float v[2]={0,0};const CGPoint m={dx,dy};auto two_=[&](V3 a,V3 b){V3 d[2]={a,b};return solve(g.at,d,2,m,v);};auto uno=[&](V3 a){return solve(g.at,&a,1,m,v);};auto &h=plan.hull;const float L=h.length;
  auto stretch=[&](float d){const float was_=h.length;h.length+=d;tidy(plan);const float got=(h.length-was_)/2;for(auto &c:plan.clay)for(auto &l:c.at){if(l.x>.2f*was_)l.x+=got;else if(l.x<-.2f*was_)l.x-=got;}};
  switch(g.kind){
    case RIB:if(two_(Z,Y)){h.half[g.a]+=v[0];h.top[g.a]+=v[1];for(int e:{-2,-1,1,2}){const int j=g.a+e;const float f=abs(e)==1?.52f:.16f;if(j>0&&j<RIBS-1)h.half[j]+=v[0]*f,h.top[j]+=v[1]*f;}}break;
    case BELLY:if(uno(Z))h.full+=v[0]/std::max(1.f,h.half[3]);break;
    case BOW:if(two_(X,Y))stretch(v[0]*1.5f),h.top[RIBS-1]+=v[1];break;case STERN:if(two_(X,Y))stretch(-v[0]*1.5f),h.top[0]+=v[1];break;
    case FOOT:if(uno(X))h.bow-=v[0]*1.4f;break;case SFOOT:if(uno(X))h.stern+=v[0]*1.4f;break;case CORNER:if(uno(Z))h.half[0]+=v[0]*1.2f;break;case KEEL:if(uno(Y))h.depth-=v[0];break;
    case MTOP:if(g.a<int(plan.masts.size())&&two_(X,Y)){auto &q=plan.masts[g.a];q.height+=v[1];q.rake-=v[0]/q.height*57.3f;}break;case MFOOT:if(uno(X)&&g.a<int(plan.masts.size())){auto &q=plan.masts[g.a];const float lo=g.a?plan.masts[g.a-1].t+.085f:.05f,hi=g.a+1<int(plan.masts.size())?plan.masts[g.a+1].t-.085f:.93f;q.t=std::clamp(q.t+v[0]/L,lo,std::max(lo,hi));}break;
    case MYARD:if(g.a<int(plan.masts.size())){auto &q=plan.masts[g.a];if(q.rig==0){if(uno(Z))q.wide+=v[0]/(q.height*.30f);}else if(q.rig==2){if(uno(X))q.wide-=v[0]/(q.height*.40f);}else if(q.rig>2){if(uno(Z))q.wide+=v[0]/(q.height*.80f);}else if(uno(norm(V3{-.616f,.788f,0})))q.wide+=v[0]/(q.height*.56f);}break;
    case TIP:if(two_(X,Y)){auto &q=plan.sprit;const float a=q.angle*float(M_PI)/180,x=cosf(a)*q.length+v[0],y=sinf(a)*q.length+v[1];q.length=std::max(1.f,hypotf(x,y));q.angle=atan2f(y,std::max(.1f,x))*57.29578f;}break;
    case OARA:if(uno(X))plan.oars.t0+=v[0]/L;break;case OARB:if(uno(X))plan.oars.t1+=v[0]/L;break;
    case CTOP:if(uno(Y)&&g.a<int(plan.cabins.size())){auto &c=plan.cabins[g.a];const float H=std::max(1.5f,c.rise*c.levels+v[0]);if(H/c.levels>2.75f&&c.levels<5)c.levels++;else if(c.levels>1&&H/c.levels<1.75f)c.levels--;c.rise=H/c.levels;}break;
    case CFRONT:if(uno(X)&&g.a<int(plan.cabins.size())){auto &c=plan.cabins[g.a];if(c.t1>=.995f&&(v[0]>0||c.reach>0)&&c.t0>.16f)c.reach=std::max(0.f,c.reach+v[0]);else c.t1=std::clamp(c.t1+v[0]/L,c.t0+.06f,1.f);}break;
    case CBACK:if(uno(X)&&g.a<int(plan.cabins.size())){auto &c=plan.cabins[g.a];if(c.t0<=.005f&&(v[0]<0||c.reach>0))c.reach=std::max(0.f,c.reach-v[0]);else c.t0=std::clamp(c.t0+v[0]/L,0.f,c.t1-.06f);}break;
    case CSIDE:if(uno(Z)&&g.a<int(plan.cabins.size())){auto &c=plan.cabins[g.a];c.lean+=v[0]*3/(c.rise*c.levels*std::max(1.f,h.half[2]));}break;
    case BEAD:if(g.a<int(plan.clay.size())&&g.b<int(plan.clay[g.a].at.size())){auto &c=plan.clay[g.a];auto &l=c.at[g.b];float wide=0;for(auto &q:c.at)wide=std::max(wide,fabsf(q.z));const float e=g.at.z<0?-1:1;const bool flat=c.mirror&&wide<.05f&&fabsf(cosf(eye.turn))>.35f;if(flat){if(two_(X,Y))l.x+=v[0],l.y+=v[1];}else{const V3 R{cosf(eye.turn),0,-sinf(eye.turn)};if(two_(R,Y)){l.x+=v[0]*R.x;l.z+=v[0]*R.z*(c.mirror?e:1);l.y+=v[1];if(c.mirror)l.z=std::max(0.f,l.z);}}}break;
    case TWN:if(uno(Z)){const Shape s(h);h.twin.gap+=v[0]/std::max(.5f,near->metre*(h.twin.kind==1?s.apart()/h.twin.gap:*std::max_element(h.half,h.half+RIBS)/near->metre*.85f));}break;
    case TAPER:if(g.a<int(plan.masts.size())){auto &q=plan.masts[g.a];if(q.rig==2){if(uno(X))q.taper-=v[0]/(q.height*.52f*q.wide)*1.2f;}else if(uno(Z)){const float w=q.height*.30f*q.wide,e=std::max(1,q.tiers-1);q.taper=powf(std::max(.05f,powf(q.taper,e)+v[0]/w),1/e);}}break;
    case STK:if(g.a<int(plan.stacks.size())&&two_(X,Y)){auto &q=plan.stacks[g.a];q.height+=v[1];q.rake-=v[0]/q.height*57.3f;}break;case STKF:if(uno(X)&&g.a<int(plan.stacks.size()))plan.stacks[g.a].t+=v[0]/L;break;
    case WHL:if(uno(X))plan.wheel.t+=v[0]/L;break;case WHR:if(uno(Y))plan.wheel.size+=v[0]*.62f;break;
    case WNG:if(g.a<int(plan.wings.size())){auto &q=plan.wings[g.a];const V3 o=norm(V3{0,.35f,side});if(two_(o,X)){q.span+=v[0]*1.1f;q.sweep-=v[1]/std::max(1.f,q.span)*2.6f;}}break;case WNGF:if(g.a<int(plan.wings.size())&&two_(X,Y)){auto &q=plan.wings[g.a];const Shape s(h);q.t+=v[0]/L;q.v+=v[1]/std::max(1.f,(s.top(q.t)-(q.kind?-.6f/near->metre:s.low()))*near->metre);}break;
    case FLR:if(g.a<int(plan.flares.size())){auto &f=plan.flares[g.a];const V3 R{cosf(eye.turn),0,-sinf(eye.turn)};if(two_(R,Y))f.x+=v[0]*R.x,f.z+=v[0]*R.z,f.y+=v[1];}break;
    case HATCH:{V3 hit;const int f=strike(p,&hit);if(g.a>=int(plan.ports.size()))break;auto &q=plan.ports[g.a];if(f>=0){Port r=portAt(hit);if(r.face==q.face){r.size=q.size;q=r;}}gunOff=f<0;}break;
  }
  change();
}

const char *partName(int q){static const char *const n[]={"船壳","船底","护木","腰线","栏杆","甲板","桅杆","炮和铁件","灯","桨","帆","旗"};return q<HOUSE0?n[q]:q<TRIM0?"船楼":q<CLAY0?"船楼镶边":q<STACKP?"装饰":q==STACKP?"烟囱":q==WHEELP?"明轮":q==BONEP?"翅骨":"翅膀面";}
// 手指底下是船上哪一点。返回第几个三角，没碰到是 -1
int strike(CGPoint p,V3 *hit){
  if(!near)return -1;const CGSize z=view_;float o[3],d[3];stage->ray(float(p.x/z.width*stage->width()),float(p.y/z.height*stage->height()),o,d);const V3 O{o[0],o[1],o[2]},D{d[0],d[1],d[2]};float best=1e9f;int id=-1;const auto &b=*near;
  auto scan=[&](Range r){for(int i=r.start;i<r.start+r.count;i+=3){const auto &A=b.v[b.i[i]],&B=b.v[b.i[i+1]],&C=b.v[b.i[i+2]];if((A.shade>>24&15)==3)continue;const V3 a{A.x,A.y,A.z},e=V3{B.x,B.y,B.z}-a,f=V3{C.x,C.y,C.z}-a,q=cross(D,f);const float det=dot(e,q);if(fabsf(det)<1e-9f)continue;const V3 s=O-a;const float u=dot(s,q)/det;if(u<0||u>1)continue;const V3 w=cross(s,e);const float v=dot(D,w)/det;if(v<0||u+v>1)continue;const float t=dot(f,w)/det;if(t>0&&t<best)best=t,id=i/3;}};if(easel){scan(b.cloth);if(id>=0)*hit=O+D*best;return id;}scan(b.shell);if(page==P_SKIN)scan(b.live),scan(b.cloth);if(show.rest)scan(b.solid);if(id>=0)*hit=O+D*best;return id;}
Port portAt(V3 q){const Shape s(plan.hull);const float k=1/s.metre;Port p;const float t=s.tOf(q.x,q.y),w=s.half(t,q.y);p.size=1;
  if(q.x<s.stern(q.y)+.35f*k&&fabsf(q.z)<w*.93f){p.face=2;p.t=q.z/std::max(.1f,s.half(0,q.y)*.86f);const float lo=s.low(),hi=s.top(0)-.75f*k;p.v=(q.y-lo)/std::max(.1f,hi-lo);}
  else if(t>.955f){p.face=1;p.t=q.z/std::max(.1f,std::max(s.half(.9f,q.y),.6f*k)*.92f);const float lo=s.low(),hi=s.top(1)-.75f*k;p.v=(q.y-lo)/std::max(.1f,hi-lo);}
  else{p.t=t;const float lo=s.low(),hi=s.top(t)-.62f*k;p.v=(q.y-lo)/std::max(.1f,hi-lo);}return p;}
void tap(CGPoint p,bool twice){
  if(CGRectContainsPoint(CGRectNull,p))return;if(twice&&page!=P_GUNS){follow=true;eyeTo.z=0;eyeTo.far=0;look(page);stir=2;return;}V3 q;const int id=strike(p,&q);if(id<0)return;if(page==P_SKIN){if(id<int(near->who.size()))part=near->who[id],allOver=mixing=false,striping=0,rewind(),fill(),say(partName(part));return;}const Shape s(plan.hull);const float t=s.tOf(q.x,s.top(.5f));
  if(page==P_GUNS){if(plan.ports.size()>=90){say("炮口够多了，再开船身就软了");return;}Port n=portAt(q);if(n.v<-.15f||n.v>1.25f){say("炮口要开在水线以上、船舷以下");return;}const float gap=(1.35f+.3f*n.size)/plan.hull.length;for(auto &o:plan.ports)if(o.face==n.face&&fabsf(o.t-n.t)<(n.face?.38f:gap)&&fabsf(o.v-n.v)<.24f){say("离旁边那门炮太近了");return;}plan.ports.push_back(n);commit();}
  if(page==P_LIGHT&&lighting>=0){if(plan.flares.size()>=12){say("光火最多十二处");return;}const float m=near->metre;const auto &b=*near;const int i=id*3;auto P=[&](int j){const auto &e=b.v[b.i[i+j]];return V3{e.x,e.y,e.z};};V3 n=norm(cross(P(1)-P(0),P(2)-P(0)));float o[3],d[3];const CGSize z=view_;stage->ray(float(p.x/z.width*stage->width()),float(p.y/z.height*stage->height()),o,d);if(dot(n,V3{d[0],d[1],d[2]})>0)n=n*-1;
    if(fabsf(q.z)*m<.45f)q.z=0;const V3 at=(q+n*(.12f/m))*m;const V3 way=lighting==1?(q.x>12?V3{1,.06f,0}:q.x<-14?V3{-1,.06f,0}:norm(V3{n.x*.3f,.12f,q.z<0?-1.f:1.f})):lighting==4?V3{-1,0,0}:V3{0,1,0};static const uint32_t C[]={0xff8a2a,0xff7a1e,0x5a5652,0xffe080,0x40d0ff};plan.flares.push_back({at.x,at.y,at.z,way.x,way.y,way.z,lighting,lighting==1?1.5f:1.f,C[lighting]});flr=int(plan.flares.size())-1;lighting=-1;commit();return;}
  if(page==P_HOUSE)for(size_t i=0;i<plan.cabins.size();i++){auto &c=plan.cabins[i];if(t>c.t0-.02f&&t<c.t1+.02f&&q.y>s.top(t)-.2f){cabin=int(i);fill();stir=2;}}
  if(page==P_SAILS)for(size_t i=0;i<plan.masts.size();i++)if(fabsf(plan.masts[i].t-t)<.05f){mast=int(i);fill();stir=2;}
}

// ---------- 捏泥 ----------
void daub(CGPoint p){
  V3 q;const float k=1/near->metre;if(strike(p,&q)>=0){}else if(stroke.size()){const CGSize z=view_;float o[3],d[3];stage->ray(float(p.x/z.width*stage->width()),float(p.y/z.height*stage->height()),o,d);const V3 O{o[0],o[1],o[2]},D{d[0],d[1],d[2]},w=stroke.back();const Shape s(plan.hull);const bool outer=w.x>s.bow(s.top(1))-2.2f||w.x<s.stern(s.top(0))+1.2f;      // 划到船外：在船头船尾就落在正中线上，在船腰就竖着往上长
    if(fabsf(D.z)>.22f){const float t=((outer?0:w.z)-O.z)/D.z;q=O+D*t;}else{const V3 n{sinf(eye.turn),0,cosf(eye.turn)};q=O+D*(dot(w-O,n)/std::max(.05f,dot(D,n)));}if(len(q-w)>6*k)q=w+norm(q-w)*(6*k);}else return;
  if(stroke.size()&&len(q-stroke.back())<.12f*k)return;stroke.push_back(q);}
void mould(){                                                             // 划完一道，照它的长短放几个点，两头细中间粗
  const float m=near->metre;float all=0;for(size_t i=1;i<stroke.size();i++)all+=len(stroke[i]-stroke[i-1])*m;if(stroke.size()<2||all<.4f){stroke.clear();return;}if(plan.clay.size()>=12){stroke.clear();say("泥用完了，先拿掉一条");return;}
  Clay c;if(lump<int(plan.clay.size())){auto &w=plan.clay[lump];c.pattern=w.pattern;c.mat=w.mat;c.relief=w.relief;c.mirror=w.mirror;}const int n=std::clamp(int(all/1.3f)+2,3,9);const float r=std::clamp(all*.055f,.14f,.55f);float mean=0;for(auto &q:stroke)mean+=q.z;const float flip=c.mirror&&mean<0?-1:1;
  float run=0;size_t j=1;for(int i=0;i<n;i++){const float to=all*i/(n-1);while(j+1<stroke.size()&&run+len(stroke[j]-stroke[j-1])*m<to)run+=len(stroke[j]-stroke[j-1])*m,j++;const float d=len(stroke[j]-stroke[j-1])*m;V3 q=mix(stroke[j-1],stroke[j],std::clamp((to-run)/std::max(1e-4f,d),0.f,1.f))*m;const float f=i/float(n-1);Lump l{q.x,q.y,q.z*flip,r*(.42f+.58f*sinf(float(M_PI)*std::min(1.f,.18f+.80f*f)))};if(c.mirror)l.z=fabsf(l.z)<l.r*.8f?0:std::max(0.f,l.z);c.at.push_back(l);}
  plan.clay.push_back(c);lump=int(plan.clay.size())-1;bead=n-1;stroke.clear();drawing=false;commit();}
void seed(int k){                                                       // 起手的几坨泥，放上去照样随便捏
  if(plan.clay.size()>=12){say("泥用完了，先拿掉一条");return;}const Shape s(plan.hull);const float m=s.metre,x=s.bow(s.top(1))*m,y=s.top(1)*m,z=plan.hull.length/42;Clay c;auto put=[&](float a,float b,float w,float r){c.at.push_back({a,b,w,r});};
  if(k==0){c.pattern=1;for(auto [a,b,r]:{std::tuple{-2.f,-3.f,.42f},{.8f,-2.1f,.55f},{3.1f,-.6f,.56f},{4.4f,1.2f,.5f},{5.5f,2.1f,.58f},{6.8f,2.f,.4f},{7.8f,1.6f,.2f}})put(x+a*z,y+b*z,0,r*z);}
  if(k==1){c.mat=IRON;for(auto [a,r]:{std::pair{-2.5f,.5f},{0.f,.55f},{3.f,.42f},{6.f,.16f}})put(x+(a-1.5f)*z,.75f*z+.3f*a*.2f*z,0,r*z);}
  if(k==2){c.pattern=3;const float a=s.stern(s.top(0))*m,w=std::max(.8f,s.half(0,s.top(0))*m),t=s.top(0)*m;for(auto [d,e,f,r]:{std::tuple{3.5f,-1.f,1.02f,.12f},{1.5f,-.4f,1.1f,.26f},{-.4f,.8f,1.12f,.34f},{-1.2f,2.4f,1.05f,.30f},{-.4f,3.5f,.98f,.22f},{.5f,3.1f,.95f,.12f}})put(a+d*z,t+e*z,w*f,r*z);}
  if(k==3){c.pattern=2;const float a=s.stern(s.top(0))*m,t=s.top(0)*m;for(auto [d,e,r]:{std::tuple{.4f,-1.f,.45f},{-1.6f,.6f,.6f},{-2.8f,3.f,.5f},{-2.4f,5.2f,.42f},{-.9f,6.6f,.22f}})put(a+d*z,t+e*z,0,r*z);}
  plan.clay.push_back(c);lump=int(plan.clay.size())-1;bead=int(c.at.size())/2;commit();}

void look(int p){                                                       // 每一步从顺手的那一面看过去，转过的圈数留着
  const float face[]={-.62f,-.62f,-.50f,.98f,-.86f,-.22f,-.50f,-.58f,-.66f},lift[]={.17f,.12f,.16f,.24f,.12f,.08f,.14f,.15f,.10f},reach[]={1,1,.95f,.80f,.95f,.92f,.90f,.97f,.90f};const float t=roundf((eyeTo.turn-face[p])/(2*float(M_PI)))*2*float(M_PI)+face[p];eyeTo.turn=t;eyeTo.lift=lift[p];eyeTo.reach=reach[p];eyeTo.x=p==P_CLAY?4:p==P_HOUSE?-4:0;}

void fill(){
  std::vector<Item> a;auto ink=[&](std::string t,std::string d,bool on,std::function<void()> f){a.push_back({t,d,BENCH_ICON,on,0,0,0,f});};auto bar=[&]{a.push_back({"","",BENCH_BAR});};
  auto chip=[&](std::string t,Dab c,bool on,std::function<void()> f){a.push_back({t,"",c.kind,on,c.n,c.a,c.b,f});};
  static const Mat every[]={OAK,TEAK,EBONY,GOLD,STEEL,SILVER,COPPER,IRON,JADE,GLASSY,ICE,BONE,LAVA,GHOST,PINE,WHITE,RED,GREEN,NAVY,PITCH};
  auto mats=[&](Mat now,std::function<void(Bench*,Mat)> set){const auto go=set;for(Mat m:every)chip(matName(m),Dab{BENCH_MAT,int(m)},m==now,[=]{auto *s=this;go(s,m);s->commit();});};      // C++ 的临时函数里，按钮只许记这里新起的名字：直接用外头的 w，函数一完就成了废地址，一按就闪退
  auto note=[&](std::string x){a.push_back({x,"",BENCH_NOTE});};
  if(easel){fillEasel();return;}
  if(picking){static const char *const D[]={"M4 12 C8 24 30 26 38 8 M12 20 V11 M20 22 V12 M28 19 V11","M4 20 C10 28 30 28 38 18 H6 M14 19 V5 L24 17 H14 M27 18 V9 L34 17","M3 18 C8 29 32 29 39 16 L33 18 H8 L6 12 Z M14 17 V4 M9 6 H19 M8 12 H20 M27 17 V6 M23 8 H31 M22 13 H32","M3 18 C10 25 32 25 40 14 L34 17 H4 M8 21 L5 29 M15 23 L12 31 M22 23 L19 31 M29 21 L26 29 M20 16 V5 L30 15"};
    if(extras&1)ink("收图纸","M6 6 H24 V28 H6 Z M10 11 H14 V15 H10 Z M17 20 H20 V24 H17 Z M10 20 H13 M37 17 H27 M32 11 L26 17 L32 23",false,[=]{asks=2;});if(extras&2)ink("原来的船","M6 18 H32 L28 27 H11 Z M19 18 V6 L28 14 H19 M34 13 C38 6 32 2 27 4 M30 1 L26 4 L30 8",false,[=]{asks=3;});if(extras)bar();note("从哪条\n捏起");{Plan p;if(home_.size()&&read(home_,p))ink(p.name,"M3 19 C8 29 32 29 39 17 L33 19 H8 L5 14 Z M20 17 V3 M12 6 H28 M11 12 H29 M13 6 L11 12 M27 6 L29 12",false,[=]{swap(p);});}for(int i=0;i<STARTERS;i++)ink(starterName(i),D[i],false,[=]{swap(starter(i));});lay(a);return;}
    if(mixing){note(striping==1?"条纹颜色":striping==2?"火光颜色":striping==3?"灯的颜色":allOver?"整条船":partName(part));const uint32_t k=*pot();a.push_back({"","",BENCH_DYE,false,0,k,0,nullptr});
      ink("好了","M9 18 L18 27 L34 8",false,[=]{auto *s=this;s->mixing=false;s->striping=0;s->fill();});lay(a);return;}
  auto &h=plan.hull;
  if(page==P_BONES){
    const float nose=h.half[RIBS-1]/std::max(.1f,h.half[RIBS-2]);auto bow=[&](std::string t,std::string d,float f,bool on){ink(t,d,on,[=]{auto *s=this;auto &q=s->plan.hull;q.half[RIBS-1]=std::max(.12f,q.half[RIBS-2]*f);s->commit();});};bow("尖头","M4 7 C16 7 30 11 38 17 C30 23 16 27 4 27",0,nose<.12f);bow("圆头","M4 6 H20 C32 6 37 11 37 17 C37 23 32 28 20 28 H4",.42f,nose>=.12f&&nose<.6f);bow("平头","M4 6 H32 C35 6 36 8 36 11 V23 C36 26 35 28 32 28 H4",.82f,nose>=.6f);
    const float tail=h.half[0]/std::max(.1f,h.half[1]);auto st=[&](std::string t,std::string d,float f,bool on){ink(t,d,on,[=]{auto *s=this;auto &q=s->plan.hull;q.half[0]=std::max(.12f,q.half[1]*f);s->commit();});};st("方尾","M38 7 H10 L7 12 V22 L10 27 H38",.80f,tail>.3f);st("尖尾","M38 7 C24 7 12 11 4 17 C12 23 24 27 38 27",0,tail<=.3f);bar();
    static const char *const T2[]={"单条船","双体","三体"},*const D2[]={"M6 12 H36 C34 22 28 27 21 27 C14 27 8 22 6 12 Z","M4 9 H38 V14 H4 Z M6 14 C6 24 8 28 11 28 C14 28 16 24 16 14 M26 14 C26 24 28 28 31 28 C34 28 36 24 36 14","M13 10 H29 C28 22 25 27 21 27 C17 27 14 22 13 10 Z M13 13 H5 M29 13 H37 M3 13 C3 20 4 23 6 23 C8 23 9 20 9 13 M33 13 C33 20 34 23 36 23 C38 23 39 20 39 13"};for(int i=0;i<3;i++)ink(T2[i],D2[i],h.twin.kind==i,[=]{auto *s=this;s->plan.hull.twin.kind=i;s->follow=true;s->commit();});if(h.twin.kind)for(float f:{1.15f,.87f})ink(f>1?"边船大些":"边船小些",f>1?"M21 8 V26 M12 17 H30":"M12 17 H30",false,[=]{auto *s=this;s->plan.hull.twin.size*=f;s->commit();});bar();
    ink(skinned?"露骨架":"蒙木板",skinned?"M6 6 C6 20 14 28 21 28 C28 28 36 20 36 6 M12 6 C12 18 16 25 21 25 M30 6 C30 18 26 25 21 25":"M4 9 H38 M4 17 H38 M4 25 H38 M14 9 V17 M27 17 V25",false,[=]{auto *s=this;s->skinned=!s->skinned;if(!s->skinned)s->planks=1-.001f;s->planksTo=s->skinned;s->order();s->fill();});
    if(skinned){bar();mats(plan.look.hull,[=](Bench *s,Mat m){s->plan.look.hull=m;});bar();ink("包铁甲","M6 8 H36 V26 H6 Z M16 8 V26 M26 8 V26 M6 17 H36",plan.look.plate,[=]{auto *s=this;s->plan.look.plate=!s->plan.look.plate;s->commit();});}
    bar();const float beam=2**std::max_element(h.half,h.half+RIBS);note(fmt("长 %.0f 米　宽 %.1f 米\n吃水 %.1f 米",h.length,beam,h.depth+(near?near->sink*near->metre:0)));
  }
  if(page==P_SAILS){
    Mast *m=mast<int(plan.masts.size())?&plan.masts[mast]:nullptr;
    ink("加桅杆","M16 4 V31 M8 10 H24 M31 8 V18 M26 13 H36",false,[=]{auto *s=this;auto &M=s->plan.masts;if(M.size()>=6){s->say("六根桅到顶了");return;}float best=0,at=.5f;std::vector<float> e{.02f};for(auto &q:M)e.push_back(q.t);e.push_back(.96f);for(size_t i=1;i<e.size();i++)if(e[i]-e[i-1]>best)best=e[i]-e[i-1],at=(e[i]+e[i-1])/2;if(best<.18f){s->say("甲板上挤不下了，先把船拉长");return;}Mast n;n.t=at;n.height=s->plan.hull.length*.72f;n.tiers=s->plan.hull.length>30?3:2;s->plan.sails=true;M.push_back(n);tidy(s->plan);for(size_t i=0;i<M.size();i++)if(fabsf(M[i].t-at)<.001f)s->mast=int(i);s->commit();});
    if(m){ink("横帆","M21 3 V31 M8 8 H34 M10 8 C9 16 9 20 11 25 H31 C33 20 33 16 32 8",m->rig==0,[=]{auto *s=this;s->plan.masts[s->mast].rig=0;s->commit();});ink("三角帆","M23 3 V31 M12 4 L35 24 M12 4 C8 12 6 20 5 28 L35 24",m->rig==1,[=]{auto *s=this;s->plan.masts[s->mast].rig=1;s->commit();});
      ink("硬帆","M24 3 V31 M8 7 L32 4 V27 L6 29 Z M8 14 L32 11 M7 21 L32 19",m->rig==2,[=]{auto *s=this;s->plan.masts[s->mast].rig=2;s->commit();});ink("扇帆","M21 30 L4 14 C10 4 32 4 38 14 Z M21 30 L13 7 M21 30 V5 M21 30 L29 7",m->rig==3,[=]{auto *s=this;s->plan.masts[s->mast].rig=3;s->commit();});ink("蝠翼帆","M21 30 L3 10 C8 13 10 10 12 5 C15 10 19 10 21 8 C23 10 27 10 30 5 C32 10 34 13 39 10 Z M21 30 L12 5 M21 30 L30 5",m->rig==4,[=]{auto *s=this;s->plan.masts[s->mast].rig=4;s->commit();});
      if(!m->rig){static const char *const n[]={"","一层帆","两层帆","三层帆","四层帆"};const int t=m->tiers;ink(n[t],"M21 3 V31 M14 6 H28 M11 14 H31 M8 23 H34",false,[=]{auto *s=this;auto &q=s->plan.masts[s->mast];q.tiers=q.tiers%4+1;s->commit();});}
      ink("拿掉","M12 8 L30 26 M30 8 L12 26",false,[=]{auto *s=this;auto &M=s->plan.masts;M.erase(M.begin()+s->mast);s->mast=std::max(0,s->mast-1);s->commit();});}
    bar();ink(plan.sprit.length>=1?"去斜桅":"加斜桅","M4 28 H18 L38 8",plan.sprit.length>=1,[=]{auto *s=this;auto &q=s->plan.sprit;if(q.length>=1)q.length=0;else q.length=s->plan.hull.length*.26f,q.angle=24;s->commit();});if(plan.sprit.length>=1){const int j=plan.sprit.jibs;ink(fmt("船头帆 %d",j),"M6 28 L34 4 M10 25 L31 7 C30 14 30 20 28 26 Z",false,[=]{auto *s=this;auto &q=s->plan.sprit;q.jibs=(q.jibs+1)%4;s->commit();});}
    bar();ink("画帆","M6 5 H30 V29 H6 Z M12 22 C13 14 17 11 20 15 C23 19 20 22 17 20 M24 18 L37 5",plan.art.marks.size()>0,[=]{openEasel();});const float rag=plan.look.rag;ink(rag<.2f?"帆完好":rag<.7f?"帆有点破":"帆破透了","M8 5 H34 V22 L29 28 L26 22 L20 30 L16 23 L11 27 L8 21 Z M17 11 C20 9 25 11 23 15 C20 17 16 15 17 11 Z",rag>.2f,[=]{auto *s=this;auto &q=s->plan.look.rag;q=q<.2f?.45f:q<.7f?1:0;s->commit();});
    bar();const struct{const char *n;uint32_t a,b;int k;} C[]={{"白帆",0xece0c8,0,0},{"旧帆",0xcdb48a,0,0},{"红帆",0xa23a28,0,0},{"黑帆",0x37322e,0,0},{"红条",0xefe6d2,0xa8301f,7},{"蓝条",0xefe6d2,0x274a72,7},{"金条",0xefe6d2,0xc08a2c,7}};for(auto &c:C){const auto q=c;chip(c.n,cloth(c.a,c.b,c.k),plan.look.sail==c.a&&plan.look.stripe*(plan.look.stripes>0)==c.b,[=]{auto *s=this;s->plan.look.sail=q.a;s->plan.look.stripe=q.b;s->plan.look.stripes=q.k;s->commit();});}
    const uint32_t F[]={0xa8301f,0x274a72,0x2f5c49,0xc89a34,0xe6dcc4,0x25201c};int k=0;for(int i=0;i<6;i++)if(F[i]==plan.look.flag)k=i;const uint32_t nf=F[(k+1)%6];chip("旗子",cloth(plan.look.flag,0,0),false,[=]{auto *s=this;s->plan.look.flag=nf;s->commit();});}
  if(page==P_POWER){
    static const char *const oar[]={"不划桨","一排桨","两排桨"};for(int i=0;i<3;i++)ink(oar[i],i==0?"M8 26 L32 8 M10 8 L32 26":i==1?"M4 12 H38 M8 12 L5 26 M17 12 L14 26 M26 12 L23 26 M35 12 L32 26":"M4 9 H38 M4 17 H38 M9 9 L4 28 M18 9 L13 28 M27 17 L24 28 M35 17 L32 28",plan.oars.banks==i,[=]{auto *s=this;auto &q=s->plan.oars;q.banks=i;if(i&&q.pairs<6)q.pairs=int(s->plan.hull.length*.45f);s->commit();});
    if(plan.oars.banks)for(int d:{2,-2})ink(d>0?"桨多些":"桨少些",d>0?"M21 8 V26 M12 17 H30":"M12 17 H30",false,[=]{auto *s=this;s->plan.oars.pairs+=d;s->commit();});
    bar();static const char *const wh[]={"不装明轮","两舷明轮","船尾明轮"};for(int i=0;i<3;i++)ink(wh[i],i==0?"M10 8 L32 26 M32 8 L10 26":i==1?"M4 13 H38 C36 22 30 27 21 27 C12 27 6 22 4 13 M21 8 C30 8 30 23 21 23 C12 23 12 8 21 8 M21 8 V23 M13 15 H29":"M16 13 H39 C37 22 33 27 27 27 H18 M10 11 C18 11 18 27 10 27 C2 27 2 11 10 11 M10 11 V27 M3 19 H17",plan.wheel.kind==i,[=]{auto *s=this;s->plan.wheel.kind=i;if(i)s->plan.wheel.size=std::max(s->plan.wheel.size,s->plan.hull.length*.075f);s->commit();});
    bar();ink("加烟囱","M15 30 V10 H25 V30 M13 10 H27 M18 6 C16 2 24 4 28 1 C32 -1 36 3 32 6",false,[=]{auto *s=this;auto &S=s->plan.stacks;if(S.size()>=4){s->say("烟囱最多四根");return;}float at=.45f;for(float t:{.45f,.60f,.32f,.72f,.20f,.85f}){bool ok=true;for(auto &m:s->plan.masts)ok&=fabsf(m.t-t)>.06f;for(auto &c:S)ok&=fabsf(c.t-t)>.06f;if(ok){at=t;break;}}const float L=s->plan.hull.length;Stack c{at,L*.24f,L*.016f,6};if(S.size())c=S.back(),c.t=at;S.push_back(c);s->stk=int(S.size())-1;s->commit();});
    if(stk<int(plan.stacks.size())){for(float f:{1.2f,.83f})ink(f>1?"烟囱粗些":"烟囱细些",f>1?"M12 30 V8 H30 V30 M9 8 H33":"M18 30 V8 H24 V30 M15 8 H27",false,[=]{auto *s=this;s->plan.stacks[s->stk].wide*=f;s->commit();});ink("拆烟囱","M12 8 L30 26 M30 8 L12 26",false,[=]{auto *s=this;auto &S=s->plan.stacks;S.erase(S.begin()+s->stk);s->stk=std::max(0,s->stk-1);s->commit();});}
    bar();for(int k:{0,1})ink(k?"加鳍":"加翅膀",k?"M4 24 C14 22 18 12 34 8 C28 16 30 20 38 26 Z":"M4 28 C6 14 16 6 38 4 C32 9 32 13 34 17 C28 15 25 18 25 22 C19 20 16 23 15 27 C11 25 7 26 4 28 Z",false,[=]{auto *s=this;auto &W=s->plan.wings;if(W.size()>=4){s->say("翅膀和鳍最多四对");return;}const float L=s->plan.hull.length;float t=k?.24f:.58f;for(auto &q:W)if(q.kind==k&&fabsf(q.t-t)<.1f)t=k?.70f:.30f;W.push_back(k?Wing{t,.1f,L*.20f,.7f,1}:Wing{t,.95f,L*.46f,.45f,0});s->wng=int(W.size())-1;s->commit();});
    if(wng<int(plan.wings.size()))ink(plan.wings[wng].kind?"拆鳍":"拆翅膀","M12 8 L30 26 M30 8 L12 26",false,[=]{auto *s=this;auto &W=s->plan.wings;W.erase(W.begin()+s->wng);s->wng=std::max(0,s->wng-1);s->commit();});}
  if(page==P_LIGHT){
    static const char *const N[]={"火把","喷火","冒烟","流萤","拖光"},*const D[]={"M21 31 V20 M15 20 H27 M21 18 C13 14 18 9 21 3 C24 9 29 14 21 18 Z","M4 17 L14 13 V21 Z M16 17 C22 6 30 12 38 6 C34 13 40 17 36 20 C38 25 30 24 26 26 C22 26 18 22 16 17 Z","M12 28 C6 28 5 21 11 20 C9 13 18 11 20 16 C22 8 33 10 31 18 C38 19 36 28 30 28 Z","M12 10 H12.5 M24 6 H24.5 M32 14 H32.5 M9 21 H9.5 M21 17 H21.5 M30 25 H30.5 M17 28 H17.5","M36 17 C28 9 20 25 4 15 M36 21 C28 14 20 29 8 22"};
    for(int i=0;i<5;i++)ink(N[i],D[i],lighting==i,[=]{auto *s=this;s->lighting=s->lighting==i?-1:i;s->fill();if(s->lighting>=0)s->say("点船上一处，就在那儿点着");});
    if(flr<int(plan.flares.size())){bar();const auto &f=plan.flares[flr];note(fmt("这处%",N[f.kind]));for(float g:{1.25f,.8f})ink(g>1?"大些":"小些",g>1?"M21 8 V26 M12 17 H30":"M12 17 H30",false,[=]{auto *s=this;s->plan.flares[s->flr].size*=g;s->commit();});
      if(f.kind==1)ink("换个朝向","M8 12 H32 L26 6 M34 22 H10 L16 28",false,[=]{auto *s=this;auto &q=s->plan.flares[s->flr];if(q.dx>.7f)q.dx=0,q.dy=1,q.dz=0;else if(q.dy>.7f)q.dx=0,q.dy=.12f,q.dz=q.z<0?-1:1;else if(fabsf(q.dz)>.7f)q.dx=-1,q.dy=.06f,q.dz=0;else q.dx=1,q.dy=.06f,q.dz=0;s->commit();});
      ink("灭掉","M12 8 L30 26 M30 8 L12 26",false,[=]{auto *s=this;auto &F=s->plan.flares;F.erase(F.begin()+s->flr);s->flr=std::max(0,s->flr-1);s->commit();});
      chip("自己调色",Dab{BENCH_RAINBOW},false,[=]{auto *s=this;s->striping=2;s->tint();});for(uint32_t c:{0xff8a2au,0xff3a1au,0x40d0ffu,0x40ff90u,0xb060ffu,0xffe080u,0x4a4642u}){chip(c==0xff8a2a?"火橙":c==0xff3a1a?"赤红":c==0x40d0ff?"冰蓝":c==0x40ff90?"鬼绿":c==0xb060ff?"妖紫":c==0xffe080?"暖金":"烟黑",cloth(c,0,0),f.ink==c,[=]{auto *s=this;s->plan.flares[s->flr].ink=c;s->commit();});}}
    bar();note("船尾灯\n什么颜色");chip("自己调色",Dab{BENCH_RAINBOW},false,[=]{auto *s=this;s->striping=3;s->tint();});for(uint32_t c:{0xffb347u,0xff5038u,0x50b8ffu,0x50ff90u,0xc070ffu}){chip(c==0xffb347?"暖黄":c==0xff5038?"红灯":c==0x50b8ff?"蓝灯":c==0x50ff90?"绿灯":"紫灯",cloth(c,0,0),plan.look.glow==c,[=]{auto *s=this;s->plan.look.glow=c;s->commit();});}}
  if(page==P_HOUSE){
    Cabin *c=cabin<int(plan.cabins.size())?&plan.cabins[cabin]:nullptr;const struct{const char *n,*d;float a,b;} N[]={{"加尾楼","M4 28 V8 H18 V16 H24 V28 M2 28 H40",0,.26f},{"加中舱","M12 28 V14 H30 V28 M2 28 H40",.40f,.56f},{"加艏楼","M18 28 V16 H24 V9 H38 V28 M2 28 H40",.78f,.97f}};for(auto &n:N){const float x=n.a,y=n.b;ink(n.n,n.d,false,[=]{auto *s=this;auto &K=s->plan.cabins;if(K.size()>=5){s->say("船楼最多五座");return;}Cabin q;q.t0=x;q.t1=y;if(x>.3f&&x<.7f)q.wide=.62f;if(K.size())q.mat=K.back().mat,q.trim=K.back().trim;for(auto &o:K)if(o.t0<q.t1-.02f&&o.t1>q.t0+.02f){s->say("这儿已经有一座了，先挪开或拿掉");return;}K.push_back(q);s->cabin=int(K.size())-1;s->commit();});}
    if(c){ink("拿掉","M12 8 L30 26 M30 8 L12 26",false,[=]{auto *s=this;auto &K=s->plan.cabins;K.erase(K.begin()+s->cabin);s->cabin=std::max(0,s->cabin-1);s->commit();});bar();
      static const char *const R[]={"平顶","坡顶","翘檐"},*const D[]={"M6 12 H36 M8 12 V28 M34 12 V28 M6 7 V12 M16 7 V12 M26 7 V12 M36 7 V12","M4 17 L21 5 L38 17 M9 17 V28 M33 17 V28","M2 11 C10 17 15 11 21 4 C27 11 32 17 40 11 M9 17 V28 M33 17 V28"};for(int i=0;i<3;i++)ink(R[i],D[i],c->roof==i,[=]{auto *s=this;s->plan.cabins[s->cabin].roof=i;s->commit();});
      static const char *const W[]={"没窗","少窗","多窗"};const int n=c->windows;ink(W[n],"M10 28 V14 C10 6 32 6 32 14 V28 Z M21 8 V28 M10 18 H32",false,[=]{auto *s=this;auto &q=s->plan.cabins[s->cabin];q.windows=(q.windows+1)%3;s->commit();});
      if(c->t0>.02f||c->wide<.93f)ink(c->wide>.93f?"贴船边":"留过道",c->wide>.93f?"M8 8 H34 V28 H8 Z":"M4 28 V20 M38 28 V20 M13 8 H29 V28 H13 Z",false,[=]{auto *s=this;auto &q=s->plan.cabins[s->cabin];q.wide=q.wide>.93f?.62f:1;s->commit();});
      bar();mats(c->mat,[=](Bench *s,Mat m){s->plan.cabins[s->cabin].mat=m;});}
  }
  if(page==P_CLAY){
    Clay *c=lump<int(plan.clay.size())?&plan.clay[lump]:nullptr;ink("划一条","M5 26 C12 6 20 30 27 14 C30 8 34 8 38 6",drawing,[=]{auto *s=this;s->drawing=!s->drawing;if(s->drawing)s->say("手指在船上划一道，可以划到船外面去");s->fill();});
    const struct{const char *n,*d;} S[]={{"长颈","M4 30 C14 28 20 20 22 12 C23 6 30 4 37 9"},{"撞角","M4 12 L38 17 L4 23 Z"},{"卷尾","M4 28 C16 28 26 24 28 14 C29 6 18 4 17 11 C17 15 22 16 23 12"},{"高尾","M6 30 C16 26 14 12 24 4 C32 2 36 8 32 13"}};for(int i=0;i<4;i++)ink(S[i].n,S[i].d,false,[=]{seed(i);});
    if(c){bar();ink("接长","M4 17 H26 M32 10 V24 M25 17 H39",false,[=]{auto *s=this;auto &q=s->plan.clay[s->lump];if(q.at.size()>=24||q.at.size()<1)return;const auto z=q.at.back(),y=q.at.size()>1?q.at[q.at.size()-2]:Lump{z.x-1,z.y,z.z,z.r};q.at.push_back({2*z.x-y.x,2*z.y-y.y+.1f,q.mirror&&z.z<.05f?0:2*z.z-y.z,z.r*.8f});s->bead=int(q.at.size())-1;s->commit();});ink("去一点","M10 17 H32",false,[=]{auto *s=this;auto &q=s->plan.clay[s->lump];if(q.at.size()>2&&s->bead<int(q.at.size()))q.at.erase(q.at.begin()+s->bead),s->bead=std::min(s->bead,int(q.at.size())-1);s->commit();});for(float f:{1.18f,.85f})ink(f>1?"粗些":"细些",f>1?"M5 17 C14 6 28 6 37 17 C28 28 14 28 5 17 Z":"M5 17 C14 13 28 13 37 17 C28 21 14 21 5 17 Z",false,[=]{auto *s=this;auto &q=s->plan.clay[s->lump];if(s->bead<int(q.at.size()))q.at[s->bead].r*=f;s->commit();});
      ink("对称","M21 4 V30 M15 9 L7 17 L15 25 M27 9 L35 17 L27 25",c->mirror,[=]{auto *s=this;auto &q=s->plan.clay[s->lump];q.mirror=!q.mirror;if(q.mirror)for(auto &l:q.at)l.z=fabsf(l.z);s->commit();});ink("拿掉","M12 8 L30 26 M30 8 L12 26",false,[=]{auto *s=this;auto &q=s->plan.clay;q.erase(q.begin()+s->lump);s->lump=std::max(0,s->lump-1);s->bead=0;s->commit();});bar();
      static const char *const P[]={"光面","鳞片","竖槽","绳纹"},*const D[]={"M8 17 H34","M6 11 C6 18 16 18 16 11 C16 18 26 18 26 11 C26 18 36 18 36 11 M11 19 C11 26 21 26 21 19 C21 26 31 26 31 19","M9 6 V28 M17 6 V28 M25 6 V28 M33 6 V28","M4 22 L14 12 M12 24 L22 12 M20 24 L30 12 M28 24 L38 14"};for(int i=0;i<4;i++)ink(P[i],D[i],c->pattern==i,[=]{auto *s=this;s->plan.clay[s->lump].pattern=i;s->commit();});bar();mats(c->mat,[=](Bench *s,Mat m){s->plan.clay[s->lump].mat=m;});}
    bar();const float g=plan.look.gilt;ink(g>.6f?"金饰多":g>.2f?"金饰少":"没金饰","M21 5 L25 14 L35 15 L27 21 L30 30 L21 25 L12 30 L15 21 L7 15 L17 14 Z",g>.2f,[=]{auto *s=this;auto &q=s->plan.look.gilt;q=q>.6f?0:q>.2f?.7f:.4f;s->commit();});}
  if(page==P_GUNS){
    ink("加一排","M4 11 H38 M4 23 H38 M8 14 H13 V20 H8 Z M18 14 H23 V20 H18 Z M28 14 H33 V20 H28 Z",false,[=]{auto *s=this;s->addRow();});ink("船头炮","M4 26 H22 C30 24 34 14 36 6 M22 14 H34 M22 18 H33",false,[=]{auto *s=this;s->ends(1);});ink("船尾炮","M38 26 H16 L9 8 M8 14 H20 M9 18 H20",false,[=]{auto *s=this;s->ends(2);});bar();
    static const char *const Z[]={"小炮","中炮","重炮"};int cnt[3]={};for(auto &q:plan.ports)cnt[q.size]++;const int big=int(std::max_element(cnt,cnt+3)-cnt);for(int i=0;i<3;i++)ink(Z[i],i==0?"M10 15 H32 V19 H10 Z":i==1?"M8 13 H34 V21 H8 Z":"M5 10 H37 V24 H5 Z M31 10 V24",plan.ports.size()&&big==i,[=]{auto *s=this;for(auto &q:s->plan.ports)q.size=i;s->commit();});bar();ink("全拿掉","M12 8 L30 26 M30 8 L12 26",false,[=]{auto *s=this;s->plan.ports.clear();s->commit();});bar();
    int n=0;for(auto &q:plan.ports)n+=q.face?1:2;note(fmt("共 %d 门炮\n点船身，在那儿开一个炮口",n));}
  if(page==P_SKIN){
    if(part>=HOUSE0&&!matOf(plan,part))part=HULL;
    ink("整条船","M3 22 L7 29 H33 L39 20 H5 M14 20 V6 M26 20 V4 M9 9 H19 M20 8 H32",allOver,[=]{auto *s=this;s->allOver=!s->allOver;s->fill();});ink("换一处","M8 12 H32 L26 6 M34 22 H10 L16 28",false,[=]{auto *s=this;s->allOver=false;auto has=[&](int q){for(auto x:s->near->who)if(x==q)return true;return false;};for(int i=0;i<PARTS;i++){s->part=(s->part+1)%PARTS;if(has(s->part))break;}s->fill();s->say(partName(s->part));});
    note(allOver?"整条船\n用什么造":fmt("%s\n点船上别处就换别处",partName(part)));const uint32_t *c=inkOf(plan,part);const Mat *now=matOf(plan,part);
    if(allOver||now){const bool mine=!allOver&&*now==PAINT;chip("自己调色",mine?cloth(*c,0,0):Dab{BENCH_RAINBOW},mine,[=]{tint();});mats(allOver?MATS:*now,[=](Bench *s,Mat m){if(s->allOver)dressAll(s->plan,m,0);else *matOf(s->plan,s->part)=m;});}
    else{chip("自己调色",Dab{BENCH_RAINBOW},false,[=]{tint();});const struct{const char *n;uint32_t c;} C[]={{"白",0xece0c8},{"旧白",0xcdb48a},{"红",0xa8301f},{"橙",0xc8702a},{"金黄",0xc89a34},{"绿",0x2f5c49},{"蓝",0x274a72},{"紫",0x5a3a78},{"粉",0xd08a96},{"黑",0x25201c}};for(auto &k:C){const uint32_t v=k.c;chip(k.n,cloth(v,0,0),*c==v,[=]{auto *s=this;*inkOf(s->plan,s->part)=v;s->commit();});}
      if(part==SAIL){bar();const int n=plan.look.stripes;ink(n?"去条纹":"加条纹","M8 6 H34 V28 H8 Z M14 6 V28 M21 6 V28 M28 6 V28",n>0,[=]{auto *s=this;auto &k=s->plan.look;k.stripes=k.stripes?0:7;s->commit();});if(n){chip("条纹颜色",cloth(plan.look.stripe,0,0),false,[=]{auto *s=this;s->striping=1;s->tint();});ink("多几条","M21 8 V26 M12 17 H30",false,[=]{auto *s=this;auto &k=s->plan.look.stripes;k=k>=13?3:k+2;s->commit();});}}}}
  lay(a);
}

uint32_t* pot(){return striping==1?&plan.look.stripe:striping==2&&flr<int(plan.flares.size())?&plan.flares[flr].ink:striping==3?&plan.look.glow:inkOf(plan,allOver?HULL:part);}
void tint(){mixing=true;fill();}

void fillEasel(){
  std::vector<Item> a;auto ink=[&](std::string t,std::string d,bool on,std::function<void()> f){a.push_back({t,d,BENCH_ICON,on,0,0,0,f});};auto bar=[&]{a.push_back({"","",BENCH_BAR});};const int k=tool;
  ink("画好了","M9 18 L18 27 L34 8",false,[=]{shut();});ink("笔","M8 28 L12 18 L28 4 L34 10 L18 24 Z M24 8 L30 14",k==0,[=]{auto *s=this;s->tool=0;s->fill();});const float v=thickPen;ink(v<.03f?"细笔":v<.08f?"中笔":"粗笔",v<.03f?"M6 17 H36":v<.08f?"M6 15 H36 V19 H6 Z":"M6 11 H36 V23 H6 Z",false,[=]{auto *s=this;s->thickPen=s->thickPen<.03f?.05f:s->thickPen<.08f?.11f:.018f;if(s->tool>1)s->tool=0;s->fill();});
  ink("橡皮","M6 22 L20 8 L34 18 L24 28 H12 Z M14 14 L28 24",k==1,[=]{auto *s=this;s->tool=1;s->fill();});ink("写字","M8 8 H34 M21 8 V28 M14 28 H28",k==3,[=]{asks=1;});ink("对称","M21 4 V30 M15 9 L7 17 L15 25 M27 9 L35 17 L27 25",twin,[=]{auto *s=this;s->twin=!s->twin;s->fill();});bar();
  for(int i=0;i<STAMP;i++){a.push_back({STAMPS[i],"",BENCH_STAMP,k==2&&word==STAMPS[i],i,0,0,[=]{auto *s=this;s->tool=2;s->word=STAMPS[i];s->fill();s->say("点一下印上去，往外拖就变大");}});}bar();
  static const char *const M[]={"每帆一幅","每帆铺满","整桅拼一幅"};ink(M[plan.art.mode],"M7 6 H35 V28 H7 Z M7 17 H35 M21 6 V28",false,[=]{auto *s=this;s->plan.art.mode=(s->plan.art.mode+1)%3;s->commit();});ink("旗上也画","M10 4 V31 M10 6 H34 L28 13 L34 20 H10",plan.art.flag,[=]{auto *s=this;s->plan.art.flag=!s->plan.art.flag;s->commit();});const bool only=onlyMain(plan);ink(only?"每面都画":"只画主帆",only?"M4 8 H14 V26 H4 Z M17 6 H28 V26 H17 Z M31 8 H40 V26 H31 Z M9 12 V20 M22.5 11 V20 M35.5 12 V20":"M4 8 H14 V26 H4 Z M17 6 H28 V26 H17 Z M31 8 H40 V26 H31 Z M22.5 11 V20 M19 15.5 H26",false,[=]{auto *s=this;artOn(s->plan,only);s->commit();});a.push_back({"点船上的帆，\n一面面开关","",BENCH_NOTE});ink("全擦掉","M12 8 L30 26 M30 8 L12 26",false,[=]{auto *s=this;s->plan.art.marks.clear();s->commit();});lay(a);}

void addRow(){auto &P=plan.ports;const auto &h=plan.hull;for(float v:{.34f,.68f,.50f,.18f,.84f}){bool free=true;for(auto &q:P)if(!q.face&&fabsf(q.v-v)<.24f)free=false;if(!free)continue;int n=std::clamp(int(h.length*.62f/2.5f),3,16);if(P.size()+n>90)break;const int z=P.size()?P.back().size:1;for(int i=0;i<n;i++)P.push_back({0,.19f+.62f*(i+(v>.5f?.5f:0))/n,v,z});commit();return;}say("船舷上排不下了，把船加高一点");}

void ends(int f){auto &P=plan.ports;for(float v:{.45f,.82f,.14f}){bool free=true;for(auto &q:P)if(q.face==f&&fabsf(q.v-v)<.24f)free=false;if(!free)continue;for(float t:{-.55f,.55f})P.push_back({f,t,v,1});eyeTo.turn=f==1?-1.05f:1.05f;commit();return;}say(f==1?"船头开满了":"船尾开满了");}

  // ---------- 画帆 ----------
  CGRect clothAt()const{const double side=TALL-22;return CGRectMake(std::max(14.f,edge.load()),11,side,side);}
  void openEasel(){easel=true;tool=0;const uint32_t s=plan.look.sail;pen=(s>>16&255)*3+(s>>8&255)*6+(s&255)<1100?0xece0c8:0x25201c;follow=false;const double x1=CGRectGetMaxX(clothAt())+14,w=view_.width-x1-14;
    eyeTo.turn=roundf((eyeTo.turn+1.02f)/(2*float(M_PI)))*2*float(M_PI)-1.02f;eyeTo.lift=.07f;eyeTo.raise=.05f;eyeTo.far=stage->fit(eyeTo.turn)*1.10f;const float k=eyeTo.far/near->metre/(1.015f*view_.height),d=float(x1+w/2-view_.width/2)*k;eyeTo.x=-cosf(eyeTo.turn)*d;eyeTo.z=sinf(eyeTo.turn)*d;eyeTo.y=(near->height+near->form[4])*.5f-1.2f/near->metre;stir=3;fill();}
  void shut(){easel=false;follow=true;eyeTo.x=eyeTo.z=0;look(page);stir=3;fill();}
  std::vector<Stroke> both()const{std::vector<Stroke> v{line};if(twin&&line.kind<3){Stroke m=line;for(auto &q:m.at)q.first=1-q.first;if(line.kind==2&&fabsf(line.at[0].first-.5f)<.06f)v[0].at[0].first=.5f;else v.push_back(m);}return v;}
  bool brim=false;                                                            // 这一笔走到半路放不下了：停在那儿，后头的不跟
  bool holds(size_t least=1)const{Stroke l=line;if(l.kind<2)l.at=thin(l.at),l.at.resize(std::max(l.at.size(),least));std::vector<Stroke> v{l};if(twin&&l.kind<3)v.push_back(l);return roomy(plan.art,v);}
  void full(){brim=true;say("这面帆画满了，撤回或全擦掉才能再画");}
  void ink(CGPoint p,int kind){                                              // 笔落、走、起
    const CGRect r=clothAt();const std::pair<float,float> q{float((p.x-r.origin.x)/r.size.width),float((p.y-r.origin.y)/r.size.height)};
    if(kind==1){if(!CGRectContainsPoint(CGRectInset(r,-8,-8),p)||(tool>1&&word.empty()))return;line=Stroke{};line.kind=tool;line.ink=pen;line.wide=tool==2?.36f:tool==3?.30f:thickPen*(tool==1?1.6f:1);if(tool>1)line.word=word;line.at={q};lineAt=p;brim=false;if(!holds(6)){full();return;}lining=true;}
    else if(!lining)return;else if(kind==2){if(brim){}else if(tool>1){const double d=hypot(p.x-lineAt.x,p.y-lineAt.y)/r.size.width;if(d>.03)line.wide=std::clamp(float(d*2),.08f,1.2f);}else{const auto l=line.at.back();if(hypotf(q.first-l.first,q.second-l.second)>.010f){if(line.at.size()>=158)brim=true,say("这一笔够长了，抬手接着画");else{line.at.push_back(q);if(!holds())line.at.pop_back(),full();}}}}
    else{lining=false;if(kind==3){if(line.kind<2)line.at=thin(line.at);const auto v=both();if(!roomy(plan.art,v))full();else{for(auto &s:v)plan.art.marks.push_back(s);commit();}}}
    seq++;stir=std::max(stir,.3);}
  // 画着帆的时候点船上哪面帆，那面就画上或不画（内测 某位玩家“徽画在哪几面帆”）
  bool flipping=false;
  void flip(CGPoint p){
    V3 q;const int id=strike(p,&q);if(id<0||3*id>=int(near->i.size()))return;const auto &v=near->v[near->i[3*id]];if(v.shade>>28!=1)return;const int k=int(floorf((v.v+3.5f)/8));if(k<0||k>=int(near->sails.size()))return;
    const auto o=near->sails[k];int *bare=o.mast==-1?&plan.sprit.bare:o.mast>=0&&o.mast<int(plan.masts.size())?&plan.masts[o.mast].bare:nullptr;if(!bare)return;*bare^=1<<o.tier;commit();say(*bare>>o.tier&1?"这面帆不画了":"这面帆画上了");}
  // ---------- 换步 ----------
  void swap(Plan p){swaps++;tidy(p);past.push_back(kept);ahead.clear();plan=p;kept=write(p);picking=false;mast=cabin=lump=bead=stk=wng=flr=0;skinned=true;planks=planksTo=1;follow=true;eyeTo.x=eyeTo.z=0;touchUp();}
  void turnTo(int to){picking=false;if(to<0||to>=P_SEA||to==page)return;if(to!=P_BONES)skinned=true,planks=planksTo=1;held=-1;drawing=mixing=false;striping=0;lighting=-1;if(easel)shut();page=to;follow=true;eyeTo.x=eyeTo.z=0;look(to);stir=3;touchUp();}
  // ---------- 每一张 ----------
  void hang(){                                                              // 把手跟着船走
    collect();std::vector<Stud> k;for(size_t i=0;i<grips.size();i++){const CGPoint p=spot(grips[i].at);if(hidden(p))continue;k.push_back({float(p.x/view_.width),float(p.y/view_.height),int(i)==held||(grips[i].kind==BEAD&&grips[i].a==lump&&grips[i].b==bead)?1:grips[i].small?2:0});}
    std::vector<std::pair<float,float>> t;for(auto &q:stroke){const CGPoint p=spot(q);t.push_back({float(p.x/view_.width),float(p.y/view_.height)});}stage->marks(k,t);}
  bool hidden(CGPoint p)const{for(auto &r:shields)if(CGRectContainsPoint(CGRectMake(r[0]*view_.width-4,r[1]*view_.height-4,r[2]*view_.width+8,r[3]*view_.height+8),p))return true;return p.x<0||p.y<0||p.x>view_.width||p.y>view_.height;}
  // 小球全摆在上头那排钮和底下那张纸中间：先把船往上挪，挪不下才退远一点。只在镜头自己摆的时候管，玩家推近了、挪过了就不管
  void clear(Eye &e){
    float top=0,low=1;for(auto &r:shields){if(r[1]+r[3]<.5f)top=std::max(top,r[1]+r[3]);else if(r[1]>.5f)low=std::min(low,r[1]);}if(low==1)return;top+=.012f;low-=.012f;const float most=e.far*1.6f;collect();
    for(int i=0;i<5;i++){float a=1,b=0,side=0;stage->aim(e);for(auto &g:grips){const CGPoint p=spot(g.at);if(p.y<-900)continue;const float y=p.y/view_.height;a=std::min(a,y);b=std::max(b,y);side=std::max(side,fabsf(float(p.x/view_.width)-.5f));}if(b<a)break;
      const float big=std::max((b-a)/(low-top),side/.48f);if(big>1&&e.far<most){e.far=std::min(most,e.far*(big+.004f));continue;}if(b>low)e.raise+=b-low;else if(a<top)e.raise-=std::min(top-a,low-b);else break;}
    stage->aim(eye.far>0?eye:e);}
  void beat(double now){
    const double dt=was?std::min(.05,now-was):1/60.;was=now;if(planks!=planksTo){planks+=(planksTo>planks?1:-1)*float(dt)/1.6f;if(fabsf(planks-planksTo)<.02f){planks=planksTo;order();}stir=1;}
    const bool tall=page==P_SAILS||page==P_SKIN||(page==P_POWER&&(plan.wings.size()||plan.stacks.size()));
    if(follow&&held<0){const float f=stage->fit(eyeTo.turn,!tall)*eyeTo.reach;Eye e=eyeTo;e.far=f;e.raise=.075f;e.y=tall?(near->height+near->form[4])*.5f:page==P_HOUSE?std::max(near->form[160+18]+1.5f/near->metre,(near->crown+near->form[4])*.5f):std::max((near->form[160+18]*1.3f+near->form[4])*.5f,(near->crown+near->form[4])*.5f-.6f);clear(e);const float was_=eyeTo.far;eyeTo=e;if(was_>0)eyeTo.far=was_+(e.far-was_)*float(1-exp(-dt*5));}
    const float k=float(1-exp(-dt*11));if(eye.far<=0)eye=eyeTo;float go=0;auto ease=[&](float &a,float b){go+=fabsf(b-a);a+=(b-a)*k;};ease(eye.turn,eyeTo.turn);ease(eye.lift,eyeTo.lift);ease(eye.far,eyeTo.far);ease(eye.x,eyeTo.x);ease(eye.y,eyeTo.y);ease(eye.z,eyeTo.z);ease(eye.raise,eyeTo.raise);if(go>.002f)stir=std::max(stir,.3);
    show.bones=page==P_BONES&&planks<1;show.planks=page==P_BONES?planks:1;show.rest=page!=P_BONES||planks>=1;show.sails=page==P_SAILS||page==P_SKIN;show.lean=0;stir-=dt;}
  // ---------- 手指 ----------
  void down(int id,CGPoint p){
    if(!one){one=id;p1=at0=at1=p;moved=false;if(easel){ink(p,1);flipping=!lining&&CGRectGetMaxX(clothAt())+8<p.x;return;}if(page==P_CLAY&&drawing){stroke.clear();daub(p);return;}
      held=-1;double best=30;for(size_t i=0;i<grips.size();i++){const CGPoint q=spot(grips[i].at);if(hidden(q))continue;const double d=hypot(q.x-p.x,q.y-p.y)+(grips[i].small?8:0);if(d<best)best=d,held=int(i);}
      if(held>=0){const Grip g=grips[held];if(g.kind==MTOP)mast=g.a;if(g.kind==CTOP)cabin=g.a;if(g.kind==STK)stk=g.a;if(g.kind==WNG)wng=g.a;if(g.kind==FLR)flr=g.a;if(g.kind==BEAD){lump=g.a;bead=g.b;}say(hint(g.kind));fill();}stir=2;}
    else if(!two){two=id;p2=p;if(easel)return;if(held>=0&&moved&&grips[held].kind!=BEAD)return;if(held>=0&&grips[held].kind!=BEAD)held=-1;stroke.clear();span=hypot(p1.x-p.x,p1.y-p.y);at1={(p1.x+p.x)/2,(p1.y+p.y)/2};moved=true;}}
  void move(int id,CGPoint q){
    if(id==one)p1=q;else if(id==two)p2=q;else return;stir=std::max(stir,.5);if(easel){if(id==one)ink(q,2);return;}
    if(two){const CGPoint m={(p1.x+p2.x)/2,(p1.y+p2.y)/2};const float s=hypot(p1.x-p2.x,p1.y-p2.y);if(page==P_CLAY&&held>=0&&lump<int(plan.clay.size())&&bead<int(plan.clay[lump].at.size())){plan.clay[lump].at[bead].r*=s/std::max(1.f,span);change();}else slide(m.x-at1.x,m.y-at1.y,s/std::max(1.f,span));span=s;at1=m;return;}
    if(id!=one||(!moved&&hypot(q.x-at0.x,q.y-at0.y)<5))return;const double dx=q.x-at1.x,dy=q.y-at1.y;moved=true;at1=q;if(page==P_CLAY&&drawing){daub(q);return;}if(held>=0){pull(dx,dy,q);return;}
    eyeTo.turn+=dx*.0062;eyeTo.lift=std::clamp(eyeTo.lift+float(dy)*.0032f,-.02f,.62f);}
  void slide(double mx,double my,float big){follow=false;const float f=stage->fit(eye.turn);eyeTo.far=std::clamp(eyeTo.far/std::max(.2f,big),f*.10f,f*1.6f);const float k=eyeTo.far/near->metre/(1.015f*view_.height),dx=mx*k,c=cosf(eye.turn),t=sinf(eye.turn);eyeTo.x=std::clamp(eyeTo.x-c*dx,-22.f,24.f);eyeTo.z=std::clamp(eyeTo.z+t*dx,-9.f,9.f);eyeTo.y=std::clamp(eyeTo.y+float(my)*k,near->form[4],near->height);stir=std::max(stir,.5);}
  void up(int id,CGPoint p,double t,bool lost){
    if(id==two){two=0;at1=p1;return;}if(id!=one)return;if(two){one=two;p1=p2;two=0;at1=p1;return;}one=0;if(easel){ink(p,lost?5:3);if(flipping&&!lost&&hypot(p.x-at0.x,p.y-at0.y)<10)flip(p);flipping=false;return;}
    if(page==P_CLAY&&drawing&&stroke.size()){if(lost)stroke.clear();else mould();}
    else if(held>=0){if(grips.size()>size_t(held)&&grips[held].kind==HATCH&&gunOff&&grips[held].a<int(plan.ports.size()))plan.ports.erase(plan.ports.begin()+grips[held].a);gunOff=false;held=-1;toldAt=now_()-1.4;seq++;commit();}
    else if(!moved&&!lost){const bool twice=t-lifted<.35&&hypot(p.x-liftedAt.x,p.y-liftedAt.y)<24;lifted=twice?0:t;liftedAt=p;tap(p,twice);}held=-1;}
};
static std::recursive_mutex gate;static std::shared_ptr<Bench> bench;static std::atomic<bool> open_{false};
#define HERE std::lock_guard<std::recursive_mutex> lock_(gate);const auto b=bench;
void Bench::kick(){if(busy||made==want)return;busy=true;const int n=want;const Plan p=plan;const Step st=step();const bool hush=held<0;std::weak_ptr<Bench> me=bench;
  dispatch_async(shop,^{auto a=std::make_shared<const Built>(build(p,st,false,false));std::lock_guard<std::recursive_mutex> l(gate);const auto b=me.lock();if(!b||b->gone||!b->stage)return;b->busy=false;b->made=n;const bool first=!b->near;b->near=a;b->stage->ship(a,b->far&&!first?b->far:a);if(first)b->fill();b->stir=2;if(b->want!=n)b->kick();else if(hush)b->finish();});}
void Bench::finish(){if(fineBusy||fineOf==want)return;fineBusy=true;const int n=want;const Plan p=plan;const Step st=step();std::weak_ptr<Bench> me=bench;
  dispatch_async(shop,^{auto a=std::make_shared<const Built>(build(p,st,false,true));std::lock_guard<std::recursive_mutex> l(gate);const auto b=me.lock();if(!b||b->gone||!b->stage)return;b->fineBusy=false;if(b->want==n){b->near=b->far=a;b->fineOf=n;b->stage->ship(a,a);b->stir=2;}else if(b->held<0)b->finish();});}
}
using namespace forge;
extern "C" {
void bench_home(const char *text){std::lock_guard<std::recursive_mutex> l(gate);home_=text?text:"";}
void bench_open(const char *text){Plan p;if((!text||!*text||!read(text,p))&&(home_.empty()||!read(home_,p)))p=starter(2);tidy(p);std::lock_guard<std::recursive_mutex> l(gate);bench=std::make_shared<Bench>();bench->plan=p;bench->kept=write(p);bench->look(P_BONES);bench->want=1;bench->fill();open_=true;}
void bench_close(void){std::shared_ptr<Bench> b;{std::lock_guard<std::recursive_mutex> l(gate);b=std::move(bench);bench.reset();open_=false;if(b)b->gone=true;}if(b&&b->last)[b->last waitUntilCompleted];}
int bench_on(void){return open_;}
char *bench_plan(void){HERE return b?strdup(write(b->plan).c_str()):nullptr;}
int bench_ready(void){HERE return b&&b->page_[b->face]!=nil;}
void bench_pick(void){HERE if(b&&!b->easel){b->picking=!b->picking;b->mixing=false;b->fill();}}
void bench_load(const char *text){HERE Plan p;if(b&&text&&read(text,p))b->swap(p);}
unsigned bench_seq(void){HERE return b?b->seq:0;}
int bench_page(void){HERE return b?b->page:0;}
const char *bench_page_name(int i){static const char *const n[]={"骨架","帆","动力","船楼","装饰","炮口","光火","材质"};return i>=0&&i<BENCH_PAGES?n[i]:"";}
void bench_turn(int page){HERE if(b)b->turnTo(page);}
int bench_items(const BenchItem **to){HERE if(!b)return 0;b->shown.clear();for(auto &i:b->items)b->shown.push_back({i.word.c_str(),i.ink.c_str(),i.kind,i.on,i.n,i.a,i.b});*to=b->shown.data();return int(b->shown.size());}
void bench_hit(int i){HERE if(!b||i<0||i>=int(b->items.size()))return;const auto f=b->items[i].act;if(f)f();b->stir=2;}
static uint32_t dyeAt(double x,double y){x=std::clamp(x,0.,1.);y=std::clamp(y,0.,1.);double h=x/.92,s,v;if(x>.93){s=0;v=1-y;}else{h=std::min(h,.999);s=y<.45?.12+(.88-.12)*y/.45:.88;v=y<.45?1-.08*y/.45:.92-(.92-.10)*(y-.45)/.55;}
  const double c=v*s,q=h*6,m=v-c,z=c*(1-fabs(fmod(q,2)-1));const int k=int(q)%6;const double r=k==0||k==5?c:k==1||k==4?z:0,g=k==1||k==2?c:k==0||k==3?z:0,u=k==3||k==4?c:k==2||k==5?z:0;return uint32_t(lround((r+m)*255))<<16|uint32_t(lround((g+m)*255))<<8|uint32_t(lround((u+m)*255));}
void bench_dye(float x,float y,int done){HERE if(!b)return;const uint32_t c=dyeAt(x,y);if(b->easel){b->pen=c;if(b->tool==1)b->tool=0;b->fill();return;}if(b->striping)*b->pot()=c;else if(b->allOver)dressAll(b->plan,PAINT,c);else{if(Mat *m=matOf(b->plan,b->part))*m=PAINT;*inkOf(b->plan,b->part)=c;}if(done)b->commit();else b->change(),b->seq++;}
uint32_t bench_ink(void){HERE return !b?0:b->easel?b->pen:*b->pot();}
int bench_can(int redo){HERE return b&&(redo?b->ahead:b->past).size();}
void bench_back(int redo){HERE if(b)redo?b->goAhead():b->goBack();}
const char *bench_said(double *age){static thread_local std::string s;HERE if(!b||b->told.empty())return nullptr;s=b->told;if(age)*age=now_()-b->toldAt;return s.c_str();}
void bench_shield(const float (*r)[4],int n){HERE if(!b)return;b->shields.clear();for(int i=0;i<n;i++)b->shields.push_back({r[i][0],r[i][1],r[i][2],r[i][3]});b->stir=std::max(b->stir,.1);}
int bench_touch(int id,int kind,float x,float y,double t){HERE if(!b||!b->near||!b->stage)return 0;id++;const CGPoint p={x*b->view_.width,y*b->view_.height};
  if(kind==1){for(auto &r:b->shields)if(x>=r[0]&&x<r[0]+r[2]&&y>=r[1]&&y<r[1]+r[3])return 0;b->down(id,p);return 1;}
  if(id!=b->one&&id!=b->two)return 0;if(kind==2)b->move(id,p);else if(kind==3||kind==5)b->up(id,p,t,kind==5);return 1;}
void bench_wheel(float turn,float lift,float zoom){HERE if(!b||!b->near||!b->stage)return;b->eyeTo.turn+=turn;b->eyeTo.lift=std::clamp(b->eyeTo.lift+lift,-.02f,.62f);if(zoom!=1&&zoom>0)b->slide(0,0,zoom);b->stir=std::max(b->stir,.5);}
int bench_easel(void){HERE return b&&b->easel;}
int bench_asks(void){HERE const int a=b?b->asks:0;if(b)b->asks=0;return a;}
void bench_edge(float left){edge=left;}
int bench_swaps(void){return swaps;}
void bench_extras(int photo,int plain){const int e=(photo?1:0)|(plain?2:0);if(extras.exchange(e)!=e){HERE if(b&&b->picking)b->fill();}}
char *bench_scan(const char *path){@autoreleasepool{NSData *d=path?[NSData dataWithContentsOfFile:@(path)]:nil;if(!d.length)return nullptr;Plan p;CGImageSourceRef s=CGImageSourceCreateWithData((__bridge CFDataRef)d,nullptr);CGImageRef i=s?CGImageSourceCreateImageAtIndex(s,0,nullptr):nullptr;if(s)CFRelease(s);const bool ok=i&&scan(i,p);if(i)CGImageRelease(i);return ok?strdup(write(p).c_str()):nullptr;}}
int bench_codes(CGImageRef *to,int most){std::vector<std::string> a;int over=0;{HERE if(!b)return 0;a=pack(b->plan,&over);}if(a.empty())return -over;if(int(a.size())>most)return 0;for(size_t i=0;i<a.size();i++)to[i]=code(a[i]);return int(a.size());}
CGImageRef bench_portrait(void){HERE if(!b||!b->near||!b->stage)return nullptr;const int W=b->stage->width(),H=b->stage->height();auto *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:W height:H mipmapped:NO];d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;d.storageMode=MTLStorageModePrivate;
  id<MTLTexture> t=[b->stage->device() newTextureWithDescriptor:d];id<MTLBuffer> back=[b->stage->device() newBufferWithLength:size_t(W)*H*4 options:MTLResourceStorageModeShared];Eye e;e.turn=-.62f;e.lift=.13f;e.reach=.86f;e.y=(b->near->height+b->near->form[4])*.5f;Show s=b->show;s.sea=false;s.bones=0;s.planks=1;s.rest=true;s.sails=1;s.snap=true;
  if(b->last)[b->last waitUntilCompleted];b->stage->marks({},{});id<MTLCommandBuffer> c=b->stage->draw(e,s,0,t,nil,back);[c waitUntilCompleted];b->stir=2;
  CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGContextRef g=CGBitmapContextCreate(back.contents,W,H,8,size_t(W)*4,cs,(CGBitmapInfo)kCGImageAlphaNoneSkipFirst|kCGBitmapByteOrder32Little);CGImageRef i=g?CGBitmapContextCreateImage(g):nullptr;if(g)CGContextRelease(g);CGColorSpaceRelease(cs);return i;}
void bench_word(const char *w){HERE if(!b||!w||!*w)return;b->tool=3;b->word=w;b->fill();b->say("点一下写上去，往外拖就变大");}
void bench_specs(float *m,float *w,float *d,float *t,int *g,int *k){HERE if(!b)return;auto &h=b->plan.hull;*m=h.length;*w=2**std::max_element(h.half,h.half+RIBS);*d=h.depth+(b->near?b->near->sink*b->near->metre:0);*t=b->near?b->near->tons:0;*g=0;for(auto &q:b->plan.ports)*g+=q.face?1:2;*k=int(b->plan.masts.size());}
void bench_icon(CGContextRef c,const BenchItem *i,CGFloat z,int on){
  if(i->kind==BENCH_ICON){CGContextSetLineWidth(c,1.9);CGContextSetLineCap(c,kCGLineCapRound);CGContextSetLineJoin(c,kCGLineJoinRound);line_(c,on?0x8c2f1c:0x5a3a1e);sketch(c,i->ink);CGContextStrokePath(c);return;}
  if(i->kind==BENCH_STAMP){drawStamp(c,i->word,CGRectMake(3,3,z-6,z-6),on?0x8c2f1c:0x4a2f19);return;}
  CGContextSaveGState(c);CGContextAddEllipseInRect(c,CGRectMake(1,1,z-2,z-2));CGContextClip(c);
  if(i->kind==BENCH_MAT)swatch(c,Mat(i->n),z);else if(i->kind==BENCH_CLOTH){fill_(c,i->a);CGContextFillRect(c,CGRectMake(0,0,z,z));if(i->n){fill_(c,i->b);const int m=std::min(i->n,7);for(int k=1;k<m;k+=2)CGContextFillRect(c,CGRectMake(z*k/m,0,z/m,z));}}
  else for(int k=0;k<72;k++){double v[3];hue_(k/72.,.72,.88,v);CGContextSetRGBFillColor(c,v[0],v[1],v[2],1);CGContextMoveToPoint(c,z/2,z/2);CGContextAddArc(c,z/2,z/2,z,k*M_PI/36,(k+1.3)*M_PI/36,0);CGContextFillPath(c);}
  shine_(c,z,{.46,.44},{.5,.5},.56,0,0,0,0,0x140a00,.42,.62);CGContextRestoreGState(c);CGContextSetLineWidth(c,on?2.2:1);line_(c,on?0x8c2f1c:0x5a3c1e,on?1:.55);CGContextStrokeEllipseInRect(c,CGRectMake(1,1,z-2,z-2));
  if(on){CGContextSetLineWidth(c,1.6);CGContextStrokeEllipseInRect(c,CGRectMake(-2,-2,z+4,z+4));}}
// 调色条：横着是颜色，上半往白里调、下半往黑里压，最右一溜是黑白灰。还回眼下的颜色落在哪儿
void bench_ramp(CGContextRef c,CGFloat w,CGFloat h,CGFloat *x,CGFloat *y){
  static CGImageRef m;enum{W=276,H=60};if(!m){NSMutableData *d=[NSMutableData dataWithLength:W*H*4];auto *p=(uint8_t*)d.mutableBytes;for(int j=0;j<H;j++)for(int i=0;i<W;i++,p+=4){const uint32_t k=dyeAt((i+.5)/W,(j+.5)/H);p[0]=k>>16;p[1]=k>>8;p[2]=k;p[3]=255;}CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGDataProviderRef q=CGDataProviderCreateWithCFData((__bridge CFDataRef)d);m=CGImageCreate(W,H,8,32,W*4,s,(CGBitmapInfo)kCGImageAlphaNoneSkipLast,q,nullptr,true,kCGRenderingIntentDefault);CGDataProviderRelease(q);CGColorSpaceRelease(s);}
  CGContextSaveGState(c);CGContextTranslateCTM(c,0,h);CGContextScaleCTM(c,1,-1);CGContextDrawImage(c,CGRectMake(0,0,w,h),m);CGContextRestoreGState(c);line_(c,0x5a3c1e,.7);CGContextSetLineWidth(c,1.4);CGContextStrokeRect(c,CGRectMake(0,0,w,h));
  const uint32_t want=bench_ink();double best=1e9;for(int j=0;j<=20;j++)for(int i=0;i<=60;i++){const uint32_t q=dyeAt(i/60.,j/20.);double e=0;for(int s:{0,8,16}){const double t=int(q>>s&255)-int(want>>s&255);e+=t*t;}if(e<best)best=e,*x=i/60.*w,*y=j/20.*h;}}
int bench_cloth(CGContextRef c,CGRect *at){                 // 画帆的那张布。at 是界面坐标（高 402）里的位置，画的时候原点在布的左上角
  HERE if(!b||!b->easel)return 0;*at=b->clothAt();const CGFloat z=at->size.width;const CGRect r=CGRectMake(0,0,z,z);fill_(c,b->plan.look.sail);CGContextFillRect(c,r);CGContextSaveGState(c);CGContextClipToRect(c,r);
  line_(c,0x6b5535,.10);CGContextSetLineWidth(c,.6);for(int i=1;i<60;i++){CGContextMoveToPoint(c,z*i/60,0);CGContextAddLineToPoint(c,z*i/60,z);CGContextMoveToPoint(c,0,z*i/60);CGContextAddLineToPoint(c,z,z*i/60);}CGContextStrokePath(c);
  Art a=b->plan.art;if(b->lining)for(auto &s:b->both())a.marks.push_back(s);CGContextBeginTransparencyLayer(c,nullptr);draw(c,a,z);CGContextEndTransparencyLayer(c);
  if(b->twin){const CGFloat d[]={6,6};line_(c,0x8c2f1c,.45);CGContextSetLineWidth(c,1);CGContextSetLineDash(c,0,d,2);CGContextMoveToPoint(c,z/2,0);CGContextAddLineToPoint(c,z/2,z);CGContextStrokePath(c);}CGContextRestoreGState(c);return 1;}
id<MTLTexture> bench_draw(int w,int h,double now){
  std::shared_ptr<Bench> b;{std::lock_guard<std::recursive_mutex> l(gate);b=bench;}if(!b)return nil;
  if(!b->stage){auto s=std::make_unique<Stage>(w,h,false);std::lock_guard<std::recursive_mutex> l(gate);if(b->gone)return nil;b->stage=std::move(s);b->stage->art(b->plan.art);b->kick();}
  std::lock_guard<std::recursive_mutex> l(gate);if(b->gone||!b->near)return nil;b->view_={TALL*w/h,TALL};if(b->stage->width()!=w||b->stage->height()!=h){b->stage->resize(w,h);for(auto &t:b->page_)t=nil;b->stir=1;}
  b->beat(now);if(b->stir<=0&&b->page_[b->face])return b->page_[b->face];b->hang();const int k=(b->face+1)%3;
  if(!b->page_[k]){auto *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:NO];d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;d.storageMode=MTLStorageModePrivate;b->page_[k]=[b->stage->device() newTextureWithDescriptor:d];}
  if(b->last)[b->last waitUntilCompleted];static double at;b->last=b->stage->draw(b->eye,b->show,std::min(.033,std::max(0.,now-at)),b->page_[k]);at=now;b->face=k;return b->page_[k];}
}
