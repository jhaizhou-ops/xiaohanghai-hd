#include <algorithm>
#include <mutex>
#include <random>
#include "brawl.h"
#include "../roster105.h"
using namespace std;
namespace brawl{
namespace{
constexpr double FLY=.55,CRY=1.7,TOLD=2.6;                   // 盾牌飞多久；一句喊多久；收场大字留多久
const char*line(int id,int kind,bool other=false){const int t=id>=0&&id<People105?min(8,int(tone105[id])):0;return cry105[kind==melee::CRY_YELL?other:kind+1][t];}
struct Cue{int n;double wait;foley::Ready wave;float side[2];};
struct Live:Brawl{
 shared_ptr<show::Show> s;unique_ptr<Melee> film;Look L;double i=0;bool hurry=false;string meet;vector<Cue> cues;mutex gate;dispatch_queue_t voice;
 struct Turn{int at,pair,side;const char*say;};vector<Turn> turns;size_t next=0,spoke=0;vector<Turn> falls;      // 该谁喊了；谁在第几格分出胜负，按先后排
 ~Live(){dispatch_barrier_sync(voice,^{});}
 int now()const{return min(int(i),s->frames-1);}
 bool ready()override{return film->ready(0);}
 bool settled()override{return film->ready(now())&&film->ready(min(now()+2,s->frames-1));}
 const Look&look()override{return L;}
 MeleeStats stats()override{return film->stats();}
 void land(const Turn&t,bool fly){L.fly.push_back({t.side,L.wins[t.side]++,fly?0.:FLY,t.pair,(s->pairs[t.pair][t.at].actor[0].shade+s->pairs[t.pair][t.at].actor[1].shade)/2});}
 void step(double dt,bool fast)override{
  if(L.mode==DONE)return;hurry=fast;const double r=fast?2:1;if(L.mode==READY)L.mode=FIGHT;L.said+=dt;if(L.said>CRY)L.say="";for(auto&q:L.fly)q.age=min(FLY,q.age+dt*r);
  if(L.mode==TALLY){L.told+=dt;if(L.told>TOLD)L.mode=DONE;}
  double to=min(i+dt*24*r,s->frames-1.);film->want(int(i));if(int(to)>int(i)&&!film->ready(int(to))){stalls++;to=floor(i)+.99;}i=max(i,to);film->want(now());
  while(next<falls.size()&&falls[next].at<=i)land(falls[next++],true);
  while(spoke<turns.size()&&turns[spoke].at<=i){auto&t=turns[spoke++];L.say=t.say;L.pair=t.pair;L.side=t.side;L.said=0;}
  if(L.mode==FIGHT&&i>=s->settle-1.001)L.mode=TALLY,L.told=0;}
 void skip()override{if(L.mode>=TALLY)return;while(next<falls.size())land(falls[next++],false);spoke=turns.size();L.say="";i=s->settle-1;L.mode=TALLY;L.told=0;lock_guard<mutex> l(gate);cues.clear();}
 bool draw(id<MTLCommandBuffer>cb,id<MTLTexture>to,Vista v)override{if(!film->ready(now()))return false;for(auto&q:L.fly)v.flare=max(v.flare,.8f*powf(max(0.,1-q.age/FLY),2));if(L.mode>=TALLY)v.told=L.told;film->inset=inset;film->draw(cb,to,now(),v);return true;}      // 有人倒下，帆后的火亮一下
 simd_float3 head(int pair,int side)override{auto&a=s->pairs[pair][now()].actor[side];return film->place(now(),{float(a.shade),330},pair);}
 void hear(vector<spar::Sound>&o)override{lock_guard<mutex> l(gate);for(auto j=cues.begin();j!=cues.end();)if(i>=j->n){vector<float> w(j->wave->size());for(size_t k=0;k<w.size();k++)w[k]=(*j->wave)[k]*j->side[k&1];o.push_back({j->wait/(hurry?2:1),std::move(w),false});j=cues.erase(j);}else j++;}
};
}
shared_ptr<Brawl> open(id<MTLDevice>dev,NSString*root,const MeleeEnter&e,const melee::Tale&t,string*why){
 auto b=make_shared<Live>();const int N=int(t.pairs.size());b->voice=dispatch_queue_create("群战 配音",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INITIATED,0));
 vector<int> order,seat(N);for(bool lord:{true,false})for(int i=0;i<N;i++)if(t.pairs[i].lord==lord)seat[i]=int(order.size()),order.push_back(i);      // 对上敌提督的那一对站中间
 const int hero=e.mine[e.me].id;vector<show::Pair> P;for(int i:order){auto&p=t.pairs[i];P.push_back({show::figure(e.mine[p.mine].id,hero),show::figure(p.lord?e.lord.id:show::SAILOR,hero),p.rounds,p.won});}
 if(!(b->s=show::crew(root,P,e.seed,e.type[0],why)))return nullptr;auto&s=*b->s;
 for(auto&f:s.falls)b->falls.push_back({f[0],f[1],f[2],""});sort(b->falls.begin(),b->falls.end(),[](auto&x,auto&y){return x.at<y.at;});mt19937 g(e.seed);auto pick=[&](unsigned n){return g()%n==0;};
 if(e.mode==MELEE_FLAGSHIP){                                 // 原版一对打完才上下一对，喊在上场前；这里同时打，就跟着分出胜负的先后喊
  for(int k=0;k<N;k++)if(auto&c=t.pairs[k].cry;c.side>=0){const int at=k==0?8:k<=int(b->falls.size())?b->falls[k-1].at+14:b->falls.empty()?8:b->falls.back().at+14;b->turns.push_back({at,seat[k],c.side,line(c.side?show::SAILOR:e.mine[t.pairs[k].mine].id,c.kind,pick(2))});}
 }else for(auto&f:b->falls)if(!f.side&&pick(5))b->turns.push_back({f.at+10,f.pair,0,line(e.mine[t.pairs[order[f.pair]].mine].id,melee::CRY_YELL)});      // 1ee28：我方赢的，五回里喊一回
 if(e.mode==MELEE_FLAGSHIP&&t.duelist>=0)for(auto&f:b->falls)if(t.pairs[order[f.pair]].lord){      // 1ce38：赢了敌提督本人的认出他来，必喊，喊完接单挑。和这句撞上的别的喊话就不说了
  const int id=e.mine[t.duelist].id,tone=id>=0&&id<People105?min(8,int(tone105[id])):0;b->meet=talk105[5][tone];if(auto k=b->meet.find("%s");k!=string::npos)b->meet.replace(k,2,e.lord.id>=0&&e.lord.id<People105?called105[e.lord.id]:"");
  const int hold=int(CRY*24),at=min(f.at+10,s.settle-hold);b->turns.erase(remove_if(b->turns.begin(),b->turns.end(),[&](auto&q){return abs(q.at-at)<hold;}),b->turns.end());
  b->turns.push_back({at,f.pair,0,b->meet.c_str()});stable_sort(b->turns.begin(),b->turns.end(),[](auto&x,auto&y){return x.at<y.at;});break;}
 b->turns.erase(remove_if(b->turns.begin(),b->turns.end(),[&](auto&q){return q.at>s.settle-int(CRY*24);}),b->turns.end());      // 报数的大字出来以前都得说完
 b->L.of=N;NSString*bad=nil;if(!(b->film=meleeOpen(dev,root,s.score,&bad))){if(why)*why=bad.UTF8String;return nullptr;}
 auto L=b.get();const double loud=1.5/sqrt(max(1,N));for(int i=0;i<N;i++)dispatch_async(b->voice,^{const bout::Man*who[2]={L->s->men[2*i].get(),L->s->men[2*i+1].get()};const double x=clamp(L->s->at[i][0]/8,-.7,.7);
  foley::stock(L->s->pairs[i],who,e.seed+i*101,[&](int n,double wait,foley::Ready w){lock_guard<mutex> l(L->gate);if(n>=int(L->i))L->cues.push_back({n,wait,w,{float(loud*sqrt(1-x)/32767),float(loud*sqrt(1+x)/32767)}});});});
 return b;}
}
