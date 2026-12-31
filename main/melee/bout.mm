// 排局的做法。攻防规则不在这里（rules.h）；这里保证任何两个人、任何一招都接得上，靠四段首尾相连的余量，不靠挑局：
//  1 落点表里有这一招在哪几格、哪一段站距真的碰得上；  2 贴身、短冲、冲步三种走法各有一段可伸缩的步长；
//  3 攻方收势、守方退步各能再让出一个小腿的量；        4 开打站距由第一招反推。
// 表由 tools/bake_moves.py 从 fray/ 的动作表和量好的读数搬来。
#import <Foundation/Foundation.h>
#include <compression.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <mutex>
#include <numeric>
#include "bout.h"
#include "../pack/pack.h"
using namespace std;
namespace bout{
namespace{
constexpr double SHIN=34,BACK=235,GRIP=66,PACE=.20,ALIKE=.8,STRIDE=6,TURN=.15,FREE=200,LEAP=45,HOP=36,STEPS=26,DUCK=262,PRICE=8,LIMIT=numeric_limits<double>::infinity();      // 单位都是源像素
constexpr int SWING=4,BREATH=9,LOCK_HOLD=15,Q=2,SPAN=480;
// PACE 相邻两格变动到这么多，就值得多花一格；ALIKE、STRIDE 像不像只算八成，身子一格挪 STRIDE 和 PACE 一样贵；TURN、FREE 刀尖最多白跳 FREE，再多加价
// SHIN 一条小腿吸收的错位；BACK 踉跄后退最多占的甲板；GRIP 始终有脚踩着的步子最多伸缩多少；LEAP 身子一格最多挪多远；HOP 赶路时；STEPS 冲步一格；DUCK 低闪时最近能到多近
int misses=0;
double interp(double x,const vector<double>&X,const vector<double>&Y){if(x<=X.front())return Y.front();if(x>=X.back())return Y.back();size_t i=upper_bound(X.begin(),X.end(),x)-X.begin();return Y[i-1]+(Y[i]-Y[i-1])*(x-X[i-1])/(X[i]-X[i-1]);}
double median(vector<double> v){size_t n=v.size();sort(v.begin(),v.end());return n%2?v[n/2]:(v[n/2-1]+v[n/2])/2;}
struct Move{Seq pre,post;Cell hit;};
struct Hurt{Seq hit,post;};
struct Table{
 map<char,array<Move,2>> attack;map<char,Seq> near,step,rush;map<char,Move> reply;map<char,Hurt> hurt;      // attack：[命中, 被破]；hurt 的 'X' 是背靠船舷
 Seq far,repel,close,lockPre,strain,win,lose,felled,rise,wary[2][27];map<string,array<double,2>> contact;map<string,double> reach;map<char,double> meet;
 double lo,hi,lockX,lockY,lockWarp;int shoved,marks[2];string grounded;int stock;};
struct Touch{Cell hit,take;double near,fit,far;};
}
struct Man{
 string who,tag;map<string,unique_ptr<Key>> keys;double front,lock=0;Table base;map<string,Table> versus;vector<Seq> stocks;
 map<pair<pair<const Key*,int>,string>,pair<vector<string>,array<int,5>>> strike,parry;
 NSData*raw=nil;shared_ptr<Pack> file;const _Float16*change,*moves;const int*seg,*pos,*goal,*box,*ink;const int*first,*width;const double*edge;vector<const _Float16*> closeness;const uint8_t*zip;int segments;
 struct Win{const Key*k=nullptr;vector<int> run;map<char,array<int,2>> from;} win;struct Halt{const Key*k=nullptr;int cell=0,wary=0;} halt;      // 获胜动作：哪一段、依次取哪几格；用哪一招赢的，收刀几格以后从第几个切进去
 const Table&table(const Man&foe)const{auto i=versus.find(foe.who);return i==versus.end()?base:i->second;}
 int index(const Cell&c)const{return c.n<int(c.k->id.size())?c.k->id[c.n]:-1;}
 const Key*key(const string&n)const{auto i=keys.find(n);return i==keys.end()?nullptr:i->second.get();}
};
namespace{
bool starts(const string&s,const char*p){return !s.compare(0,strlen(p),p);}
double body(const Cell&c){double v=c.k->body[c.n];return v?v:STAND;}
double home(const Cell&c){return c.k->clip?c.k->r0:STAND;}
// 停在这一格时身体已经走了多少。冲步取落脚读数，退步中途取上身读数
double travel(const Cell&c){
 auto&k=*c.k;if(k.step>=0)return k.feet[c.n].back().x-k.r0-k.man->front;if(!k.clip)return 0;
 if(k.base=="grind"&&!(k.man->base.shoved<=c.n&&c.n<56))return k.sole[c.n]-4-k.r0;return k.body[c.n]-k.body[55]+(k.r1-k.r0);}      // 角力时脚踩实，按脚底算；第 55 帧是原素材的收势，之后是续段
double stride(const Seq&pre){                                // 这套起手会往前走多少
 const Key*k=nullptr;int first=0,z=0;bool any=false;for(auto&c:pre)if(c.k->step>=0&&!any)k=c.k,first=c.n,any=true;if(!any)return 0;
 for(size_t i=pre.size();i--;)if(pre[i].k->step>=0&&!k->feet[pre[i].n].empty()){z=pre[i].n;break;}
 return travel({k,z})+k->gait[z]-k->gait[first];}
// ———— 衔接：从收势的哪一格切进下一招的哪一格，中间几格 ————
struct Mark{double x,g;bool walk;int n;bool clip;double root,go,late,ex,ey;bool edge;};
struct Ways{struct Way{double cost;Seq pre,post;};map<int,Way> at;bool empty()const{return at.empty();}int top()const{return at.rbegin()->first;}};
struct Joiner{                                               // 一个人的接法，算过的记着
 const Man&m;const Table&t;map<vector<int>,Ways> kept;Joiner(const Man&m,const Table&t):m(m),t(t){}
 Mark mark(const Cell&c){
  auto&k=*c.k;Mark r;r.x=body(c);r.walk=!k.gait.empty();r.g=r.walk?k.gait[c.n]:0;r.n=c.n;r.clip=k.clip;r.root=home(c);r.go=k.clip&&!(k.step>=0&&k.feet[c.n].empty())?travel(c):0;
  r.late=k.step>=0?fabs(body(c)-body({&k,0})+(r.walk&&(0<56)==(c.n<56)?k.gait[c.n]-k.gait[0]:0)):0;int i=m.index(c);r.ex=i<0?NAN:m.edge[2*i];r.ey=i<0?NAN:m.edge[2*i+1];r.edge=!isnan(r.ex);return r;}
 static double over(double v,double lim){return max(0.,v-lim);}
 double toll(const Cell&a,const Cell&b,const Mark&p,const Mark&q,bool cross){      // 相邻两格相接的代价
  int i=m.index(a),j=m.index(b);long at=-1;if(i>=0&&j>=0){int s=m.seg[i];if(s==m.seg[j])at=m.first[s]+long(m.pos[i])*m.width[s]+m.pos[j];else if(m.goal[j]>=0)at=long(i)*m.width[m.segments]+m.goal[j];}
  if(at<0){misses++;return 9;}double C=m.change[at],M=m.moves[at],c=C<9?max(ALIKE*C,PACE*M/STRIDE):C;const bool same=a.k==b.k;
  const double slide=fabs(q.x-p.x+(q.walk&&(p.n<56)==(q.n<56)?q.g-p.g:0));
  if(cross&&p.edge&&q.edge)c+=TURN*over(hypot(p.ex-q.ex,p.ey-q.ey),FREE)/90;
  if(same){c+=.05*over(q.n-p.n,4);if(q.clip)c+=.8*over(slide,STEPS)/STEPS;}else c+=.8*over(q.late,STEPS)/STEPS;      // 一次跳过四格以上，动作就不连了；半路切进冲步，已经走出去的那段会一下子补上
  const double leap=same?slide:fabs((q.x-q.root)-(p.x-p.root)+p.go);return c<9?c+.4*over(leap,LEAP)/LEAP:c;}
 map<int,vector<double>> links;
 const vector<double>&link(const Cell&c){                    // 和每个过渡格之间的代价
  auto&S=m.stocks[t.stock];int i=m.index(c);auto [it,fresh]=links.try_emplace(i,S.size(),LIMIT);auto&v=it->second;if(!fresh)return v;if(i<0){misses++;return v;}const _Float16*q=m.closeness[t.stock]+size_t(i)*S.size();const double ex=m.edge[2*i],ey=m.edge[2*i+1];
  for(size_t j=0;j<S.size();j++){v[j]=q[j];if(!isnan(ex)){int k=m.index(S[j]);const double a=m.edge[2*k],b=m.edge[2*k+1];if(!isnan(a))v[j]+=TURN*over(hypot(a-ex,b-ey),FREE)/90;}}return v;}
 static double cube(double v){v/=PACE;return v*v*v;}
 static int fixed(const Seq&Q){                              // 冲步从第几格起已经迈出去了，不能再掐头
  int f=-1;for(size_t i=0;i<Q.size();i++)if(Q[i].k->step>=0){if(f<0)f=int(i);if(fabs(Q[i].k->gait[Q[i].n]-Q[f].k->gait[Q[f].n])>8)return max(0,int(i)-1);}return f<0?max(0,int(Q.size())-SWING-1):0;}
 // 从现在的姿势走到接触前取哪几格。from 是收势（可以中途离开），to 是起手（可以中途进入）。最短路：变动越大代价按立方涨，所以既不会一格跳过去，也不会磨。
 // from 的前 least 格、to 的最后 keep 格一定经过。中间可以借过渡格。返回 {格数: 代价, 取了哪些}
 const Ways&path(const Seq&from,const Seq&to,int least,int keep){
  const int p=int(from.size()),u=int(to.size()),N=p+u,most=min(34,N+1);least=min(least,p);vector<int> id{least,keep,p};auto tag=[&](const Cell&c){id.push_back(int(reinterpret_cast<uintptr_t>(c.k)>>4));id.push_back(c.n);};for(auto&c:from)tag(c);for(auto&c:to)tag(c);
  auto known=kept.find(id);if(known!=kept.end())return known->second;auto&R=kept[id];
  Seq S(from);S.insert(S.end(),to.begin(),to.end());const int start=p?max(0,min(least,p)-1):0,must=N-max(1,min(keep,u));int walk=0;for(auto&c:to)walk+=c.k->step>=0;
  const int door=min(must,p+(walk?min(walk,max(1,2*u/3)):u>12?max(1,2*u/3):u)-1);      // 最晚从哪格切进：要迈步的必须真的迈出去，不能跳过整段脚步原地出刀
  vector<Mark> K;for(auto&c:S)K.push_back(mark(c));
  // 过渡格：离两头都近的，只许越走越近
  vector<vector<double>> out,into,mid;
  if(p){
   auto&C=m.stocks[t.stock];const size_t n=C.size();vector<vector<double>> a,b;vector<double> A(n,LIMIT),B(n,LIMIT),far(n,LIMIT);for(auto&c:from)a.push_back(c.k->step<0?link(c):far);for(auto&c:to)b.push_back(!c.k->clip?link(c):far);
   for(auto&v:a)for(size_t i=0;i<n;i++)A[i]=min(A[i],v[i]);for(auto&v:b)for(size_t i=0;i<n;i++)B[i]=min(B[i],v[i]);const bool hurt=starts(from[0].k->base,"hurt");vector<int> ix(n);iota(ix.begin(),ix.end(),0);vector<double> near(n);
   for(size_t i=0;i<n;i++)near[i]=hurt||!starts(C[i].k->base,"hurt")?max(A[i],B[i]):LIMIT;stable_sort(ix.begin(),ix.end(),[&](int x,int y){return near[x]<near[y];});if(ix.size()>40)ix.resize(40);
   ix.erase(remove_if(ix.begin(),ix.end(),[&](int i){return !isfinite(near[i])||near[i]<=0;}),ix.end());
   for(int i:ix)S.push_back(C[i]);for(auto&v:a){out.push_back({});for(int i:ix)out.back().push_back(cube(v[i]));}for(int i:ix){into.push_back({});for(auto&v:b)into.back().push_back(cube(v[i]));auto&l=link(C[i]);mid.push_back({});for(int j:ix)mid.back().push_back(j!=i&&B[j]<B[i]-.01?cube(l[j]):LIMIT);}}
  const int M=int(S.size());vector<double> D(size_t(M)*M,LIMIT);auto d=[&](int i,int j)->double&{return D[size_t(j)*M+i];};      // 按到达的一格排，找最便宜的来路时连着读
  for(int i=0;i<N;i++)for(int j=i+1;j<N;j++)if((i<p||j<i+16)&&(i<must||j<=i+1)&&(i>=p||j<p||j<=door)&&(i>=must||j<=must))d(i,j)=cube(toll(S[i],S[j],K[i],K[j],i<p&&j>=p));
  for(int e=0;e<M-N;e++){for(int i=0;i<p;i++)d(i,N+e)=out[i][e];for(int j=p;j<=door;j++)d(N+e,j)=into[e][j-p];for(int f=0;f<M-N;f++)d(N+e,N+f)=mid[e][f];}
  vector<double> best(M,LIMIT),next(M);best[start]=0;vector<vector<int>> back;if(!p)for(int j=0;j<min(fixed(to)+1,must+1);j++)best[j]=0;const int head=p?start:0;
  for(int k=head+1;k<=most;k++){
   if(isfinite(best[N-1])){vector<int> ix{N-1};for(size_t b=back.size();b--;)ix.push_back(back[b][ix.back()]);auto&w=R.at[k];w.cost=best[N-1];for(int i=0;i<head;i++)w.pre.push_back(S[i]);int cut=head;for(int i:ix)cut+=i<p||i>=N;Seq all(w.pre);for(size_t i=ix.size();i--;)all.push_back(S[ix[i]]);w.pre.assign(all.begin(),all.begin()+cut);w.post.assign(all.begin()+cut,all.end());}
   vector<int> from_(M);for(int j=0;j<M;j++){const double*row=&D[size_t(j)*M];double v=LIMIT;int b=0;for(int i=0;i<M;i++)if(double q=row[i]+best[i];q<v)v=q,b=i;next[j]=v;from_[j]=b;}back.push_back(std::move(from_));best.swap(next);}
  return R;}
};
// ———— 轮廓：刀和身子 ————
struct Bits{vector<uint8_t> b;bool operator[](size_t j)const{return b[j>>3]>>(7-(j&7))&1;}};      // 一个像素一个比特。摊成字节，五对人同时排要两百多兆
struct Shape{int y,x,h,w;Bits all,torso;};
struct Grid{int y,x,h,w;vector<uint8_t> n;};
struct Shapes{
 map<pair<const Key*,int>,Shape> kept;map<pair<const Key*,int>,Grid> grids;
 const Shape&get(const Cell&c){
  auto [it,fresh]=kept.try_emplace({c.k,c.n});auto&s=it->second;if(!fresh)return s;auto&m=*c.k->man;const int i=m.index(c);if(i<0){misses++;s={0,0,0,0};return s;}
  s.y=m.box[4*i];s.x=m.box[4*i+1];s.h=m.box[4*i+2];s.w=m.box[4*i+3];auto open=[&](int a,int z,Bits&v){v.b.resize((s.h*s.w+7)/8);compression_decode_buffer(v.b.data(),v.b.size(),m.zip+a+2,z-a-2,nullptr,COMPRESSION_ZLIB);};open(m.ink[3*i],m.ink[3*i+1],s.all);open(m.ink[3*i+1],m.ink[3*i+2],s.torso);return s;}
 // 刀：只留身前的，去掉身后的发尾、衣角。逐个像素报位置，横坐标从锚点往前数
 template<class F>void blade(const Cell&c,F f){auto&s=get(c);const int r=int(nearbyint(home(c))),from=max(0,r+60-s.x);for(int y=0;y<s.h;y++)for(int x=from;x<s.w;x++)if(s.all[y*s.w+x]&&!s.torso[y*s.w+x]&&x+s.x-r+256>=0&&x+s.x-r+256<896)f(x+s.x-r,y+s.y);}
 const Grid&grid(const Cell&c){                              // 身子缩到 Q 分之一，每小格里有几个像素
  auto [it,fresh]=grids.try_emplace({c.k,c.n});auto&g=it->second;if(!fresh)return g;auto&s=get(c);const int x0=s.x+256-int(nearbyint(home(c))),a=max(0,-x0),b=min(s.w,896-x0),X=max(0,x0);g.y=s.y/Q;g.x=X/Q;g.h=(s.y+s.h+Q-1)/Q-g.y;g.w=(X+max(0,b-a)+Q-1)/Q-g.x;g.n.assign(size_t(g.h)*g.w,0);
  for(int y=0;y<s.h;y++)for(int x=a;x<b;x++)g.n[((y+s.y)/Q-g.y)*g.w+(x-a+X)/Q-g.x]+=s.torso[y*s.w+x];return g;}
 double crowd(const Cell&a,const Cell&b,int k){              // 两人的身子在第 k 档站距叠了多少源像素
  auto&p=grid(a);auto&q=grid(b);const int t=max(p.y,q.y),e=min(p.y+p.h,q.y+q.h),s=k+2*256/Q,l=max(p.x,s-q.x-q.w+1),r=min(p.x+p.w,s-q.x+1);if(e<=t||r<=l)return 0;double v=0;
  for(int y=t;y<e;y++){const uint8_t*u=p.n.data()+size_t(y-p.y)*p.w,*w=q.n.data()+size_t(y-q.y)*q.w;int z=0;for(int x=l;x<r;x++)z+=u[x-p.x]*w[s-x-q.x];v+=z;}return v*Q*Q/(Q*Q*Q*Q);}
};
struct Sheet{vector<uint8_t> b=vector<uint8_t>(1600*720);size_t count(int rows=720)const{size_t n=0;for(int i=0;i<rows*1600;i++)n+=b[i];return n;}};      // 1600×720 的世界平面
}
struct Fighter{
 const Man*m;const Table*t;int side;double sign,x=0;vector<Pose> cells;bool moved=false,won=false;Cell last;Seq queue;int beat=0,fell=-1;double deck=0;
 void push(double d){x+=sign*SCALE*d;}                       // 正数向对手方向
 void settle(){if(moved)push(travel(last)),moved=false;}
 double here()const{return x+(moved?sign*SCALE*travel(last):0);}
 double room(double rail)const{return rail+(here()-deck)*sign;}     // 离自己背后的船舷还有多远
 void emit(Cell c,double jog=0,double lean=0){      // c 要传值：有人拿 cells.back() 来，push_back 一搬家，引用就指到放掉的内存上。同一段素材内 x 不动，位移画在素材里；换段时把走出的距离结算到 x
  if(moved&&!(last.k==c.k))settle();if(!c.k->gait.empty()&&moved&&last.k==c.k&&(c.n<56)==(last.n<56))push(c.k->gait[c.n]-c.k->gait[last.n]);
  Pose p;p.k=c.k;p.n=c.n;p.x=x+jog;p.root=home(c);p.lean=nearbyint(lean*1e4)/1e4;cells.push_back(std::move(p));last=c;moved=true;}
 void play(const Seq&s,double warp=0){                       // 冲步的差额只摊到脚离地的帧；原地出招摊到起手
  vector<double> w(s.size());double sum=0;bool air=false;for(auto&c:s)air|=count(c.k->air.begin(),c.k->air.end(),c.n)>0;
  for(size_t i=0;i<s.size();i++){auto&c=s[i];if(air&&!count(c.k->air.begin(),c.k->air.end(),c.n))continue;const int z=c.k->step;w[i]=z<0?1:c.n==z?3:c.n<z?2:c.n<=26?1:.5;sum+=w[i];}      // 换脚那格新脚的落点是自由的，多摊；换脚前的重心脚次之；落脚后最少
  for(size_t i=0;i<s.size();i++){push(warp*w[i]/sum);emit(s[i]);}}
 void wait(int n){while(n>0){const int k=n<=26?n:min(26,n/2);for(auto&c:t->wary[beat%2][k])emit(c);beat++;n-=k;}}
};
struct Kit{Shapes shapes;Joiner joins[2];};                  // 查过的轮廓和接法，几条岔路共用；同一时间只许一条线在排
struct Fight{
 Stage stage;vector<Played> scenes;Fighter f[2];vector<Event> events;map<int,array<double,2>> sparks;int total=0;shared_ptr<Kit> kit;
 Exchange prior{};bool any=false,locked=false;int bouts=0,since=0,turn=-1;      // 上一招；角力刚完；交过几次刃；同一方连着打了几下；上一招谁出的手
 bool owed=false,tight=false,cornered=false;int pause=0;vector<array<int,2>> downs;};               // 刚交了刃，还不知道下一招归谁，两人怎么弹开先欠着；歇过一口气，下一招至少隔几格；中途跪倒过的：第几格、谁
namespace{
struct Route{const char*name;const Seq*pre;double lo,hi;};
struct Try{Fighter f[2];Touch t;vector<array<Cell,2>> way;vector<int> gap;double lap,hop,rough,warp,miss,pads=0;int cue;bool rush,cornered;};
const char*verb(const Exchange&e){return !e.blocked()?"recoil":e.attack=='A'?"clash":e.attack=='B'?"bind":"slip";}
int hold(const char*w){return !strcmp(w,"recoil")?3:!strcmp(w,"clash")?4:!strcmp(w,"bind")?3:1;}
string kind(const Exchange&e){return string(1,e.attack)+(e.blocked()?"2":"1");}
double apart(const Fighter*f){return (f[1].here()-f[0].here())/SCALE;}
struct Planner{                                              // open：这一招还可能改成被架住，站距往架得住的那边靠，改的时候少挪
 bool open=false;Fight&F;Shapes&shapes;Joiner(&joins)[2];Planner(Fight&F):F(F),shapes(F.kit->shapes),joins(F.kit->joins){}
 // 这一招落在哪几格、哪段站距
 Touch touch(const Fighter&A,const Fighter&D,const Exchange&e,bool cornered,bool bent){
  const Cell blow=A.t->attack.at(e.attack)[e.blocked()].hit;const char*w=verb(e);if(!strcmp(w,"slip"))return {blow,D.t->reply.at('C').hit,DUCK,max(DUCK,A.t->reach.at("C2")-20),A.t->reach.at("C2")+30};
  Cell to;if(e.blocked())to=D.t->reply.at(e.attack).hit;else{auto&h=D.t->hurt.at(cornered?'X':e.attack).hit;to=bent?h.back():h.front();}
  auto&T=e.blocked()?A.m->parry:A.m->strike;auto it=T.find({{blow.k,blow.n},to.k->name+"/"+to_string(to.n)});if(it==T.end()){misses++;return {blow,to,250,280,310};}
  auto&[n,v]=it->second;return {{A.m->key(n[0]),v[0]},{D.m->key(n[1]),v[1]},double(v[2]),double(v[3]),double(v[4])};}
 vector<Route> routes(const Table&t,char a){
  vector<Route> r{{"NEAR",&t.near.at(a),-SHIN,SHIN}};if(auto i=t.step.find(a);i!=t.step.end())r.push_back({"STEP",&i->second,max(t.lo,-GRIP),min(t.hi,GRIP)});const bool g=t.grounded.find(a)!=string::npos;r.push_back({"RUSH",&t.rush.at(a),g?max(t.lo,-GRIP):t.lo,g?min(t.hi,GRIP):t.hi});return r;}
 // 按一种走法真走一遍到接触前。pads：攻方收势、守方退步各让出多少，正数是两人靠近
 Try approach(const Exchange&e,int rest,int now,const Route&route,int late,double padA,double padD,int breath){
  Try r;r.f[0]=F.f[0];r.f[1]=F.f[1];auto&A=r.f[e.side];auto&D=r.f[1-e.side];auto lo=route.lo,hi=route.hi;const Seq&Qs=*route.pre;r.cornered=D.room(F.stage.rail)<SCALE*BACK;const Seq none;const Seq&guard=e.blocked()?D.t->reply.at(e.attack).pre:none;
  auto ways=[&](Fighter&f,const Seq&to,int least,int keep)->Ways{
   if(!f.queue.empty()||f.cells.empty())return joins[f.side].path(f.queue,to,least,keep);Ways o;for(auto&[k,w]:joins[f.side].path({f.cells.back()},to,1,keep).at)o.at[k-1]={w.cost,Seq(w.pre.begin()+1,w.pre.end()),w.post};return o;};      // 已经收住了：从现在这个姿势起步
  const Ways mine=ways(A,Qs,rest,SWING),yours=guard.empty()?Ways{}:ways(D,guard,min(3,int(D.queue.size())),2);
  // 几格最好：攻方越快越好，守方来得及招架；谁有富余谁就多放几格收势、再不够才戒备
  auto price=[&](const Ways&w,int k){auto i=w.at.find(k);return i!=w.at.end()?i->second.cost:k>w.top()?w.at.at(w.top()).cost:1e9;};auto cost=[&](int k){return price(mine,k)+(yours.empty()?0:price(yours,k))+k*PRICE;};
  int n=4;for(int k=5;k<40;k++)if(cost(k)<cost(n))n=k;r.rough=cost(n)-n*PRICE;n+=late+breath;
  auto act=[&](Fighter&f,const Ways&w,double pad){
   auto i=w.at.find(n);const bool fits=i!=w.at.end();auto&v=fits?i->second:w.at.at(w.top());Seq p=v.pre;const int more=n-int(p.size()+v.post.size());
   if(!fits&&!p.empty()&&p.size()<=f.queue.size()&&equal(p.begin(),p.end(),f.queue.begin()))for(size_t j=p.size(),z=min(f.queue.size(),p.size()+max(0,more));j<z;j++)p.push_back(f.queue[j]);
   f.play(p,p.empty()?0:pad);f.wait(n-int(p.size()+v.post.size()));return v.post;};
  if(!guard.empty()){auto q=act(D,yours,padD);D.play(q,D.queue.empty()?padD:0);}else{D.play(Seq(D.queue.begin(),D.queue.begin()+min<size_t>(n,D.queue.size())),D.queue.empty()?0:padD);D.wait(n-int(D.queue.size()));}
  D.settle();Seq pre=act(A,mine,padA);A.settle();const Pose*z=D.cells.empty()?nullptr:&D.cells.back();const bool bent=!e.blocked()&&z&&(z->k->base=="hurtA"||z->k->base=="hurtB"||z->k->base=="hurtC")&&z->n<=z->k->reel;
  r.t=touch(A,D,e,r.cornered,bent);if(open&&!e.blocked())r.t.fit=clamp(touch(A,D,{e.side,e.attack,e.attack},false,false).fit,r.t.near,r.t.far);
  if(pre.back().k==r.t.hit.k&&pre.back().n>=r.t.hit.n){Seq q;for(auto&c:pre)if(!(c.k==r.t.hit.k)||c.n<r.t.hit.n)q.push_back(c);if(q.empty())q.push_back(pre[0]);pre=q;for(int more=n-(int(A.cells.size())-now)-int(pre.size());more>0;more--)pre.push_back(pre.back());}      // 换了更早的出刀格，多出来的几格停在它前面
  bool leaps=false;for(auto&c:pre)leaps|=count(c.k->air.begin(),c.k->air.end(),c.n)>0;r.rush=strcmp(route.name,"NEAR");if(r.rush&&!leaps)lo=max(lo,-SHIN),hi=min(hi,SHIN);      // 没取到腾空的格，脚都踩着，就不许大伸大缩
  const double gap=(D.x-A.x)*A.sign/SCALE-stride(pre);r.warp=clamp(gap-r.t.fit,lo,hi);const double left=gap-r.warp;r.miss=min(0.,left-r.t.near)+max(0.,left-r.t.far);
  A.play(pre,r.warp+r.miss);A.settle();                      // 刀一定要落到该落的地方；余量用尽还差的，由脚下承担，记在 miss 里
  r.cue=now+n;if(int(A.cells.size())!=r.cue||int(D.cells.size())!=r.cue)NSLog(@"白刃战排局：两人格数对不上 %zu %zu %d",A.cells.size(),D.cells.size(),r.cue);
  r.hop=0;double was=0;for(int i=max(0,now-1);i<int(A.cells.size());i++){auto&c=A.cells[i];const double v=c.x*A.sign/SCALE+(c.k->body[c.n]?c.k->body[c.n]:c.root)-c.root;if(i>max(0,now-1))r.hop=max(r.hop,fabs(v-was));was=v;}      // 步长的伸缩摊在离地的几格上，格取少了，一格就窜出去
  r.lap=0;for(size_t i=now;i<min(A.cells.size(),D.cells.size());i+=2){const int g=int(floor(double(int((D.cells[i].x-A.cells[i].x)*A.sign/SCALE))/Q));if(g<0)r.lap=9999;else if(g<SPAN/Q)r.lap=max(r.lap,shapes.crowd(A.cells[i],D.cells[i],g));}      // 赶路途中不许从对手身上穿过去
  return r;}
 // 几种走法里取不用多让的、最快的一种；差一点的，让攻守双方的脚各匀一点
 Try best(const Exchange&e,int rest,int now,int breath){
  auto&A=F.f[e.side];auto&D=F.f[1-e.side];unique_ptr<Try> b;pair<double,double> bc;
  for(int late:{0,3,6}){
   for(auto&r:routes(*A.t,e.attack)){
    Try t=approach(e,rest,now,r,late,0,0,breath);
    if(fabs(t.miss)>1){const double m=t.miss,a=A.queue.empty()?0:clamp(m/2,-SHIN,SHIN),d=D.queue.empty()?0:clamp(m-a,-SHIN,SHIN);t=approach(e,rest,now,r,late,a,d,breath);t.pads=fabs(nearbyint(a))+fabs(nearbyint(d));}
    pair<double,double> c{nearbyint(max(0.,fabs(t.miss)-2)),t.cue+t.rough/PRICE+max(0.,t.lap-1200)/250+max(0.,t.hop-HOP)/5+fabs(t.warp)*.02+t.pads*.05};if(!b||c<bc)bc=c,b=make_unique<Try>(std::move(t));}
   if(bc.first==0&&b->hop<=HOP)break;}
  return std::move(*b);}
 Sheet paint(const Pose&a,bool flip,bool torso,double mid){  // 画进世界平面。torso：去掉刀身，只留躯干四肢
  Sheet o;auto&s=shapes.get(a);auto&v=torso?s.torso:s.all;const int g=flip?-1:1;for(int y=0;y<s.h;y++)for(int x=0;x<s.w;x++)if(v[y*s.w+x]){const int X=int(800-mid+a.x+g*(x+s.x-a.root)*SCALE),Y=int(560+(y+s.y-FOOT)*SCALE);if(X>=0&&X<1600&&Y>=0&&Y<720)o.b[Y*1600+X]=1;}return o;}
 Sheet edge(const Pose&a,bool flip,double mid){auto o=paint(a,flip,false,mid),b=paint(a,flip,true,mid);for(size_t i=0;i<o.b.size();i++)o.b[i]&=!b.b[i];return o;}
 // 双方同时压上去角力。一人先半拍，避免镜像同步
 void lock(int s,int rest,int now,int winner){
  auto&A=F.f[s];auto&D=F.f[1-s];const bool twins=A.m==D.m&&A.m->lock>0;const double want=twins?A.m->lock:A.t->lockX+D.t->lockX;const Ways w[2]={joins[A.side].path(A.queue,A.t->lockPre,rest,3),joins[D.side].path(D.queue,D.t->lockPre,rest,3)};
  int n=-1;double c=0;for(auto&[k,v]:w[0].at)if(auto i=w[1].at.find(k);i!=w[1].at.end())if(double q=v.cost+i->second.cost+k;n<0||q<c)c=q,n=k;const int cue=now+n;
  for(auto*f:{&A,&D}){auto&v=w[f==&D].at.at(n);f->play(v.pre);f->settle();f->play(v.post,f==&A?(apart(F.f)-want)/2:(twins?apart(F.f):(F.f[1].x-F.f[0].x)/SCALE)-want);}      // 后手补齐剩下的差：看两人站位，不看走出去多远，那段已画在素材里
  double x=(A.x+A.sign*A.t->lockX*SCALE+D.x+D.sign*D.t->lockX*SCALE)/2,y=(A.t->lockY+D.t->lockY)/2*SCALE;const double mid=nearbyint((A.x+D.x)/2);
  auto blade=[&](Fighter&f,int i){Pose p;p.k=f.t->strain[i].k;p.n=f.t->strain[i].n;p.x=f.x;p.root=home(p);return edge(p,f.side,mid);};
  auto spread=[](const Sheet&s){Sheet a,o;for(int y=0;y<720;y++)for(int x=0;x<1600;x++)if(s.b[y*1600+x])for(int i=max(0,x-10);i<=min(1599,x+10);i++)a.b[y*1600+i]=1;for(int y=0;y<720;y++)for(int x=0;x<1600;x++)if(a.b[y*1600+x])for(int i=max(0,y-10);i<=min(719,y+10);i++)o.b[i*1600+x]=1;return o;};
  Sheet near=spread(blade(A,0)),q=spread(blade(D,20)),both,hit;for(size_t i=0;i<near.b.size();i++)near.b[i]&=q.b[i];for(int k=0;k<LOCK_HOLD;k+=3){auto a=blade(A,k),b=blade(D,k+20);for(size_t i=0;i<both.b.size();i++)both.b[i]|=a.b[i]&b.b[i];}for(size_t i=0;i<hit.b.size();i++)hit.b[i]=both.b[i]&near.b[i];
  const Sheet&use=hit.count(410)>5?hit:near.count(410)>5?near:both;vector<array<double,3>> P;for(int v=0;v<410;v++)for(int u=0;u<1600;u++)if(use.b[v*1600+u])P.push_back({hypot(u-800+mid-x,560-v-y),double(u),double(v)});      // 两人刀长、握高不同：取较劲时两把刀真正咬住的像素里，离标定点最近的一片
  if(P.size()>5){stable_sort(P.begin(),P.end(),[](auto&a,auto&b){return a[0]<b[0];});if(P.size()>40)P.resize(40);vector<double> U,V;for(auto&p:P)U.push_back(p[1]),V.push_back(p[2]);x=median(U)-800+mid;y=560-median(V);}
  F.events.push_back({cue,s,3,"clash",'A',true,{},x,y});
  for(int k=0;k<LOCK_HOLD;k++){                              // 脚一格都不动。撞上先一震，再是输家占上风，最后被一寸寸压回去；全靠倾身表现
   const double jolt=k<3?(double[]){-.030,.016,-.007}[k]:0,push=interp(k,{0,3,7,LOCK_HOLD-1},{0,-.045,.01,.075});for(auto&f:F.f)f.emit(f.t->strain[k+(&f==&D?20:0)],0,.05+jolt+(f.side==winner?push:-push));if(k>3&&k%3==1)F.sparks[cue+k]={x,y+k*7%26};}
  F.f[winner].queue=F.f[winner].t->win;F.f[1-winner].queue=F.f[1-winner].t->lose;}
 array<double,2> point(const Cell&a,const Cell&b,double gap){      // 两把刀在这个站距交在哪：攻方画布里的坐标
  const int sep=int(gap),k=sep+2*256-895;vector<uint8_t> D(576*896);vector<double> X,Y;int far=-1,farY=0,low=1<<30,lowY=0;shapes.blade(b,[&](int x,int y){const int u=895-(x+256)+k;if(u<0||u>=896)return;D[y*896+u]=1;if(u<low||(u==low&&y<lowY))low=u,lowY=y;});
  shapes.blade(a,[&](int x,int y){const int u=x+256;if(D[y*896+u])X.push_back(u),Y.push_back(y);if(u>far||(u==far&&y<farY))far=u,farY=y;});if(X.empty()){if(low==1<<30)return {STAND+260,FOOT-220};X={double(far),double(low)};Y={double(farY),double(lowY)};}return {median(X)-256+STAND,median(Y)};}
};
vector<int> hops(const vector<double>&w,int a,int b);
}
static void begin(Fighter&f,const Man&m,const Man&foe,int s){f.m=&m;f.t=&m.table(foe);f.side=s;f.sign=1-2*s;}
// 抽成 n 格，头尾都留
static Seq brisk(Joiner&j,const Seq&q,int n){
 if(q.empty()||n<=0)return {};const int m=int(q.size());if(n<m&&n>1){auto&w=j.path({q[0]},Seq(q.begin()+1,q.end()),1,1);if(auto i=w.at.find(n);i!=w.at.end()){Seq r=i->second.pre;r.insert(r.end(),i->second.post.begin(),i->second.post.end());return r;}}
 Seq r;for(int i=0;i<n;i++)r.push_back(q[int(nearbyint(i*(m-1.)/max(1,n-1)))]);return r;}
static void perform(Fight&F,Planner&P,const Scene&s){
 int n=8;const int now=int(F.f[0].cells.size());for(auto&f:F.f)n=max(n,min(14,int(f.queue.size())));for(auto&f:F.f){f.play(brisk(P.joins[f.side],f.queue,min(n,int(f.queue.size()))));f.wait(now+n-int(f.cells.size()));f.settle();f.queue.clear();}      // 两人先各自收住脚
 auto&A=F.f[s.side];auto&D=F.f[1-s.side];const double home=A.x,foe=D.x,g=A.sign,gap=(foe-home)*g,land=s.land?foe+g*s.land:foe-g*max(s.room,gap);auto&R=D.t->reply.at('B');Seq guard=R.pre;guard.push_back(R.hit);auto&late=R.post;const int first=s.meet.front(),wait=max(0,first-int(guard.size())+1);
 map<int,Cell> again;for(size_t i=0;i+1<s.meet.size();i++){   // 要挡好几下：每挡完一下收一收刀，下一下到之前再抡起来
  const int p=s.meet[i],q=s.meet[i+1],m=min(int(guard.size()),max(3,(q-p)/2)),back=min(int(late.size()),max(1,q-p-m));for(int j=1;j<=q-p;j++)again[p+j]=j>q-p-m?guard[guard.size()-m+j-(q-p)+m-1]:late[min(back-1,(j-1)*back/max(1,q-p-m))];}
 const Seq&w=D.t->wary[0][26];Played r{now+n,s.total,s.side,s.last,home,foe,land,A.deck,A.deck,s.cut,s.calm};
 for(int k=0;k<s.total;k++){
  Cell c;if(k<wait)c={w[0].k,w[0].n+int(nearbyint(k*double(w.back().n-w[0].n)/max(1,wait-1)))};else if(k<=first)c=guard[k-wait];else if(again.count(k))c=again[k];else if(k<s.calm)c=late[min<int>(min<int>(3,int(late.size())-1),(k-s.meet.back())/3)];else c=D.t->felled[min<int>(int(D.t->felled.size())-1,int(nearbyint((k-s.calm)*double(D.t->felled.size())/(s.kneel-s.calm))))];
  D.emit(c);auto&d=D.cells.back();Act a,b;b.x=d.x-home;b.n=c.n;const double lean=s.pose(k,gap,a,b);d.lean=b.lean?b.lean:lean;
  if(b.key=="hurt"){auto&h=D.t->hurt.at('A').hit.back();d.k=h.k;d.n=h.n;d.root=::bout::home(h);}else if(!b.key.empty()){if(auto K=D.m->key(b.key+D.m->tag)){d.k=K;d.n=b.n;d.root=::bout::home(d);}else misses++;}d.x=home+b.x;d.alpha=b.alpha;d.up=b.up;d.spin=b.spin;d.scale=b.scale;
  const Key*K=nullptr;if(s.guest&&!a.away){const auto&w=A.t->wary[0][26];auto&z=A.m->win;const Cell c=k<s.calm||!a.key.compare(0,4,"wary")?w[min<size_t>(k,w.size()-1)]:Cell{z.k,z.run.back()};K=c.k;a.n=c.n;}else K=(s.guest?s.guest:shared_ptr<const Man>(shared_ptr<void>(),A.m))->key(a.key);if(!K){misses++;K=A.last.k;a.n=A.last.n;}Pose p;p.k=K;p.n=a.n;p.x=home+a.x;p.root=::bout::home(p);p.lean=a.lean;p.alpha=a.alpha;p.up=a.up;p.spin=a.spin;p.scale=a.scale;p.foot=a.foot;p.flip=a.flip;A.cells.push_back(p);A.last=p;A.moved=true;if(k==s.total-1)A.x=p.x;}
 vector<double> v{land,foe};if(!s.last)v.push_back(home);const double lim=F.stage.rail-s.reach,lo=*max_element(v.begin(),v.end())-lim,hi=*min_element(v.begin(),v.end())+lim;r.deck2=lo<=hi?clamp(r.deck,lo,hi):(lo+hi)/2;for(auto&f:F.f)f.deck=r.deck2;      // 换了地方：甲板跟着挪，谁也不出界
 if(!s.last)D.queue=D.t->rise;F.scenes.push_back(r);}
static double spacing(Planner&P,const Exchange&e){auto&A=P.F.f[e.side];auto&D=P.F.f[1-e.side];return (stride(A.t->rush.at(e.attack))+P.touch(A,D,e,false,false).fit)*SCALE;}      // 冲步不用伸也不用缩，正好砍到
static shared_ptr<Fight> square(const Man&a,const Man&b,const Stage&s,const Exchange&e,int late){      // 站好，隔多远由第一招反推；先对峙 5 格
 auto O=make_shared<Fight>();auto&F=*O;F.stage=s;begin(F.f[0],a,b,0);begin(F.f[1],b,a,1);F.kit=make_shared<Kit>(Kit{{},{{a,*F.f[0].t},{b,*F.f[1].t}}});Planner P(F);const double gap=spacing(P,e);for(auto&f:F.f)f.x=-f.sign*gap/2,f.wait(5+late);return O;}
double opening(const Man&a,const Man&b,const Stage&s,const Exchange&e){auto F=square(a,b,s,e,0);Planner P(*F);return spacing(P,e);}
static Seq later(const Seq&q,const Cell&h){Seq o;for(auto&c:q)if(!(c.k==h.k)||c.n>h.n)o.push_back(c);return o;}
// 刚交了刃的两人怎么弹开：输掉这次的一方被震退，赢的一方原地弹刀后立刻追；谁赢由下一招归谁决定
static void yield(Fight&F,int winner){
 if(!F.owed)return;F.owed=false;const auto&e=F.events.back();auto&A=F.f[e.side];auto&D=F.f[1-e.side];if(winner==e.side)D.queue=F.cornered?D.t->attack.at('A')[1].post:D.t->far;else{D.queue=D.t->attack.at('A')[1].post;if(!F.tight)A.queue=A.t->far;}}
// 碰上：定格，两人往后怎么收
static void meet(Fight&F,Planner&P,const Exchange&e,const Touch&t,int cue,bool cornered){
 auto&A=F.f[e.side];auto&D=F.f[1-e.side];const char*w=verb(e);const bool clash=!strcmp(w,"clash"),bind=!strcmp(w,"bind");F.tight=A.room(F.stage.rail)<SCALE*BACK;F.cornered=cornered;F.owed=clash;Seq post=later(A.t->attack.at(e.attack)[e.blocked()].post,t.hit),seq{t.take},after;
 if(!e.blocked()){auto&H=D.t->hurt.at(cornered?'X':e.attack);auto it=find(H.hit.begin(),H.hit.end(),t.take);if(it!=H.hit.end())seq.assign(it,H.hit.end());else for(auto&c:H.hit)if(c.n>t.take.n)seq.push_back(c);after=H.post;}
 else{after=later(D.t->reply.at(e.attack).post,t.take);if(bind)post=F.tight?A.t->close:A.t->repel;}
 const double g=(D.x-A.x)*A.sign/SCALE;const auto c=clash||bind?P.point(t.hit,t.take,g):A.t->contact.at(kind(e));Event v{cue,e.side,hold(w),w,e.attack,false,t.hit,A.x+A.sign*(c[0]-STAND)*SCALE,(FOOT-c[1])*SCALE};
 for(int k=0;k<hold(w);k++){A.emit(t.hit);const int jog=!e.blocked()||clash?(int[]){6,-5,3,-2}[k]:bind?(int[]){2,-2,1}[k]:0;D.emit(seq[min<size_t>(k,seq.size()-1)],0,-.0045*jog);}      // 受震只晃上身，脚不离原地
 if(!e.blocked()){                                           // 命中点取刀身与对方身体真正相交的像素重心，特效不会飘在身体外
  auto&p=A.cells[cue];auto&q=D.cells[cue];const double mid=nearbyint((p.x+q.x)/2);auto a=P.edge(p,e.side,mid),b=P.paint(q,1-e.side,true,mid);vector<double> X,Y;for(int i=0;i<1600*720;i++)if(a.b[i]&b.b[i])X.push_back(i%1600),Y.push_back(i/1600);if(X.size()>20)v.x=median(X)-800+mid,v.y=560-median(Y);}
 F.events.push_back(v);A.queue=post;D.queue=after;F.prior=e;F.any=true;F.locked=false;F.bouts+=clash;}
// 从眼下的样子接着打一招。winner：这招要是交刃，下一招归谁，-1 是还不知道
static void strike(Fight&F,Planner&P,const Exchange&e,int winner){
 yield(F,e.side);const int now=int(F.f[0].cells.size());static const map<string,array<int,2>> R{{"recoil",{3,5}},{"clash",{4,5}},{"bind",{6,3}},{"slip",{7,4}}};const int rest=!F.any?F.pause:F.locked?3:R.at(verb(F.prior))[e.side!=F.prior.side];      // 接触定格后，攻方最少几格才能进下一招的起手：同一方继续、换人
 const bool turned=F.turn>=0&&e.side!=F.turn,breath=F.since>=4&&turned;Try t=P.best(e,rest,now,breath?BREATH:0);F.since=breath?0:F.since+1;F.turn=e.side;      // 连着四五下之后换人抢攻，中间留几格对峙，有快有慢才显得快
 if(winner>=0&&!strcmp(verb(e),"clash")&&t.rush&&F.bouts>0){ // 双方都有地方，就压上去角力
  double room=LIMIT;for(auto*v:{F.f,t.f})for(int k=0;k<2;k++)room=min(room,v[k].room(F.stage.rail));auto&A=F.f[e.side];auto&D=F.f[1-e.side];const bool twins=A.m==D.m&&A.m->lock>0;const double want=twins?A.m->lock:A.t->lockX+D.t->lockX;
  if(room>SCALE*BACK&&fabs(apart(F.f)-want)/2<=max(A.t->lockWarp,D.t->lockWarp)){P.lock(e.side,rest,now,winner);F.prior=e;F.any=F.locked=true;F.bouts++;return;}}
 F.f[0]=std::move(t.f[0]);F.f[1]=std::move(t.f[1]);meet(F,P,e,t.t,t.cue,t.cornered);if(winner>=0)yield(F,winner);}
static void stage(Fight&F,Planner&P,const Scene&s){yield(F,s.side);perform(F,P,s);F.any=F.locked=false;F.pause=12;F.total=int(F.f[0].cells.size());}
// 挨了最后一下：从踉跄里接进跪倒，刀尖拄地撑住，不再起来。赢的收刀几格就直接切进获胜动作，两只脚对准原地，停在收势上。twin：同屏已经有几个一样的人也赢了，晚几格起、早几格停，免得几个人一模一样
static int buckle(Planner&P,Fighter&f){                       // 从踉跄里接进跪倒，回第几格开始跪
 const auto&w=P.joins[f.side].path(f.queue,f.t->felled,3,max(4,int(f.t->felled.size())/2));int n=-1;double c=0;for(auto&[k,v]:w.at)if(double q=v.cost+k*PRICE/2;n<0||q<c)c=q,n=k;auto&v=w.at.at(n);
 const int at=int(f.cells.size()+v.pre.size());f.queue=v.pre;f.queue.insert(f.queue.end(),v.post.begin(),v.post.end());return at;}
static void topple(Fight&F,Planner&P,int twin=0){
 const auto&e=F.events.back();auto&f=F.f[1-e.side];const auto&v=f.queue;f.fell=buckle(P,f);f.queue.insert(f.queue.end(),30,Cell(v.back()));F.total=int(f.cells.size()+f.queue.size());
 auto&A=F.f[e.side];auto&w_=A.m->win;auto i=w_.from.find(e.attack);if(i==w_.from.end())return;A.play(Seq(A.queue.begin(),A.queue.begin()+min<size_t>(i->second[0]+1,A.queue.size())));A.queue.clear();for(int j=0;j<twin*5;j++)A.emit(A.cells.back());
 const Pose p=A.cells.back();auto foot=[](const Cell&c){return c.k->sole[c.n]?c.k->sole[c.n]:STAND;};Cell z{w_.k,w_.run[i->second[1]]};A.moved=false;A.x=p.x+A.sign*SCALE*((foot(p)-p.root)-(foot(z)-::bout::home(z)));
 for(size_t j=i->second[1],e=w_.run.size()-min(twin*2,8);j<e;j++)z.n=w_.run[j],A.emit(z);F.total=max(F.total,int(A.cells.size())+12);A.won=true;}
shared_ptr<Fight> fight(const Man&a,const Man&b,const Stage&s,const vector<Exchange>&chain,bool fall,int late,const vector<Scene>&scenes,int twin){
 auto O=square(a,b,s,chain[0],late);auto&F=*O;Planner P(F);for(size_t i=0;i<=chain.size();i++){for(auto&s:scenes)if(s.before==int(i))stage(F,P,s);if(i<chain.size())strike(F,P,chain[i],i+1<chain.size()?chain[i+1].side:chain[i].side);}
 if(!scenes.empty()&&scenes.back().last)return O;if(fall)topple(F,P,twin);else F.total=int(F.f[0].cells.size())+30;return O;}
// ———— 一招一段现接：每一步都从上一步的样子复制一份往下排，原来那份不动，岔路可以同时留着 ————
shared_ptr<Fight> face(const Man&a,const Man&b,const Stage&s,const Exchange&e){auto O=square(a,b,s,e,0);O->total=int(O->f[0].cells.size());return O;}
shared_ptr<Fight> strike(const Fight&f,const Exchange&e,bool open){auto O=make_shared<Fight>(f);Planner P(*O);P.open=open;strike(*O,P,e,-1);O->total=int(O->f[0].cells.size());return O;}
shared_ptr<Fight> perform(const Fight&f,const Scene&s){auto O=make_shared<Fight>(f);Planner P(*O);stage(*O,P,s);return O;}
shared_ptr<Fight> topple(const Fight&f){auto O=make_shared<Fight>(f);Planner P(*O);topple(*O,P);return O;}
shared_ptr<Fight> kneel(const Fight&f){                      // 倒的那个跪住不动，赢的收刀戒备；下一招来了他先站起来
 auto O=make_shared<Fight>(f);auto&F=*O;Planner P(F);const int s=F.events.back().side;auto&A=F.f[s];auto&D=F.f[1-s];F.downs.push_back({buckle(P,D),1-s});D.play(D.queue);A.play(A.queue);A.settle();
 const int n=max(int(D.cells.size()),int(A.cells.size()));while(int(D.cells.size())<n)D.emit(D.last);A.wait(n-int(A.cells.size()));A.settle();A.queue.clear();D.queue=D.t->rise;F.any=F.locked=F.owed=false;F.pause=20;F.total=n;return O;}
bool runs(const Man&m){return m.halt.k;}
static Seq stride(const Man&m,int n,int to){Seq s;const int N=int(m.halt.k->feet.size());for(int i=n-1;i>=0;i--)s.push_back({m.halt.k,((to-i)%N+N)%N});return s;}      // 跑 n 格，停在第 to 格
static void dash(Fighter&f,const Seq&s,double way){for(auto&c:s){f.emit(c);f.x+=way*c.k->pace*SCALE;}}
static void drain(Fight&F){                                  // 把各人还没做完的动作做到底，两边拉齐
 for(auto&f:F.f){f.play(Seq(f.queue.begin(),f.queue.begin()+clamp<int>(F.total-int(f.cells.size()),0,int(f.queue.size()))));f.queue.clear();while(int(f.cells.size())<F.total)if(f.won||f.fell>=0){const Pose p=f.cells.back();f.cells.push_back(p);}else f.wait(1);}}
static void level(Fight&F,Fighter&f,Fighter&o){while(o.cells.size()<f.cells.size())if(o.won||o.fell>=0){const Pose p=o.cells.back();o.cells.push_back(p);}else o.wait(min(24,int(f.cells.size()-o.cells.size())));F.total=int(f.cells.size());}
shared_ptr<Fight> enter(const Fight&q,int side,double far){
 auto O=make_shared<Fight>(q);auto&F=*O;drain(F);auto&f=F.f[side];f.settle();const auto&h=f.m->halt;const int n=int(ceil(far/(h.k->pace*SCALE)));const double home=f.x;f.x-=f.sign*n*h.k->pace*SCALE;
 dash(f,stride(*f.m,n,h.cell),f.sign);f.x=home;const Key*w=f.t->wary[0][26][0].k;for(int i=h.wary;i<int(w->feet.size());i++)f.emit({w,i});f.settle();level(F,f,F.f[1-side]);return O;}
shared_ptr<Fight> leave(const Fight&q,int side,double far){
 auto O=make_shared<Fight>(q);auto&F=*O;drain(F);auto&f=F.f[side];const auto&h=f.m->halt;if(f.fell>=0)f.moved=false,f.play(f.t->rise);f.settle();const size_t at=f.cells.size();const int n=int(ceil(far/(h.k->pace*SCALE)));
 dash(f,stride(*f.m,n,h.cell+n),-f.sign);for(size_t i=at;i<f.cells.size();i++)f.cells[i].flip=1-side;level(F,f,F.f[1-side]);return O;}
shared_ptr<Fight> linger(const Fight&f,int n){               // 都等着，再过 n 格
 auto O=make_shared<Fight>(f);auto&F=*O;F.total+=n;if(F.f[0].fell>=0||F.f[1].fell>=0)return O;for(auto&c:F.f)if(c.queue.empty())c.wait(n);else for(int k=0;k<n;k++)c.emit(c.last);return O;}      // 收了场的由 settle 停在最后一格
// 已经砍过来的这一招改成被架住：到第 from 格为止照旧，攻方把剩下的几格走完，守方从那一刻的姿势抬刀
shared_ptr<Fight> parry(const Fight&f,int from){
 auto O=make_shared<Fight>(f);auto&F=*O;Planner P(F);const Event was=F.events.back();const Exchange e{was.side,was.attack,was.attack};F.events.pop_back();auto&A=F.f[e.side];auto&D=F.f[1-e.side];const int n=max(1,was.n-from-1);
 Seq pre;for(int i=from+1;i<was.n;i++)pre.push_back(A.cells[i]);for(auto&c:F.f){c.cells.resize(from+1);c.last=c.cells.back();c.x=c.cells.back().x;c.moved=true;c.queue.clear();}
 const Touch t=P.touch(A,D,e,false,false);for(auto&c:pre)if(c.k==t.hit.k&&c.n>=t.hit.n)c.n=max(0,t.hit.n-1);auto&guard=D.t->reply.at(e.attack).pre;
 auto&w=P.joins[D.side].path({D.last},guard,1,1);auto i=w.at.find(n+1);Seq up;if(i!=w.at.end()&&i->second.cost<9){up=i->second.pre;up.insert(up.end(),i->second.post.begin(),i->second.post.end());up.erase(up.begin());}else for(int k=0;k<n;k++)up.push_back(guard[guard.size()*size_t(k+1)/n-1]);
 auto off=[&]{Fighter a=A,d=D;a.play(pre);a.settle();d.settle();return (d.x-a.x)*A.sign/SCALE-t.fit;};      // 照旧走完，离架得住的站距还差多少
 D.play(up,clamp(off()/2,-SHIN,SHIN));D.settle();const double left=off();if(pre.empty())A.push(left);else A.play(pre,left);A.settle();meet(F,P,e,t,was.n,false);F.total=int(A.cells.size());return O;}
// 假动作：刀举到第 from 格，从那个姿势转进另一招的起手，least：到碰上至少几格。对手还没动，照旧戒备
shared_ptr<Fight> divert(const Fight&f,int from,const Exchange&e,int least,bool open,double*rough){
 auto O=make_shared<Fight>(f);auto&F=*O;Planner P(F);P.open=open;F.events.pop_back();for(auto&c:F.f){c.cells.resize(from+1);c.last=c.cells.back();c.x=c.cells.back().x;c.moved=true;c.settle();c.queue.clear();}
 F.any=F.locked=F.owed=false;F.pause=0;const int now=from+1;Try t=P.best(e,0,now,0);
 if(const int more=now+least-t.cue;more>0){Try s=P.best(e,0,now,more);if(s.rough<=max(60.,1.6*t.rough)&&fabs(s.miss)<=max(2.,fabs(t.miss)))t=std::move(s);}      // 两三格就转完的看不清，多走几格；多走反而别扭的不硬来
 if(rough)*rough=t.rough;F.turn=e.side;F.f[0]=std::move(t.f[0]);F.f[1]=std::move(t.f[1]);meet(F,P,e,t.t,t.cue,t.cornered);F.total=int(F.f[0].cells.size());return O;}
int now(const Fight&f){return int(f.f[0].cells.size());}
int cue(const Fight&f){return f.events.back().n;}
Build build(const Fight&f,int side,int n){                   // 换到世界里：两脚正中在哪，头顶多高，刀在哪
 auto&p=f.f[side].cells[n];const double g=f.f[side].sign*p.scale;auto&s=f.kit->shapes.get(p);auto&m=*p.k->man;int top=s.h;for(int i=0;i<s.h*s.w;i++)if(s.torso[i]){top=i/s.w;break;}
 Build b;b.x=p.x+g*((p.k->sole[p.n]?p.k->sole[p.n]:p.root)-p.root);b.top=(FOOT-s.y-top)*p.scale;b.bladeX=b.x-g*70;b.bladeY=b.top*.8;double u=NAN,v=0;
 for(int d=0;d<7&&isnan(u);d++)for(int z:{p.n-d,p.n+d})if(z>=0&&z<int(p.k->id.size()))if(const int i=p.k->id[z];i>=0&&!isnan(m.edge[2*i])){u=m.edge[2*i],v=m.edge[2*i+1];break;}      // 量好的刀尖，没读数就找最近一格
 if(f.prior.attack=='B'){                                  // 举过头顶的常量错：读数不高过肩就不要，再和高过头、离肩最远的那一点比，谁远听谁的
  double far=isnan(u)||v>225?0:hypot(u*1.3,v-225);for(int y=0;y<top;y++)for(int x=0;x<s.w;x++)if(s.all[y*s.w+x]&&!s.torso[y*s.w+x])if(const double q=hypot((x+s.x-body(p))*1.3,y+s.y-225);q>far)far=q,u=x+s.x-body(p),v=y+s.y;}
 if(!isnan(u))b.bladeX=p.x+g*(u*.85+body(p)-p.root),b.bladeY=(FOOT-v*.85-(FOOT-225)*.15)*p.scale;      // 圈套在刀身上，从刀尖往肩膀收一点
 return b;}
int last(const Fight&f){return f.events.back().n;}
const vector<Played>&played(const Fight&f){return f.scenes;}
int length(const Fight&f){return f.total;}
int missing(){return misses;}
const string&tag(const Man&m){return m.tag;}
array<int,2> marks(const Man&m){return {m.base.marks[0],m.base.marks[1]};}
// ———— 钉脚：一只脚从落地到离地，在甲板上只占一个点 ————
// 身体走位先定好，再逐只脚算“该在哪”和“画在哪”的差，差值只由膝盖以下和裙摆的横向变形吸收。离地的脚把差值从上一个落点平滑过渡到下一个
namespace{
constexpr double LAND=463,CREEP=7,REACH=52,RAISE=11;constexpr int STEP=2;      // 脚底低于这条线算着地；每帧挪动不超过这么多算踩实；踩在一处时身子最多带着脚错开多少屏幕像素，再多就垫一步；垫步前后各几格、抬多高
double spanOf(const vector<double>&w,int a,int b){auto [l,h]=minmax_element(w.begin()+a,w.begin()+b);return *h-*l;}
vector<int> hops(const vector<double>&w,int a,int b){
 const int n=b-a;if(spanOf(w,a,b)<=REACH||n<4*STEP+4)return {};int k=-1;pair<double,double> c;for(int i=2*STEP+2;i<n-2*STEP-1;i++)if(pair<double,double> q{max(spanOf(w,a,a+i),spanOf(w,a+i,b)),fabs(i-n/2.)};k<0||q<c)c=q,k=i;if(k<0)return {};
 auto l=hops(w,a,a+k),r=hops(w,a+k,b);l.push_back(a+k);l.insert(l.end(),r.begin(),r.end());return l;}
void pin(vector<Frame>&F,int s){
 struct At{double w;bool d;};typedef map<int,At> Track;vector<shared_ptr<Track>> all,live;auto face=[&](const Pose&c){return (c.flip<0?s:c.flip)?-1:1;};auto pose=[&](int n)->Pose&{return F[n].actor[s];};
 auto down=[](const Pose&c,const Foot&v){if(v.low<LAND)return false;double b=LIMIT;for(int m:{c.n-1,c.n+1})if(m>=0&&m<int(c.k->feet.size())&&(m<56)==(c.n<56))for(auto&u:c.k->feet[m])b=min(b,fabs(u.x-v.x));return !isfinite(b)||b<=CREEP;};
 for(int n=0;n<int(F.size());n++){
  auto&c=pose(n);auto&p=pose(n?n-1:0);if(p.k==c.k&&p.n<c.k->cross&&c.k->cross<=c.n)live.clear();auto&v=c.k->feet[c.n];vector<double> w;for(auto&f:v)w.push_back(c.x+face(c)*(f.x-c.root)*SCALE);
  vector<tuple<double,int,int>> near;for(size_t i=0;i<live.size();i++)for(size_t j=0;j<v.size();j++)near.push_back({fabs(live[i]->at(n-1).w-w[j]),int(i),int(j)});sort(near.begin(),near.end());map<int,int> pick,taken;for(auto&[d,i,j]:near)if(d<95&&!pick.count(i)&&!taken.count(j))pick[i]=j,taken[j]=i;
  vector<shared_ptr<Track>> next;for(size_t j=0;j<v.size();j++){auto i=taken.find(int(j));auto t=i!=taken.end()?live[i->second]:make_shared<Track>();if(i==taken.end())all.push_back(t);(*t)[n]={w[j],down(c,v[j])};next.push_back(t);}live=next;}
 for(auto&t:all){
  vector<vector<int>> seg;vector<int> cur;for(auto&[n,a]:*t){if(a.d&&!cur.empty()&&fabs(a.w-t->at(cur.back()).w)>26*SCALE)seg.push_back(cur),cur.clear();if(a.d)cur.push_back(n);else if(!cur.empty())seg.push_back(cur),cur.clear();}if(!cur.empty())seg.push_back(cur);      // 同一只脚直接换了落点
  map<int,double> off,up;
  for(auto&q:seg){
   vector<double> w;for(int n:q)w.push_back(t->at(n).w);vector<int> cut{0};for(int k:hops(w,0,int(w.size())))cut.push_back(k);cut.push_back(int(q.size()));vector<double> homes;
   for(size_t i=0;i+1<cut.size();i++){const int a=cut[i]+STEP*(i>0),b=cut[i+1]-STEP*(i+2<cut.size());auto [l,h]=minmax_element(w.begin()+a,w.begin()+b);homes.push_back((*h+*l)/2);for(int j=a;j<b;j++)off[q[j]]=homes.back()-w[j];}
   for(size_t i=1;i+1<cut.size();i++)for(int j=-STEP;j<STEP;j++){const int n=cut[i]+j;const double r=(j+STEP+1)/(2.*STEP+1);off[q[n]]=homes[i-1]+(homes[i]-homes[i-1])*r*r*(3-2*r)-w[n];up[q[n]]=RAISE*sin(M_PI*r);}}
  if(off.empty())continue;vector<double> X,Y;for(auto&[n,v]:off)X.push_back(n),Y.push_back(v);
  for(auto&[n,a]:*t){auto&c=pose(n);const int g=face(c);const double e=interp(n,X,Y);auto u=up.find(n);c.legs.push_back({c.root+(a.w-c.x)*g/SCALE,clamp(e/SCALE*g,-SHIN,SHIN),u==up.end()?0:u->second});}}
 for(auto&f:F)sort(f.actor[s].legs.begin(),f.actor[s].legs.end(),[](auto&a,auto&b){return tie(a.x,a.push,a.lift)<tie(b.x,b.push,b.lift);});}
vector<double> smooth(const vector<double>&v,int w){         // 汉宁窗，两头照边上的值延长
 vector<double> k,o;double s=0;for(int i=1;i<=2*w+1;i++)k.push_back(.5-.5*cos(2*M_PI*i/(2*w+2))),s+=k.back();const int n=int(v.size());for(int i=0;i<n;i++){double t=0;for(int j=-w;j<=w;j++)t+=v[clamp(i+j,0,n-1)]*k[w-j]/s;o.push_back(t);}return o;}
}
vector<Frame> settle(const Fight&fight,int total,vector<Event>*out){
 Fight F=fight;vector<Frame> R(total);auto E=F.events;Planner P(F);
 for(auto&f:F.f){f.play(Seq(f.queue.begin(),f.queue.begin()+clamp<int>(total-int(f.cells.size()),0,int(f.queue.size()))));if(f.won)while(int(f.cells.size())<total)f.emit(f.cells.back());else if(f.fell<0)f.wait(total-int(f.cells.size()));else f.play(Seq(max(0,total-int(f.cells.size())),f.last));for(int n=0;n<total;n++)R[n].actor[f.side]=f.cells[n];if(f.fell>=0&&f.fell<total)R[f.fell].fell=f.side;}
 for(auto&s:F.scenes)R[s.start+s.calm].fell=1-s.side;for(auto&[n,s]:F.downs)if(n<total)R[n].fell=s;
 for(auto&f:F.f){vector<double> v;for(auto&r:R){auto&c=r.actor[f.side];v.push_back(c.x+(c.k->clip?(c.flip<0?f.sign:1-2*c.flip)*SCALE*(c.k->sole[c.n]-4-c.root):0));}v=smooth(v,3);for(int n=0;n<total;n++)R[n].actor[f.side].shade=v[n];}      // 抬脚那一瞬最低点只剩一只脚，影子会闪一下，前后三格抹平
 int side=E.empty()?0:E[0].side;map<int,Event*> at;for(auto&e:E)at[e.n]=&e;
 for(int n=0;n<total;n++){
  auto&f=R[n];for(auto&s:F.scenes)if(n>=s.start)f.deck=n>=s.start+s.cut?s.deck2:s.deck;for(auto&e:E)if(e.n+e.hold+3>n){side=e.side;break;}f.attacker=side;if(auto i=at.find(n);i!=at.end())f.event=i->second->what,f.attack=i->second->attack,f.x=i->second->x,f.y=i->second->y;
  for(int s=0;s<2;s++){auto&c=f.actor[s];auto&p=R[n?n-1:0].actor[s];if(p.k==c.k)for(int q:c.k->plant)if(p.n<q&&q<=c.n){f.dust.push_back(c.shade);break;}}}
 // 刀尖从 a0、r0 转过 d 到 r1，画成几段弧，连同后面三格的余光。x、y 都从 A 那一格的坐标量，绕着 cx、cy
 auto arc=[&](int side,int t,const Pose&A,double cx,double cy,double a0,double r0,double d,double r1){
  const double sign=1-2*side;const int n=max(1,int(ceil(fabs(d)/1.1)));
  for(int k=0;k<n;k++){const double u=double(k)/n,v=double(k+1)/n,m=(u+v)/2,q=a0+d*m,far=(r0+(r1-r0)*m)/cos(d/n/2);double p[6]={cx+cos(a0+d*u)*(r0+(r1-r0)*u),cy+sin(a0+d*u)*(r0+(r1-r0)*u),cx+cos(q)*far,cy+sin(q)*far,cx+cos(a0+d*v)*(r0+(r1-r0)*v),cy+sin(a0+d*v)*(r0+(r1-r0)*v)};
   for(int age=0;age<4;age++)if(t+age<total){auto&c=R[t+age].actor[side];Trace z{(double[]){.62,.42,.22,.09}[age],{}};for(int i=0;i<6;i++)z.p[i]=p[i]+(i%2?0:c.root-(c.x-A.x)*sign/SCALE);c.trace.push_back(z);}}};
 for(auto&e:E){
  auto&f=R[e.n];auto&A=f.actor[e.side];auto&D=f.actor[1-e.side];
  if(e.lock)continue;const double sign=1-2*e.side;
  // 刀光照实际演出来的那几格连：每格的刀尖换到出刀那一格的坐标里，绕着肩膀连成弧，弧收在当格的刀尖上。量不到刀尖的格跳过去
  auto tip=[&](int t,double&x,double&y){auto&c=R[t].actor[e.side];auto&m=*c.k->man;const int i=m.index(c);if(i<0||isnan(m.edge[2*i]))return false;auto&s=P.shapes.get(c);x=body(c)+m.edge[2*i];y=m.edge[2*i+1];
   bool on=false;for(int v=max(0,int(y)-14-s.y);v<min(s.h,int(y)+15-s.y)&&!on;v++)for(int u=max(0,int(x)-14-s.x);u<min(s.w,int(x)+15-s.x)&&!on;u++)on=s.all[v*s.w+u]&&!s.torso[v*s.w+u];x+=(c.x-A.x)*sign/SCALE-c.root;return on;};
  const double cx=body(A)-A.root,cy=FOOT-244;double px=0,py=0;int was=-1;
  for(int t=max(0,e.n-6);t<=e.n;t++){
   double x,y;if(!tip(t,x,y))continue;
   if(was>=0&&t>e.n-4){
    const double a0=atan2(py-cy,px-cx);arc(e.side,t,A,cx,cy,a0,hypot(px-cx,py-cy),remainder(atan2(y-cy,x-cx)-a0,2*M_PI),hypot(x-cx,y-cy));}
   px=x;py=y;was=t;}}
 // 被震开后把刀抡回来（只有动作表里点了刀尖的人）：同一种弧光，底下垫一片薄光，刀停了四格里散尽
 for(int s=0;s<2;s++){
  const Pose*A=nullptr;int was=0,cell=-1;double cx=0,cy=225;Sweep w;
  for(int t=0;t<total;t++){
   auto&c=R[t].actor[s];auto&K=c.k->swing;auto i=find_if(K.begin(),K.end(),[&](auto&q){return int(q[0])==c.n;});if(i==K.end()||(A&&c.n==cell&&t==was+1)){if(i!=K.end())was=t;continue;}
   if(!A||t>was+3||c.n<=cell){A=&c;cx=385-c.root;w.turn.clear();}
   const double sign=1-2*s,x=(*i)[1]-c.root+(c.x-A->x)*sign/SCALE,h=atan2((*i)[2]-cy,x-cx),r=hypot(x-cx,(*i)[2]-cy);was=t;cell=c.n;
   if(w.turn.empty()){w.turn.push_back({h,r});continue;}
   const auto l=w.turn.back();double d=remainder(h-l[0],2*M_PI);if(d<-2.4)d+=2*M_PI;arc(s,t,*A,cx,cy,l[0],l[1],d,r);w.turn.push_back({l[0]+d,r});
   for(int age=0;age<4;age++)if(t+age<total){auto&b=R[t+age].actor[s];b.sweep=w;b.sweep.alpha=(double[]){1,.52,.22,.07}[age];b.sweep.x=cx+b.root-(b.x-A->x)*sign/SCALE;b.sweep.y=cy;}}}
 vector<double> mid,gap,push(total),sx(total),sy(total);for(auto&r:R)mid.push_back((r.actor[0].shade+r.actor[1].shade)/2),gap.push_back(fabs(r.actor[0].shade-r.actor[1].shade));mid=smooth(mid,11);gap=smooth(gap,13);
 for(auto&e:E){const double amp=!strcmp(e.what,"recoil")?1:!strcmp(e.what,"clash")?1.1:!strcmp(e.what,"bind")?.7:0;static const double X[]={13,-9,7,-5,4,-3,2,-1.4,1,-.6,.3,0},Y[]={-6,5,-4,3,-2,1.5,-1,.7,-.4,.2,0,0};for(int t=0;t<12&&e.n+t<total;t++)push[e.n+t]+=.045*amp*exp(-t/4.),sx[e.n+t]+=(1-2*e.side)*amp*X[t],sy[e.n+t]+=amp*Y[t];}
 for(int n=0;n<total;n++){auto&f=R[n];const double z=min(1.165,clamp(1.17-(gap[n]-330)*.0005,1.06,1.13)+push[n]),half=640/z;f.cam[0]=clamp(mid[n],f.deck+half-F.stage.view,f.deck+F.stage.view-half);f.cam[1]=z;f.cam[2]=sx[n];f.cam[3]=sy[n];f.at=int(nearbyint(f.cam[0]));}
 for(auto&[n,p]:F.sparks)if(n<total)R[n].spark=true,R[n].sx=p[0],R[n].sy=p[1];for(int s=0;s<2;s++)pin(R,s);if(out)*out=E;return R;}
// ———— 读表 ————
shared_ptr<const Man> load(const string&path,string*why){
 // 箱子由 pack/moves.py 装：标签 1 解出来，就是原来那份表除去轮廓图的部分；轮廓图（标签 2）直接指到文件里，箱子跟着这个人一直开着
 Pack box;if(!pack_open(&box,path.c_str())){if(why)*why="没有排局的表："+path;return nullptr;}const shared_ptr<Pack> file(new Pack(box),[](Pack*k){pack_close(k);delete k;});
 size_t size=0;void*p=pack_take(&box,1,&size);const uint8_t*zip=pack_peek(&box,2);if(!p||!zip||size<16){pack_drop(p);if(why)*why="排局的表是坏的："+path;return nullptr;}
 NSData*d=pack_data(p,size);auto b=(const uint8_t*)p;const uint32_t len=*(const uint32_t*)b;
 NSDictionary*h=[NSJSONSerialization JSONObjectWithData:[NSData dataWithBytesNoCopy:(void*)(b+4) length:len freeWhenDone:NO] options:0 error:nil];if(!h){if(why)*why="排局的表读不出来："+path;return nullptr;}
 auto M=make_shared<Man>();auto&m=*M;m.raw=d;m.file=file;m.who=[h[@"who"] UTF8String];m.tag=[h[@"tag"] UTF8String];m.front=[h[@"front"] doubleValue];if(h[@"lock"]!=NSNull.null)m.lock=[h[@"lock"] doubleValue];auto num=[](id v){return v==NSNull.null||!v?0:[v doubleValue];};
 NSDictionary*K=h[@"keys"];for(NSString*n in K){
  NSDictionary*q=K[n];auto k=make_unique<Key>();k->name=n.UTF8String;k->base=k->name.substr(0,k->name.find('.'));k->man=&m;k->clip=q[@"roots"]!=NSNull.null;k->r0=k->clip?num(q[@"roots"][0]):STAND;k->r1=k->clip?num(q[@"roots"][1]):STAND;k->step=[q[@"switch"] intValue];k->reel=[q[@"reel"] intValue];k->pace=num(q[@"pace"]);k->cross=[q[@"cross"] intValue];
  for(id v in q[@"air"])k->air.push_back([v intValue]);for(id v in q[@"plant"])k->plant.push_back([v intValue]);for(NSArray*v in q[@"track"])k->sole.push_back(num(v[0])),k->body.push_back(num(v[1]));if(q[@"gait"]!=NSNull.null)for(id v in q[@"gait"])k->gait.push_back(num(v));k->walks=!k->gait.empty();for(NSArray*v in q[@"swing"])k->swing.push_back({num(v[0]),num(v[1]),num(v[2])});
  for(NSArray*f in q[@"feet"]){k->feet.push_back({});for(NSArray*v in f)k->feet.back().push_back({num(v[0]),num(v[1])});}while(k->feet.size()<k->body.size())k->feet.push_back({});m.keys[k->name]=std::move(k);}
 auto cell=[&](NSArray*c){return Cell{m.key([c[0] UTF8String]),[c[1] intValue]};};auto seq=[&](NSArray*a){Seq s;for(NSArray*c in a)s.push_back(cell(c));return s;};auto letter=[](NSString*s){return s.length>1?'X':char([s characterAtIndex:0]);};
 auto table=[&](NSDictionary*t,int stock){
  Table T;T.stock=stock;for(NSString*a in t[@"ATTACK"])for(int i=0;i<2;i++){NSArray*v=t[@"ATTACK"][a][i];T.attack[letter(a)][i]={{},seq(v[1]),cell(v[0])};}struct{NSString*n;map<char,Seq>*to;}W[]={{@"NEAR",&T.near},{@"STEP",&T.step},{@"RUSH",&T.rush}};for(auto&w:W)for(NSString*a in t[w.n])(*w.to)[letter(a)]=seq(t[w.n][a]);
  for(NSString*a in t[@"REPLY"]){NSDictionary*v=t[@"REPLY"][a];T.reply[letter(a)]={seq(v[@"pre"]),seq(v[@"post"]),cell(v[@"hit"])};}for(NSString*a in t[@"HURT"])T.hurt[letter(a)]={seq(t[@"HURT"][a][@"hit"]),seq(t[@"HURT"][a][@"post"])};
  struct{NSString*n;Seq*to;}Z[]={{@"CLASH_FAR",&T.far},{@"REPEL",&T.repel},{@"NEAR_REPEL",&T.close},{@"LOCK_PRE",&T.lockPre},{@"LOCK_STRAIN",&T.strain},{@"LOCK_WIN",&T.win},{@"LOCK_LOSE",&T.lose},{@"FELLED",&T.felled},{@"FELLED_RISE",&T.rise}};for(auto&z:Z)*z.to=seq(t[z.n]);
  for(int i=0;i<2;i++)for(int n=0;n<27;n++)T.wary[i][n]=seq(t[@"wary"][i][n]);for(NSString*k in t[@"CONTACT"])T.contact[k.UTF8String]={num(t[@"CONTACT"][k][0]),num(t[@"CONTACT"][k][1])};for(NSString*k in t[@"REACH"])T.reach[k.UTF8String]=num(t[@"REACH"][k]);
  T.lo=num(t[@"WARP"][0]);T.hi=num(t[@"WARP"][1]);T.lockX=num(t[@"LOCK_AT"][0]);T.lockY=num(t[@"LOCK_AT"][1]);T.lockWarp=num(t[@"LOCK_WARP"]);T.shoved=[t[@"SHOVED"] intValue];for(int i=0;i<2;i++)T.marks[i]=[t[@"FELL_MARKS"][i] intValue];for(NSString*a in t[@"GROUNDED"])T.grounded+=a.UTF8String;return T;};
 m.base=table(h[@"table"],[h[@"stock"] intValue]);for(NSString*w in h[@"versus"])m.versus[w.UTF8String]=table(h[@"versus"][w][@"table"],[h[@"versus"][w][@"stock"] intValue]);
 int i=0;for(NSArray*c in h[@"cells"]){auto q=cell(c);auto&v=const_cast<Key*>(q.k)->id;if(int(v.size())<=q.n)v.resize(q.n+1,-1);v[q.n]=i++;}for(NSArray*s in h[@"stocks"])m.stocks.push_back(seq(s));
 struct{NSString*n;decltype(m.strike)*to;}B[]={{@"strike",&m.strike},{@"parry",&m.parry}};for(auto&w:B)for(NSArray*r in h[w.n]){auto a=cell(r[0]);(*w.to)[{{a.k,a.n},string([r[1][0] UTF8String])+"/"+to_string([r[1][1] intValue])}]={{[r[2][0] UTF8String],[r[3][0] UTF8String]},{[r[2][1] intValue],[r[3][1] intValue],[r[4] intValue],[r[5] intValue],[r[6] intValue]}};}
 NSDictionary*A=h[@"arrays"];auto at=[&](NSString*n){return b+4+len+[A[n][0] longLongValue];};m.change=(const _Float16*)at(@"change");m.moves=(const _Float16*)at(@"moves");m.seg=(const int*)at(@"seg");m.pos=(const int*)at(@"pos");m.goal=(const int*)at(@"goal");m.first=(const int*)at(@"base");m.width=(const int*)at(@"width");m.segments=[A[@"base"][1] intValue];m.edge=(const double*)at(@"edge");m.box=(const int*)at(@"box");m.ink=(const int*)at(@"ink");m.zip=zip;for(size_t s=0;s<m.stocks.size();s++)m.closeness.push_back((const _Float16*)at([NSString stringWithFormat:@"near%zu",s]));

 static mutex gate;static map<string,NSDictionary*> kept;const string dir=path.substr(0,path.rfind('/'));NSDictionary*w;{lock_guard<mutex> l(gate);auto&q=kept[dir];if(!q)if(NSData*j=[NSData dataWithContentsOfFile:@((dir+"/win.json").c_str())])q=[NSJSONSerialization JSONObjectWithData:j options:0 error:nil];w=q[h[@"who"]];}
 if(NSArray*v=w[@"halt"])m.halt={m.key("run"+m.tag),[v[0] intValue],[v[1] intValue]};
 if(w)if((m.win.k=m.key([w[@"clip"] UTF8String]))){for(NSNumber*n in w[@"run"])m.win.run.push_back(n.intValue);for(NSString*a in @[@"A",@"B",@"C"])if(NSArray*v=w[a])m.win.from[char([a characterAtIndex:0])]={[v[0] intValue],[v[1] intValue]};}
 return M;}
}
