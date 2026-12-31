#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>
#include <random>
#include "show.h"
using namespace std;
namespace show{
namespace{
struct Dice{mt19937 g;int pick(int n){return int(g()%unsigned(n));}double real(double a=0,double b=1){return a+(b-a)*(g()/4294967296.);}char other(char a,char b=0,const char*from="ABC"){string s;for(const char*c=from;*c;c++)if(*c!=a&&*c!=b)s+=*c;return s[pick(int(s.size()))];}};
// ———— 全员一对一：几对同时打，各打各的 ————
// 原版的演法见 交接/单挑规则.md 第七节：各对错开起手，每判一次交一次刀，分出胜负的一下打倒；输的跪地拄剑，赢的收势，打平的持剑相对，谁也不退场
constexpr double ROOM=340,SHAKE=.25,FRONT=5.3,BACK=8.9;      // 每对的活动半径，像素；镜头退远了震动跟着收小；前后两排离镜头几米
constexpr int TAIL=66;                                      // 报数的时候，没分出胜负的接着打这么多格，不举着剑干站
constexpr int REST=60;                                       // 最后一对分出胜负以后再留几格：跪稳、收势
Lens wide(size_t n){const double k=max<double>(0,double(n)-5);return {8.6+.34*k,3.6+.1*k,1600,203-k};}      // 人越多退得越后、站得越高。改了要连 tools/deck.py 的 FAR 一起改
// 站位：横着只定“从左到右第几份”（-1 最左，0 正中，1 最右），几米由播放器照眼下的屏幕算，宽屏站得开，窄屏站得拢，都匀。
// 前后错成两排，后排的人正好在前排的空当里。对上提督的那一对（第 0 对）站中间，别人抽签；哪几份站前排，每局也抽
vector<array<double,2>> ranks(size_t n,Dice&r){
 vector<int> seat(n);for(size_t i=0;i<n;i++)seat[i]=int(i);const int mid=int(n/2);swap(seat[0],seat[mid]);for(size_t i=n;i-->2;)swap(seat[i],seat[1+r.pick(int(i))]);
 const int front=r.pick(2);const double step=n>1?2./(n-1):0;vector<array<double,2>> P;
 for(size_t i=0;i<n;i++){const int k=seat[i];const bool rim=k==0||k==int(n)-1,ahead=(k+mid)%2==front;P.push_back({(n>1?k*step-1:0)+(rim||!i?0:r.real(-.13,.13)*step),(ahead?FRONT:BACK)+r.real(-.45,.45)});}
 return P;}
}
// 照立绘和原版动画包对的（交接/单挑规则.md 第五节）；素材目录里有几个名字和原版叫法不一样，以这张表为准。表里没有的提督，原版共用 48 号动画包
const char*figure(int id,int hero){
 static const map<int,const char*> M{{0,"raphael"},{1,"hodram"},{2,"lilu"},{3,"huamei"},{4,"saeki"},{5,"udin"},{6,"tiya"},{7,"fernand"},{8,"claudi"},{9,"fulio"},{10,"christina"},{11,"elena"},{12,"camille"},{13,"yang"},{14,"jam"},{15,"yukihisa"},{16,"genoa"},{17,"torero"},{18,"angelo"},{19,"gerhard"},{20,"emir"},{21,"gunner"},{22,"medico"},{23,"manuel"},{24,"julian"},{25,"nomad"},{28,"lihua"},{30,"rosa"},{31,"xieling"},{37,"egypt"},{42,"clifford"},{45,"barbaros"},{52,"kurushima"},{54,"escante"},{55,"munyu"},
  {26,"wright"},{29,"lopez"},{33,"daniya"},{35,"butler"},{36,"cacique"},{39,"almirante"},{44,"pasha"},{72,"blanco"},{202,"every"},{SAILOR,"sailor"}};      // 202 是埃夫里，太平洋决战的对手，见 play/lantern/lamp.h 的 LAMP_LORD
 if(id==5&&hero<4)return "udinold";auto i=M.find(id);return i==M.end()?"captain":i->second;}      // 155a0：主角是 0–3 号时，伍丁是商会提督，穿另一套
static NSString*deck(NSString*root,int ship){return [root stringByAppendingFormat:@"/melee/deck/%02d/deck.json",ship];}
shared_ptr<const bout::Man> man(NSString*root,const string&n,string*why){static mutex gate;static map<string,weak_ptr<const bout::Man>> kept;lock_guard<mutex> l(gate);auto&w=kept[n];auto m=w.lock();if(!m)w=m=bout::load(string(root.UTF8String)+"/melee/moves/"+n+".pack",why);return m;}
bool stage(NSString*root,int ship,bout::Stage&s,string*why){      // 离隔墙 0.66 米算靠墙；镜头停在隔墙里侧 2.9 米，墙进画面但不顶脸
 NSData*d=[NSData dataWithContentsOfFile:deck(root,ship)];NSDictionary*j=d?[NSJSONSerialization JSONObjectWithData:d options:0 error:nil]:nil;if(!j){if(why)*why=to_string(ship)+" 号船没有长甲板";return false;}const double h=[j[@"half"] doubleValue];s={nearbyint((h-.66)*bout::PX),nearbyint((h-2.9)*bout::PX+590)};return true;}
NSMutableDictionary*cel(const vector<const bout::Frame*>&pairs,const double*cam){
 NSMutableArray*Q=[NSMutableArray array];
 for(auto p:pairs){
  auto&f=*p;NSMutableArray*A=[NSMutableArray array],*D=[NSMutableArray array];
  for(int k=0;k<2;k++){auto&c=f.actor[k];NSMutableArray*T=[NSMutableArray array],*L=[NSMutableArray array];for(auto&t:c.trace)[T addObject:@[@(t.alpha),@(t.p[0]),@(t.p[1]),@(t.p[2]),@(t.p[3]),@(t.p[4]),@(t.p[5])]];for(auto&l:c.legs)[L addObject:@[@(l.x),@(l.push),@(l.lift)]];NSMutableArray*W=[NSMutableArray array];if(c.sweep.alpha>0){[W addObjectsFromArray:@[@(c.sweep.alpha),@(c.sweep.x),@(c.sweep.y)]];for(auto&t:c.sweep.turn)[W addObject:@(t[0])],[W addObject:@(t[1])];}
   [A addObject:@{@"key":@(c.k->name.c_str()),@"frame":@(c.n),@"x":@(c.x),@"scale":@(c.scale),@"root":@(c.root),@"foot":@(c.foot),@"flip":@(c.flip<0?k==1:c.flip==1),@"alpha":@(c.alpha),@"up":@(c.up),@"spin":@(c.spin),@"lean":@(c.lean),@"trace":T,@"sweep":W,@"legs":L}];}
  for(double d:f.dust)[D addObject:@(d)];NSMutableDictionary*q=[@{@"attacker":@(f.attacker),@"at":@(f.at),@"contact":@[@(f.x),@(f.y)],@"dust":D,@"actors":A} mutableCopy];if(f.event)q[@"event"]=@(f.event),q[@"attack"]=[NSString stringWithFormat:@"%c",f.attack];if(f.spark)q[@"spark"]=@[@(f.sx),@(f.sy)];[Q addObject:q];}
 return [@{@"cam":@[@(cam[0]),@(cam[1]),@(cam[2]),@(cam[3])],@"deck":@(pairs[0]->deck),@"pairs":Q} mutableCopy];}
void join(vector<bout::Frame>&R,int from,const bout::Frame&a){
 const auto b=R[from-1];double c[4],s[2];for(int k=0;k<4;k++)c[k]=a.cam[k]-b.cam[k];for(int k=0;k<2;k++)s[k]=a.actor[k].shade-b.actor[k].shade;
 for(int n=from;n<int(R.size())&&n<from+40;n++){auto&r=R[n];const double z=exp(-(n-from+1)/9.),q=exp(-(n-from+1)/3.);r.cam[0]+=c[0]*z;r.cam[1]+=c[1]*z;r.cam[2]+=c[2]*q;r.cam[3]+=c[3]*q;r.at=int(nearbyint(r.cam[0]));
  for(int k=0;k<2;k++){r.actor[k].shade+=s[k]*q;for(auto&v:r.actor[k].legs){const bout::Leg*u=nullptr,*w=nullptr;for(auto&m:a.actor[k].legs)if(!u||fabs(m.x-v.x)<fabs(u->x-v.x))u=&m;for(auto&m:b.actor[k].legs)if(!w||fabs(m.x-v.x)<fabs(w->x-v.x))w=&m;if(u&&w)v.push+=(u->push-w->push)*q;}}}}
NSDictionary*score(const vector<array<const char*,2>>&who,const vector<array<double,2>>&at,const Lens&lens,NSArray*frames,int ship,const vector<array<double,3>>&reach){
 NSMutableArray*P=[NSMutableArray array];for(size_t i=0;i<who.size();i++)[P addObject:@{@"who":@[@(who[i][0]),@(who[i][1])],@"at":@[@(at[i][0]),@(at[i][1])],@"reach":reach.empty()?@[]:@[@(reach[i][0]),@(reach[i][1]),@(reach[i][2])]}];
 return @{@"pairs":P,@"lens":@{@"back":@(lens.back),@"eye":@(lens.eye),@"f":@(lens.f),@"horizon":@(lens.horizon)},@"frames":frames,@"deck":ship<0?@"":[NSString stringWithFormat:@"melee/deck/%02d/deck.json",ship]};}
bool boards(NSString*root,int ship){return [NSFileManager.defaultManager fileExistsAtPath:deck(root,ship)];}
shared_ptr<Show> crew(NSString*root,const vector<Pair>&pairs,unsigned seed,int ship,string*why){
 if(!foley::open(string(root.UTF8String)+"/melee/sfx",why))return nullptr;auto s=make_shared<Show>();bout::Stage st;const size_t n=pairs.size();if(!n||!stage(root,ship,st,why))return nullptr;s->seed=seed;st.rail=ROOM;for(auto&p:pairs)for(auto w:{p.me,p.foe}){auto m=man(root,w,why);if(!m)return nullptr;s->men.push_back(m);}
 vector<shared_ptr<bout::Fight>> F(n);auto out=F.data();auto in=pairs.data();auto men=s->men.data();
 dispatch_apply(n,DISPATCH_APPLY_AUTO,^(size_t i){
  Dice r{mt19937(seed+unsigned(i)*7919)};auto&a=*men[2*i];auto&b=*men[2*i+1];const int won=in[i].won,k=in[i].rounds+4+r.pick(4);vector<bout::Exchange> chain{{0,'A','A'}};double best=1e9;      // 原版多半一两次就判完，只有一两秒；交刀不算数，先垫四到七下才像在打
  for(int side:{0,1})for(char c:{'A','B','C'})if(const double d=bout::opening(a,b,st,{side,c,c});d<best)best=d,chain[0]={side,c,c};      // 开场隔多远由第一招反推：挑起手最近的，免得一上来就站进邻组
  for(char last=chain[0].attack;int(chain.size())<k;){const bool fin=int(chain.size())==k-1,end=fin&&won<2;const char c=r.other(last,0,fin&&won==2?"AB":"ABC");last=c;chain.push_back({end?won:r.pick(2),c,end?r.other(c):c});}      // 打平的最后一下不用 C：蹲下闪开，没人追就要蹲着慢慢起身
  out[i]=bout::fight(a,b,st,chain,won<2,int(nearbyint(r.pick(11)*24/17.)),{},won<2?int(count_if(in,in+i,[&](auto&q){return q.won<2&&men[2*(&q-in)+q.won]==men[2*i+won];})):0);});      // 起手错开：原版 rand(11) 步，每步 17 分之一秒
 int end=0,least=1<<30;for(size_t i=0;i<n;i++)if(in[i].won<2)end=max(end,bout::last(*F[i]));else least=min(least,bout::last(*F[i]));end=end?end+REST:least;s->settle=end;const int full=end+TAIL;
 dispatch_apply(n,DISPATCH_APPLY_AUTO,^(size_t i){                     // 平手的：在后面续上几招，盖过报数那一段
  if(in[i].won<2||bout::last(*out[i])>=full)return;Dice r{mt19937(seed+unsigned(i)*7919+31)};auto f=out[i];char last='A';while(bout::last(*f)<full){const char c=r.other(last,0,"ABC");last=c;f=bout::strike(*f,{r.pick(2),c,c});}out[i]=f;});
 end=full;s->pairs.resize(n);auto to=s->pairs.data();dispatch_apply(n,DISPATCH_APPLY_AUTO,^(size_t i){to[i]=bout::settle(*out[i],max(end,bout::length(*out[i])));to[i].resize(end);});      // 续打的那几对多半打过了头，排完再裁齐
 const Lens l=wide(n);Dice r{mt19937(seed)};auto spots=ranks(n,r);vector<array<double,3>> reach;vector<array<const char*,2>> who;
 for(size_t i=0;i<n;i++){                                    // 打着打着会漂：平时在哪、最左最右走到哪（米），播放器拿去对准位子，不出画面
  double lo=1e9,hi=-1e9,sum=0;for(auto&f:s->pairs[i]){for(auto&a:f.actor)lo=min(lo,a.shade/bout::PX),hi=max(hi,a.shade/bout::PX);sum+=(f.actor[0].shade+f.actor[1].shade)/2/bout::PX;}reach.push_back({sum/s->pairs[i].size(),lo,hi});
  s->at.push_back({spots[i][0]*5,spots[i][1]});who.push_back({pairs[i].me,pairs[i].foe});if(pairs[i].won<2)s->falls.push_back({bout::last(*F[i]),int(i),pairs[i].won});}
 vector<array<double,4>> cam(end,{0,1,0,0});for(int k=0;k<end;k++)for(auto&p:s->pairs)for(int j=2;j<4;j++)cam[k][j]+=SHAKE*p[k].cam[j];s->frames=end;NSMutableArray*G=[NSMutableArray array];for(int k=0;k<end;k++){vector<const bout::Frame*> Q;for(auto&p:s->pairs)Q.push_back(&p[k]);[G addObject:cel(Q,cam[k].data())];}auto q=[score(who,spots,l,G,ship,reach) mutableCopy];q[@"seed"]=@(seed);s->score=q;return s;}
}
