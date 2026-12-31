#include <algorithm>
#include <atomic>
#include <map>
#include <mutex>
#include <random>
#include "ear.h"
#include "street.h"
using namespace std;
namespace{
constexpr int ME=1,FOE=0,IDLE=24,AHEAD=6,FADE=8;constexpr double BODY=250;             // 路人在左是 0；没事时一次往下排几格；离排好的末尾还有几格就接着排；换装化几格；跑起来连剑带衣摆从中线伸出去多少像素
struct Leg{shared_ptr<const bout::Fight> f;vector<bout::Frame> R;int from=0,done=0;};      // 排好的一段，从第 from 格起；演到第 done 格算完
}
struct Street{
 NSString*root;shared_ptr<const bout::Man> man[2];unique_ptr<Melee> film;unique_ptr<Ear> ear;float volume=1;mt19937 g;unsigned seed;
 dispatch_queue_t desk=dispatch_queue_create("陆上单挑 排局",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INITIATED,0)),voice=dispatch_queue_create("陆上单挑 配音",DISPATCH_QUEUE_SERIAL);
 struct Do{int what;bool won;};
 mutex gate;vector<Do> todo;unique_ptr<Leg> next;bool loaded=false,failed=false;vector<spar::Sound> out;struct Cue{int n;double wait;vector<float> wave;};vector<Cue> cues;      // 以上几样两边都碰
 atomic<bool> idle{false};atomic<float> ink[2]={0,0};         // ink：两人眼下各画几分浓
 // 下面归画的那条线程；cooking 时后台也在读。acting：正在排的是人家吩咐的
 shared_ptr<const bout::Fight> f;vector<bout::Frame> shown;double i=0;bool cooking=false,acting=false,runs=false;double edge=0;int done=0,wins[2]={},seen[2][2]={{1<<30,1<<30},{1<<30,1<<30}};      // runs：出战的人是跑进跑出的；edge：画面右边沿离两人正中多远；seen：每个人从第几格起露面、第几格起离开
 ~Street(){dispatch_sync(desk,^{});dispatch_sync(voice,^{});}
 int pick(int n){return int(g()%unsigned(n));}
 char other(char a){return "ABC"[(a-'A'+1+pick(2))%3];}
 NSArray*cels(const vector<bout::Frame>&R){static const double STILL[]={0,1,0,0};NSMutableArray*o=[NSMutableArray array];for(auto&r:R)[o addObject:show::cel({&r},STILL)];return o;}      // 广场不跟着晃，镜头也不走
 // 排成能演的格：还没露面、已经走了的不画，换装的那几格化进化出
 Leg cook(shared_ptr<const bout::Fight> f,int from){
  Leg l;l.f=f;l.from=from;auto R=bout::settle(*f,bout::length(*f));l.done=int(R.size());if(from)show::join(R,from,shown.back());
  for(int s=0;s<2;s++)for(int n=from;n<l.done;n++){const int k=min(n-seen[s][0]+1,seen[s][1]-n);R[n].actor[s].alpha=clamp(s==ME&&runs?k:k/double(FADE),0.,1.);}l.R.assign(R.begin()+from,R.end());return l;}
 Leg act(const Do&d,int from){
  if(runs&&d.what==STREET_COME){seen[ME][0]=from;auto l=cook(bout::enter(*f,ME,edge+BODY-shown.back().actor[ME].shade),from);l.done-=IDLE;return l;}
  if(runs&&d.what==STREET_LEAVE){auto q=bout::leave(*f,ME,edge+BODY-shown.back().actor[ME].shade);seen[ME][1]=bout::now(*q);seen[FOE][1]=from+FADE;return cook(q,from);}
  if(d.what==STREET_FOE)seen[FOE][0]=from;else if(d.what==STREET_COME)seen[ME][0]=from;else if(d.what==STREET_LEAVE)seen[ME][1]=seen[FOE][1]=from+FADE;
  if(d.what>=0){auto l=cook(bout::linger(*f,IDLE),from);l.done=from+FADE;return l;}
  const int s=d.won?ME:FOE;char a="ABC"[pick(3)];auto q=f;for(int k=1+pick(2);k--;a=other(a))q=bout::strike(*q,{pick(2),a,a});q=bout::strike(*q,{s,a,other(a)});return cook(++wins[s]==2?bout::topple(*q):bout::kneel(*q),from);}
 void load(int fighter,int hero){
  string why;NSString*bad=nil;const char*name[2]={"captain",show::figure(fighter,hero)};bout::Stage ground{340,1e6};      // 路人不论原来什么样，原版开打前都换成 48 号动画包（17060）；两人打着打着最多漂开 340 像素
  bool ok=foley::open(string(root.UTF8String)+"/melee/sfx",&why);for(int k=0;k<2&&ok;k++)ok=(man[k]=show::man(root,name[k],&why))!=nullptr;
  if(ok){runs=fighter!=hero&&bout::runs(*man[ME]);f=bout::face(*man[0],*man[1],ground,{pick(2),'A','A'});auto l=cook(f,0);shown=l.R;done=l.done;film=meleeOpen(dev,root,show::score({{name[0],name[1]}},{{0,9}},show::SOLO,cels(shown),-1),&bad);ok=film!=nullptr;}if(ok)ear=ear_open(true,0);
  if(!ok)NSLog(@"陆上单挑演不了：%@",bad?:@(why.c_str()));lock_guard<mutex> l(gate);loaded=ok;failed=!ok;}
 id<MTLDevice> dev;
 void start(Do d,bool rest){                                 // 在后台排下一段：有吩咐就照做，没有就两人对着等
  cooking=true;acting=!rest;const int from=int(shown.size());dispatch_async(desk,^{auto l=make_unique<Leg>(rest?cook(bout::linger(*f,IDLE),from):act(d,from));if(rest)l->done=0;lock_guard<mutex> k(gate);next=std::move(l);});}
 void lay(Leg&l){
  f=l.f;shown.insert(shown.end(),l.R.begin(),l.R.end());done=max(done,l.done);film->lay(l.from,cels(l.R));auto R=make_shared<vector<bout::Frame>>(shown);const int from=l.from;
  dispatch_async(voice,^{const bout::Man*who[2]={man[0].get(),man[1].get()};foley::cues(*R,who,from,seed,[](double x,int){return clamp(x/700,-.6,.6);},[&](int n,double wait,bool,foley::Make make){if((*R)[n].actor[0].alpha<=0||(*R)[n].actor[1].alpha<=0)return;auto w=make();lock_guard<mutex> k(gate);cues.push_back({n,wait,std::move(w)});});});}
 void draw(id<MTLCommandBuffer>cb,id<MTLTexture>to,StreetSpot at,double dt){
  {lock_guard<mutex> l(gate);if(!loaded){idle=failed;return;}}
  unique_ptr<Leg> l;bool ask=false;Do d{};{lock_guard<mutex> k(gate);l=std::move(next);}if(l)cooking=acting=false,lay(*l);
  if(!cooking)edge=(at.edge-at.x)/at.metre*bout::PX;const int end=int(shown.size());double go=i+dt*24;if(go>=end||(int(go)>int(i)&&!film->ready(int(go))))go=min<double>(floor(i)+.99,end-.01);i=max(i,go);film->want(int(i));
  {lock_guard<mutex> k(gate);if(!cooking&&!todo.empty())d=todo.front(),todo.erase(todo.begin()),ask=true;idle=!ask&&!acting&&todo.empty()&&i>=done-1.01;
   for(auto j=cues.begin();j!=cues.end();)if(i>=j->n){out.push_back({j->wait,std::move(j->wave),false});j=cues.erase(j);}else j++;ear->loud(volume);if(!out.empty())ear->play(out);}
  if(ask)start(d,false);else if(!cooking&&end-i<AHEAD)start({},true);
  film->over(cb,to,int(i),{at.x,at.foot,at.metre});for(int s=0;s<2;s++)ink[s]=float(shown[int(i)].actor[s].alpha);}
};
Street*street_open(id<MTLDevice>device,NSString*root,int fighter,int hero,unsigned seed){
 auto s=new Street;s->dev=device;s->root=root;s->seed=seed;s->g.seed(seed);dispatch_async(s->desk,^{s->load(fighter,hero);});return s;}
void street_step(Street*s,int what){lock_guard<mutex> l(s->gate);s->idle=false;s->todo.push_back({what,false});}
void street_round(Street*s,bool won){lock_guard<mutex> l(s->gate);s->idle=false;s->todo.push_back({-1,won});}
bool street_idle(Street*s){return s->idle;}
float street_shown(Street*s,int side){return s->ink[side];}
void street_draw(Street*s,id<MTLCommandBuffer>cb,id<MTLTexture>to,StreetSpot at,double dt,float loud){s->volume=loud;s->draw(cb,to,at,dt);}
void street_close(Street*s){dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{delete s;});}
