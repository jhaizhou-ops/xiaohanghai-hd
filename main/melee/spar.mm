#include <algorithm>
#include <atomic>
#include <cmath>
#include <map>
#include <mutex>
#include <random>
#include "spar.h"
#include "spell.h"
#include "heft.h"
#include "../app/options.h"
#include "../app/input.h"
#include "../roster105.h"
using namespace std;
namespace spar{
namespace{
// ———— 奥义 ————
typedef vector<NSDictionary*> Notes;                         // 一次奥义每一格的说明，见 tools/bake_spell.py
double num(NSDictionary*d,NSString*k,double none=0){id v=d[k];return v?[v doubleValue]:none;}
bout::Scene scene(shared_ptr<const spell::Book> book,int before,int side,bool last,shared_ptr<Notes> notes,shared_ptr<const bout::Man> guest){
 auto&r=spell::rule(*book);bout::Scene s{before,side,last?r.stop:r.end,last,r.land,r.room,r.reach,r.cut,r.calm,r.kneel,r.meet,nullptr,guest};notes->resize(s.total);
      // away：沙海的沙扫过他身上正好是第 20 和 178 格，换装藏在沙里
 s.pose=[=](int k,double gap,bout::Act&a,bout::Act&b){spell::Tune t;t.gap=gap;NSDictionary*q=(*notes)[k]=spell::note(*book,side,last,k,t);auto fill=[](NSDictionary*d,bout::Act&c){if(d[@"key"])c.key=[d[@"key"] UTF8String];c.n=int(num(d,@"frame",c.n));c.x=num(d,@"x",c.x);c.alpha=num(d,@"alpha",c.alpha);c.up=num(d,@"up",c.up);c.lean=num(d,@"lean",c.lean);c.spin=num(d,@"spin",c.spin);c.foot=num(d,@"foot",c.foot);c.scale=num(d,@"scale",c.scale);c.flip=int(num(d,@"flip",c.flip));};
  a.away=k>=20&&k<178;fill(q[@"self"],a);fill(q[@"foe"],b);return num(q,@"shake");};return s;}
vector<double> through(const vector<double>&x,const vector<double>&y,int n){      // 过这几点的一条顺滑的线，不冲过头（pchip），取第 0 到 n-1 格
 const int m=int(x.size());vector<double> h(m-1),d(m-1),s(m);for(int i=0;i+1<m;i++)h[i]=x[i+1]-x[i],d[i]=(y[i+1]-y[i])/h[i];auto tip=[](double h0,double h1,double a,double b){const double v=((2*h0+h1)*a-h0*b)/(h0+h1);return v*a<=0?0:a*b<=0&&fabs(v)>3*fabs(a)?3*a:v;};
 if(m==2)s[0]=s[1]=d[0];else{for(int i=1;i+1<m;i++)if(d[i-1]*d[i]>0){const double a=2*h[i]+h[i-1],b=h[i]+2*h[i-1];s[i]=(a+b)/(a/d[i-1]+b/d[i]);}s[0]=tip(h[0],h[1],d[0],d[1]);s[m-1]=tip(h[m-2],h[m-3],d[m-2],d[m-3]);}
 vector<double> o;for(int k=0,i=0;k<n;k++){const double t=min<double>(k,x[m-1]);while(i+2<m&&t>x[i+1])i++;const double u=(t-x[i])/h[i],v=1-u;o.push_back(y[i]*(1+2*u)*v*v+s[i]*h[i]*u*v*v+y[i+1]*u*u*(3-2*u)-s[i+1]*h[i]*u*u*v);}return o;}
// 镜头照奥义的关键格走，挨着的普通镜头两头接顺；换甲板、窗口也在这里定。返回每格贴图窗口的中心
vector<double> film(vector<bout::Frame>&F,const bout::Played&p,NSDictionary*lens,bool roam,double wide){
 const int a=p.start,n=p.total;const double home=[lens[@"home"] doubleValue],mid=(p.home+p.land)/2,slack=max(0.,wide-872);vector<double> ks{0},v[3]={{F[a].cam[0]},{F[a].cam[1]},{0}},at;for(NSArray*q in lens[@"key"]){ks.push_back([q[0] doubleValue]);for(int i=0;i<3;i++)v[i].push_back([q[i+1] doubleValue]+(i?0:p.home));}for(auto&c:v)c=through(ks,c,n);
 const bout::Frame*end=a+n<int(F.size())?&F[a+n]:nullptr;static const double X[]={13,-9,7,-5,4,-3,2,-1.4,1,-.6,.3,0},Y[]={-9,7,-5,4,-3,2,-1.4,1,-.6,.3,0,0};const int g=1-2*p.side;
 for(int k=0;k<n;k++){
  auto&f=F[a+k];double x=v[0][k],z=v[1][k],y=v[2][k],sx=f.cam[2],sy=f.cam[3];if(end&&k>home){double t=(k-home)/(n-home);t=t*t*(3-2*t);x+=(end->cam[0]-x)*t;z+=(end->cam[1]-z)*t;y*=1-t;}
  for(NSArray*h in lens[@"hits"])if(const int t=int(k-[h[0] doubleValue]);k>=[h[0] doubleValue]&&t<12)sx-=g*[h[1] doubleValue]*X[t],sy+=[h[1] doubleValue]*Y[t];
  const double d=f.deck,c=nearbyint(d+clamp(mid-d,-slack,slack)),lo=roam?d-wide:max(c-872,d-wide),hi=roam?d+wide:min(c+872,d+wide),half=640/z,pad=max(0.,min(fabs(sx)/z,(hi-lo)/2-half));x=min(max(x,half+lo+pad),hi-half-pad);if(fabs(x)+half+fabs(sx)/z>hi)sx=min(max(sx,-pad*z),pad*z);
  f.cam[0]=x;f.cam[1]=z;f.cam[2]=sx;f.cam[3]=y+sy;f.at=int(nearbyint(x));at.push_back(roam?f.at:c);}
 return at;}
NSDictionary*table(NSString*root,NSString*name){NSData*j=[NSData dataWithContentsOfFile:[root stringByAppendingFormat:@"/melee/spell/%@.json",name]];return j?[NSJSONSerialization JSONObjectWithData:j options:0 error:nil]:nil;}
// 把一次奥义的说明落到这一局的格子里
typedef map<int,array<NSDictionary*,2>> More;                // 给某一格添的东西：整格的、两个人的
foley::Stem enact(NSString*root,vector<bout::Frame>&F,const bout::Man&foe,const bout::Played&p,const string&who,const spell::Book&book,const Notes&notes,const vector<double>&at,More&more){
 auto&r=spell::rule(book);NSDictionary*limb=r.limbs?table(root,@"limbs"):nil;NSString*art=[root stringByAppendingString:@"/qa/boarding/solo/fray/"];
 for(int k=0;k<p.total;k++){
  auto&f=F[p.start+k];NSDictionary*q=notes[k];NSMutableDictionary*g=[@{@"oat":@(at[k])} mutableCopy],*h=[NSMutableDictionary dictionary];auto shift=[&](NSDictionary*d,NSArray*names){NSMutableDictionary*o=[d mutableCopy];for(NSString*n in names)if(o[n])o[n]=@([o[n] doubleValue]+p.home);for(NSString*n in @[@"img",@"front"])if(o[n])o[n]=[art stringByAppendingString:o[n]];return o;};
  f.attacker=[q[@"attacker"] intValue];f.hush=num(q,@"hush",num(q,@"mood"));if([q[@"event"] length]){f.event="ougi";f.attack=char([q[@"attack"] characterAtIndex:0]);f.x=p.home+[q[@"contact"][0] doubleValue];f.y=[q[@"contact"][1] doubleValue];}for(NSNumber*d in q[@"dust"])f.dust.push_back(p.home+d.doubleValue);
  for(NSString*n in @[@"mood",@"ink",@"noshade"])if(q[n])g[n]=q[n];for(NSString*n in @[@"shade",@"mirror"])if(q[n])h[n]=q[n];if([q[@"dry"] intValue])h[@"dry"]=@YES;if(NSArray*d=q[@"spark"])h[@"spark"]=@[@(p.home+[d[0] doubleValue]),d[1]];
  double sky=0;for(NSString*n in @[@"scene",@"shatter"])if(q[n]){NSDictionary*w=g[n]=shift(q[n],@[@"x",@"ox",@"px",@"inkx"]);const double x=[w[@"x"] doubleValue];sky=x+(f.cam[0]-x)*.86-p.home;}      // 画里远处的东西跟着天走，不跟地走
  if(NSArray*t=q[@"title"]){NSMutableArray*c=[t mutableCopy];c[0]=[art stringByAppendingString:t[0]];g[@"title"]=c;}if(NSArray*a=q[@"props"]){NSMutableArray*o=[NSMutableArray array];for(NSArray*c in a){NSMutableArray*b=[c mutableCopy];b[0]=[art stringByAppendingString:c[0]];b[1]=@([c[1] doubleValue]+p.home);[o addObject:b];}g[@"props"]=o;}
  NSMutableDictionary*z=[@{@"who":@(who.c_str()),@"side":@(p.side),@"last":@(p.last),@"k":@(k),@"gap":@(fabs(p.foe-p.home)),@"sky":@(sky),@"at":@(at[k]-p.home),@"foe":@(bout::tag(foe).c_str())} mutableCopy];if(r.limbs){auto&c=F[p.start+min(k,r.calm-1)].actor[1-p.side];if(NSArray*l=limb[@(c.k->name.c_str())][[@(c.n) stringValue]])z[@"limb"]=l;}g[@"spell"]=z;more[p.start+k]={g,h};}
 const string name=who+to_string(int(p.last)),base=string(root.UTF8String)+"/melee/spell/sound/"+name;NSDictionary*v=table(root,@"sound")[@(name.c_str())];auto path=[&](NSString*k){return v[k]?base+"."+k.UTF8String+".m4a":string();};return {path(@"dry"),path(@"clean"),{num(v,@"dry"),num(v,@"clean")},p.side==1};}
// ———— 一局 ————
constexpr double FPS=24;
constexpr int HOLD=4,LEAD=5;                                // 他出刀，离碰上还有几格时慢下来；几条岔路开头各先备几格
constexpr double CREEP=2.4,HANG=.8,BRINK=7,CALLING=1.35; // BRINK、CALLING：三连以后，这一段的最后几格放慢了走，等他点几秒
constexpr double SEAL=86;                          // 等人的时候只挪这么几格：轮到我攻时头几格几条岔路都一样；他举着刀时几乎定住
struct Leg{                                                  // 排好的一段：接在第 from 格后面
 shared_ptr<const bout::Fight> f;int from=0,end=0,cue=0;vector<bout::Frame> R;NSMutableArray*cels=nil;bout::Build foe{};shared_ptr<vector<float>> song;};
struct Plan{int side=0,kind=0;char aim='A';bool sham=false;bool art=false,last=false,settled=false,done=false,laid=false,burst=false;melee::Blow blow{};Leg one;map<string,Leg> legs;};      // 下一招：谁、什么招、出哪一式；last 是收场；settled 是不用等人，blow 和 one 都定了；不然 one 先演着，legs 是几条岔路；laid 是已经接在后面备图了；sham 是有假动作：one 举的是假的那一处，legs["sham"] 从那儿转成真的
struct Cue{int n;double wait;vector<float> wave;bool hush;}; // 演到第 n 格再过几秒响
dispatch_queue_t line(const char*name){return dispatch_queue_create(name,dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INTERACTIVE,0));}
struct Live:Duel{
 NSString*root;melee::Duel rule;shared_ptr<const bout::Man> man[2],guest[2];const char*name[2];bout::Stage ground;unique_ptr<Melee> film;mt19937 g;Look L;
 Leg now;vector<bout::Frame> shown;                           // 正在演的这一段；已经交给播放器的每一格
 shared_ptr<const bout::Fight> before;melee::Blow blow{};      // 这一招还没定时，前一招打完的样子；眼下这一下
 double i=0,slow=0,span=1,rest=0,tail=0;bool green=false,byHand=false,shammed=false,fooled=false;int shams=0,told=0,stung=0,dire=0;double lure=0;vector<double> took[4];bool keyed=false;      // green：头几场，手下留情；byHand：玩家自己出过手；shammed：这一招的假动作转过去了；fooled：上了当；shams：这一局见过几回；lure：假的那一处还停多久；told、took、stung：给他看过几次刀、点中的各用了几秒、上过几回当，打完记进日志
 bool ended=false,landed=true,plan_burst=false,called=false,hurry=false,automatic=false,jump=false;char early=0;Spot poke;      // early：上一招还没打完就先点的；poke：他还没举到位就先点的
 vector<char> mine;struct Past{char kind;bool hit;};vector<Past> his;      // 我用过的招；他用过的招中没中
 dispatch_queue_t desk=line("看招 排局"),voice=line("看招 配音");shared_ptr<Plan> plan;mutex gate;vector<Cue> cues;vector<Sound> out;atomic<int> busy{0};unsigned seed;
 Live(const MeleeEnter&e,int who,unsigned dice):rule(e,who,dice),g(dice*2654435761u+17),tongue(dice*40503u+5){for(int k=0;k<2;k++)born[k]=melee::blade(rule.b.who[k]);}
 ~Live(){dispatch_sync(desk,^{});dispatch_barrier_sync(voice,^{});}
 int pick(int n){return int(g()%unsigned(n));}
 char draw(const double*w){double r=(g()/4294967296.)*(w[0]+w[1]+w[2]);for(int k=0;k<3;k++)if((r-=w[k])<0)return char('A'+k);return 'C';}
 double foeSkill()const{return melee::blade(rule.b.who[1]);}
 // 他的习惯：砍中了爱再来一次，被挡开就换；我老用一招，他就防那招，剑术越高越会防
 char foeAims(){double w[]={.34,.38,.28};if(!his.empty())w[his.back().kind-'A']*=his.back().hit?1.7:.45;return draw(w);}
 char foeGuards(){double w[]={1,1,1};const size_t n=mine.size();if(n){w[mine[n-1]-'A']+=clamp((foeSkill()-150)/50,0.,3.)*.5+.5;if(n>1&&mine[n-1]==mine[n-2])w[mine[n-1]-'A']+=1;}return draw(w);}
 static char other(char a){return a=='A'?'B':a=='B'?'C':'A';}
 int born[2]={};int gap()const{return born[1]-born[0];}         // 他比我高多少，照上场那一刻的剑术：受了伤本事打折，不能越打越难
 // 他这一刀防不住，这一场就输了：骰子抄一份，把没防住先掷一遍，和待会儿真掷的是同一下
 bool fatal()const{if(!plan||!plan->side||plan->settled)return false;auto r=rule;r.land(1,plan->kind);return r.over();}
 double patience()const{return heft::window(gap(),fooled,fatal());}
 double chance(){return g()/4294967296.;}
 bool wards(char z){return foeGuards()==z||(!green&&!plan->burst&&plan->kind!=3&&chance()<heft::GUARD);}      // 我砍这一处，他防不防得住
 // ———— 排 ————
 // 一段排好以后变成能演的格。全程重新钉脚、走镜头，已经演过的不动，接缝处的差几格里匀掉
 Leg cook(shared_ptr<const bout::Fight> f,int from,const bout::Frame*seam,const char*art=nullptr,shared_ptr<Notes> notes=nullptr,shared_ptr<const spell::Book> book=nullptr){
  Leg l;l.f=f;l.from=from;auto R=bout::settle(*f,bout::length(*f));l.end=int(R.size());More more;
  if(art){auto&p=bout::played(*f).back();spell::Tune t;t.gap=fabs(p.foe-p.home);const auto at=::spar::film(R,p,spell::lens(*book,p.side,p.last,t),spell::rule(*book).roam,ground.view);l.song=make_shared<vector<float>>(foley::song(enact(root,R,*man[1-p.side],p,art,*book,*notes,at,more)));l.cue=p.start+p.calm;}
  else l.cue=bout::cue(*f);
  if(seam&&from>0)show::join(R,from,*seam);
  l.R.assign(R.begin()+from,R.end());l.cels=[NSMutableArray arrayWithCapacity:l.R.size()];
  for(int n=from;n<l.end;n++){auto*d=show::cel({&R[n]},R[n].cam);if(auto j=more.find(n);j!=more.end())[d addEntriesFromDictionary:j->second[0]],[d[@"pairs"][0] addEntriesFromDictionary:j->second[1]];[l.cels addObject:d];}
  return l;}
 // 下一招归谁已经掷出来了，在后台把几种可能都排好
 void ahead(int side,int kind){
  auto p=plan=make_shared<Plan>();p->side=side;p->kind=kind;const bool sure=p->burst=rule.burst;const string who=guest[side]?"udin":name[side];const bout::Frame seam=shown.back();const int from=int(shown.size());auto f=now.f;string why;
  if(kind==3)if(auto book=spell::open(root,who,&why)){      // 奥义破不了，扣多少现在就掷
   p->art=p->settled=true;p->blow=rule.land(side,kind);p->last=rule.over();busy++;
   dispatch_async(desk,^{auto notes=make_shared<Notes>();auto h=bout::perform(*f,scene(book,0,side,p->last,notes,guest[side]));p->one=cook(h,from,&seam,who.c_str(),notes,book);finish(p);});return;}
  if(side){p->aim=foeAims();const char a=p->aim;p->settled=automatic||kind==3;const bool held=automatic&&rule.luck(kind);if(p->settled)p->blow=strike(side,kind,held);const bool lie=!p->settled&&!green&&chance()<heft::sham(gap());const char x=pick(2)?other(a):other(other(a)),y=x==other(a)?other(other(a)):other(a);busy++;
   dispatch_async(desk,^{if(p->settled)p->one=cook(bout::strike(*f,{1,a,held?a:other(a)}),from,&seam);
     else if(lie&&(this->feint(*p,f,x,a,from,seam)||this->feint(*p,f,y,a,from,seam)));      // 哪种转法都接不顺，就老老实实出这一招
     else{p->one=cook(bout::strike(*f,{1,a,other(a)},true),from,&seam);const int tell=max(from,p->one.cue-HOLD);p->one.foe=bout::build(*p->one.f,1,tell);p->legs["held"]=cook(bout::parry(*p->one.f,tell),tell+1,&p->one.R[tell-from]);}
     finish(p);});}
  else{const bool set=automatic||sure;const char a=set?char('A'+pick(3)):0;p->settled=set;const bool held=!sure&&automatic&&rule.luck(kind);if(set)p->aim=a,p->blow=strike(side,kind,held);const char last=mine.empty()?'A':mine.back();busy++;
   dispatch_async(desk,^{if(a)p->one=cook(bout::strike(*f,{0,a,held?a:other(a)}),from,&seam);
     else{for(char z:{last,'A','B','C'})for(bool b:{false,true})if(auto&l=p->legs[string(1,z)+(b?"1":"0")];!l.f)l=cook(bout::strike(*f,{0,z,b?z:other(z)}),from,&seam);p->one=p->legs[string(1,last)+"0"];p->one.foe=bout::build(*f,1,from-1);}
     finish(p);});}}
 // 先举到 x 那一处，半路转成 a。动作接不顺、转得太急看不清、刀没挪开多少的，不要
 bool feint(Plan&p,shared_ptr<const bout::Fight> f,char x,char a,int from,const bout::Frame&seam){
  auto one=bout::strike(*f,{1,x,other(x)},true);const int tell=max(from,bout::cue(*one)-HOLD);double rough=0;auto turned=bout::divert(*one,tell,{1,a,other(a)},12,true,&rough);const int again=bout::cue(*turned)-HOLD;if(rough>60||again-tell<5||again-tell>16)return false;
  const auto was=bout::build(*one,1,tell),now=bout::build(*turned,1,again);if(hypot(now.bladeX-was.bladeX,now.bladeY-was.bladeY)<120)return false;
  p.one=cook(one,from,&seam);p.one.foe=was;auto&l=p.legs["sham"]=cook(turned,tell+1,&p.one.R[tell-from]);l.foe=now;p.legs["held"]=cook(bout::parry(*turned,again),again+1,&l.R[again-tell-1]);p.sham=true;return true;}
 melee::Blow strike(int side,int kind,bool held){            // 防住了：自己打的时候，力气差得多的还震掉一点，不会因此倒下
  if(!held)return rule.land(side,kind);auto&d=rule.b.who[1-side];melee::Blow b{side,kind,0,d.hp,d.health};if(automatic)return b;
  b.chip=min(max(0,d.hp-1),heft::chip(side?gap():-gap(),(melee::blade(rule.b.who[side])/8+3)*(kind==1?1.5:1)));b.left=d.hp-=b.chip;return b;}
 void close(){                                               // 最后一下打完了：倒下、收势
  auto p=plan=make_shared<Plan>();p->last=p->settled=true;auto f=now.f;const bout::Frame seam=shown.back();const int from=int(shown.size());busy++;dispatch_async(desk,^{p->one=cook(bout::topple(*f),from,&seam);finish(p);});}
 void finish(shared_ptr<Plan> p){lock_guard<mutex> l(gate);p->done=true;busy--;}
 bool planned(){lock_guard<mutex> l(gate);return plan&&plan->done;}
 // 从第 from 格起换成这一段：格子交给播放器去备，该响的去配
 void lay(const Leg&l,int from){
  shown.resize(from);shown.insert(shown.end(),l.R.begin()+(from-l.from),l.R.end());film->lay(from,[l.cels subarrayWithRange:NSMakeRange(from-l.from,l.end-from)]);film->want(max(0,int(i)));voices(from);}
 // ———— 声音 ————
 double pan(double x,int n)const{return clamp((x-shown[n].at)/700,-.6,.6);}
 void voices(int from){                                      // 这一段里每件该响的事，在后台配好
  {lock_guard<mutex> l(gate);cues.erase(remove_if(cues.begin(),cues.end(),[&](auto&c){return c.n>=from;}),cues.end());}
  auto add=[this,from](int n,double wait,bool hush,foley::Make make){dispatch_async(voice,^{auto w=make();lock_guard<mutex> l(this->gate);if(n>=from)this->cues.push_back({n,wait,std::move(w),hush});});};
  if(now.song){auto s=now.song;add(now.from,0,false,^{return *s;});}
  const bout::Man*who[2]={man[0].get(),man[1].get()};foley::cues(shown,who,from,seed,[&](double x,int n){return pan(x,n);},add);}
 void sound(vector<float> w){lock_guard<mutex> l(gate);out.push_back({0,std::move(w),false});}
 // 点下去就要响的几声：现混一声手机上要五十来毫秒，正好顿在相撞、破招那一刻。开局在后台按左右五个位置先混好，用时取最近的；没备好才现混
 enum Bell{MEETING,SEALED,PARRY};struct Rack{mutex gate;map<int,vector<float>> wave;};shared_ptr<Rack> rack=make_shared<Rack>();bool racked=false;
 static vector<float> toll(Bell b,double p,unsigned seed){return b==PARRY?foley::hit("bind",'B',p,0,seed):foley::hit("clash",'B',p,b==SEALED,b==SEALED?seed+7:seed);}
 void forge(vector<int> keys){auto k=rack;const unsigned d=seed;dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{for(int q:keys){auto w=toll(Bell(q/5),(q%5-2)*.3,d);lock_guard<mutex> l(k->gate);k->wave[q]=std::move(w);}});}
 void chime(Bell b,double p){const int q=b*5+clamp(int(lround(p/.3))+2,0,4);{lock_guard<mutex> l(rack->gate);auto i=rack->wave.find(q);if(i!=rack->wave.end()){sound(i->second);return;}}sound(toll(b,p,seed));}
 void hear(vector<Sound>&o)override{
  lock_guard<mutex> l(gate);for(auto j=cues.begin();j!=cues.end();)if(i>=j->n){out.push_back({j->wait/(hurry?2:1),std::move(j->wave),j->hush});j=cues.erase(j);}else j++;o.insert(o.end(),make_move_iterator(out.begin()),make_move_iterator(out.end()));out.clear();}
 // ———— 说话 ————
 // 照原程序的时机和几率（22600、23560、23980、238a0、22910），话按口吻挑、一字不改。原版说一句停住等半秒到三秒，这里不停：打着说着。掷的是另一副骰子，不动胜负
 mt19937 tongue;enum{DARE,TAKE,HEAVY,MAIM,HURT};double opened=0;bool taken=false;
 int mood(int s)const{const int id=rule.b.who[s].id;return id>=0&&id<People105?min(8,int(tone105[id])):0;}
 void speak(int s,string what,double stay=1.9){auto&t=L.talk[s];t.what=std::move(what);t.low=false;t.age=0;t.stay=stay;t.turn++;t.x=back(s);}
 double back(int s)const{return shown[min(int(i),int(shown.size())-1)].actor[s].shade+(s?165:-165);}      // 他背后，纸条贴在这儿      // 原版一步约 0.064 秒：邀战 45 步，别的 30 步
 void utter(int s,int k){speak(s,talk105[k][mood(s)]);}
 void dare(){const int id=rule.b.who[1].id;string w=talk105[DARE][mood(0)];if(auto k=w.find("%s");k!=string::npos)w.replace(k,2,id>=0&&id<People105?called105[id]:"");speak(0,w,2.9);}
 // 开场那两句没说完，就开始出招了：奥义的话排在后面说，别的招呼不说
 void queue(int s,string what,bool must,bool low=false){auto&t=L.talk[s];if(opened<2.9){if(must)t.next=std::move(what),t.nextLow=low;}else speak(s,std::move(what)),t.low=low;}
 void shout(int s,int kind){                                 // 出招时喊
  if(kind==3){const int id=rule.b.who[s].id;if(id>=0&&id<38&&art105[id][0])queue(s,art105[id],true,true);}
  else if(kind==2){if(rule.b.spurt[s]<=1||tongue()%3==0)queue(s,cry105[tongue()%2][mood(s)],true);}      // 头一次反扑必喊
  else if(kind==1){if(!s&&tongue()%5==0)queue(0,talk105[HEAVY][mood(0)],false);}
  else if(tongue()%10==0)queue(s,cry105[tongue()%2][mood(s)],false);}
 // ———— 走 ————
char press_[48];
 const char*how(int k){                                      // 怎么按：0 出招 1 看招 2 斩杀。照眼下手里的东西写
  const int h=hand_now();if(h==HAND_TOUCH)return k?k==1?"点他的刀":"点一下":"点他的头、腰或腿";if(!k)return h==HAND_PAD?"十字键　上劈头，左右扫腰，下挑腿":"点他的头、腰、腿，或按 ⟦↑ ← ↓⟧";
  snprintf(press_,sizeof press_,"%s按 ⟦%s⟧",h==HAND_PAD?"":k==1?"点他的刀，或":"点一下，或",hand_word(ACT_OK));return press_;}
 int asked=-1;void say(const char*a,const char*b=""){L.say=a;L.hint=b;L.said=0;asked=-1;}
 void ask(const char*a,int k){say(a,how(k));asked=k;}      // 底下那句说的是怎么按：手上换了家伙，句子当场跟着换
 void open_(double t){slow=span=t;const unsigned k=seed+unsigned(L.round);dispatch_async(voice,^{this->sound(foley::tick(k));});}
 void ring(Spot at,bool ok,double r,char what=0){L.rings.push_back({at,0,ok,r,what});}
 // 三连到手：点了、没点都放，只是点了响一声、牌迸得更开
 void unleash(bool tapped){called=true;L.mode=GO;slow=0;ring(L.call,tapped,SEAL,'S');if(tapped)chime(SEALED,pan(L.call.x,int(i)));}
 NSArray*head(const Leg&l){return [l.cels subarrayWithRange:NSMakeRange(0,min<size_t>(LEAD,l.cels.count))];}
 // 排好了就先接在后面，图提早备；几条岔路的开头也解开
 void queue(){
  auto p=plan;if(!planned()||p->laid)return;p->laid=true;lay(p->one,p->one.from);if(p->settled)return;NSMutableArray*all=[NSMutableArray array];for(auto&[k,l]:p->legs)[all addObjectsFromArray:head(l)];film->hint(all);}
 void next(){                                                // 上一段演完，接下一段
  auto p=plan;before=now.f;now=p->one;L.aim=0;landed=shammed=fooled=false;plan_burst=p->burst;called=false;poke={-1e9,0};say("");
  if(p->last&&!p->art){L.mode=LAST;tail=22;landed=ended=true;if(jump){jump=landed=false;blow=p->blow;i=now.cue-6;L.dark=1;L.losses.clear();for(int s=0;s<2;s++)L.hp[s]=rule.b.who[s].hp+(s!=blow.side?blow.hurt:0),L.sword[s]=melee::blade(rule.b.who[s]);}else say(blow.side?"倒下了":"得胜");return;}
  L.round++;
  if(p->settled){L.mode=p->art?ART:GO;blow=p->blow;shout(p->side,p->kind);if(!p->art)(p->side?his.push_back({p->aim,blow.hurt>0}):mine.push_back(p->aim));if(p->last)ended=true;else follow();return;}
  if(!p->side){                                              // 轮到我攻
   L.mode=ASK;const double x=p->one.foe.x,h=p->one.foe.top;L.zone[0]={x+4,14};L.zone[1]={x-6,h-14};L.zone[2]={x,h*.47};
   if(const char z=early){early=0;ring(L.zone[z-'A'],true,46,z);byHand=true;attack(z,wards(z));}else{open_(heft::window(gap(),false,false)+.45);if(L.round<5)ask("出招",0);else say("出招");}return;}
  shout(1,p->kind);L.mode=RUSH;early=0;L.blade={p->one.foe.bladeX,p->one.foe.bladeY};}
 void follow(){rule.tally(blow);if(rule.over()){close();return;}int s,k;rule.turn(s,k);ahead(s,k);}      // 这一招怎么了结已经定了，马上去排再下一招
 void attack(char z,bool held){
  auto p=plan;const int at=max(min(int(i),p->one.from+int(CREEP))+1,p->one.from);blow=strike(0,p->kind,held);L.mode=GO;slow=0;mine.push_back(z);say("");now=p->legs[string(1,z)+(held?"1":"0")];lay(now,at);shout(0,p->kind);follow();}
 void defend(bool ok){                                       // 他这一刀，我点中了没有
  auto p=plan;blow=strike(1,p->kind,ok);L.mode=GO;slow=0;his.push_back({p->aim,!ok});say("");if(ok)now=p->legs["held"],lay(now,now.from);follow();}
 // 假的那一处停够了：刀转走，铜环跟过去
 void swerve(){auto p=plan;const bool fresh=shams++<3;shammed=true;now=p->legs["sham"];lay(now,now.from);L.mode=RUSH;L.blade={now.foe.bladeX,now.foe.bladeY};poke={-1e9,0};if(fooled)say("上当了","那是假动作，看准转到哪儿再点");else say("假动作",fresh?"铜环套实了、火绳烧起来，才是真的":"");}
 void contact(){
  landed=true;{const int was=L.chain;L.burst=plan_burst;if(plan_burst)L.chain=0;else if(L.chain>=melee::Duel::CHAIN);else if(blow.side){if(blow.hurt)L.chain=0;}else if(blow.kind!=3)L.chain=blow.hurt?L.chain+1:0;if(L.chain!=was)L.lit=0;}auto&f=shown[now.cue];auto&d=f.actor[1-blow.side];if(blow.chip>0){      // 挡住了，力气差得多，还震掉一点：数照样跳，底下写着“力气不敌”（board.mm 的 wound）
   L.losses.push_back({{d.shade,235},0,blow.chip,blow.side,0,false,true});L.hp[1-blow.side]=blow.left;L.frail=rule.b.frail(1);}
  if(!blow.hurt){say(blow.side?"破招":f.attack=='C'?"被他闪开":"被他挡下");return;}
  if(blow.maimed&&blow.left>0)queue(blow.side,talk105[MAIM][mood(blow.side)],false),queue(1-blow.side,talk105[HURT][mood(1-blow.side)],false);
  for(auto&q:L.losses)if(q.side==blow.side)q.age=max(q.age,.95);      // 上一刀的数还没散完，赶紧让位
  L.losses.push_back({{d.shade,235},0,blow.hurt,blow.side,blow.kind,blow.left<1&&(plan_burst||blow.kind==3)});L.frail=rule.b.frail(1);L.hp[1-blow.side]=blow.left;L.sword[1-blow.side]=rule.b.who[1-blow.side].sword[blow.health];
  if(L.mode==LAST)say(blow.side?"倒下了":"得胜");else if(L.mode!=ART&&!blow.side&&L.chain==2)say("二连","再砍中一下，怒气就满");else if(L.mode!=ART&&!blow.side&&L.chain>=melee::Duel::CHAIN&&!plan_burst&&L.lit==0)say("三连",L.frail?"":"怒气满了，他血不到三成就能斩杀");else if(L.mode!=ART)say(plan_burst?"全力一击":blow.kind==2?blow.side?"他拼死反扑":"拼死反扑":blow.kind?"重击":blow.side?"中招":"砍中");}
 bool hits_(double x,double y)const{return hypot(x-L.blade.x,y-L.blade.y)<115;}
 void tap(double x,double y)override{
  if(ended||automatic)return;if(L.mode==CALL){unleash(true);return;}const double foe=shown[min(int(i),int(shown.size())-1)].actor[1].shade;
  if(L.mode==ASK||L.mode==GO||L.mode==ART){                  // 他身上三处按高低分，左右放宽
   if(fabs(x-foe)>230)return;const double h=L.zone[1].y>0?L.zone[1].y+14:320;const char z=y>h*.72?'B':y>h*.26?'C':'A';if(L.mode==ASK){ring(L.zone[z-'A'],true,46,z);byHand=true;attack(z,wards(z));}else early=z;return;}
  if(L.mode==SHAM){if(!fooled){fooled=true;stung++;ring({x,y},false,46);}return;}      // 点早了：真的那一下时间短一截
  if(L.mode==RUSH){poke={x,y};return;}if(L.mode!=TELL)return;byHand=true;
  const bool ok=hits_(x,y);if(!ok&&fabs(x-foe)>260)return;if(ok)took[hand_now()==HAND_TOUCH?0:keyed?hand_now()==HAND_PAD?3:2:1].push_back(span-slow);ring(ok?L.blade:Spot{x,y},ok,46);if(ok)chime(PARRY,pan(L.blade.x,int(i)));defend(ok);}
 void press(char z)override{if(L.mode==RUSH||L.mode==TELL||L.mode==SHAM){keyed=true;tap(L.blade.x,L.blade.y);keyed=false;}else{const double foe=shown[min(int(i),int(shown.size())-1)].actor[1].shade,h=L.zone[1].y>0?L.zone[1].y+14:320;tap(foe,z=='B'?h:z=='C'?h*.47:0);}}
 void face(double p)override{chime(MEETING,p);}
 void skip()override{                                        // 按自动的规则走到底，直接演最后一下和收尾
  if(ended||jump||L.mode==DONE)return;const bool open=L.mode==ASK||L.mode==RUSH||L.mode==TELL||L.mode==SHAM;melee::Blow b=open||!plan?blow:plan->blow;if(!rule.over())do b=rule.step();while(!rule.over());
  auto f=open?before:now.f;const int from=open?plan->one.from:int(shown.size());auto p=plan=make_shared<Plan>();p->last=p->settled=true;p->blow=b;const char a=char('A'+pick(3));shown.resize(from);now.end=from;const bout::Frame seam=shown.back();jump=true;L.mode=GO;slow=0;landed=true;early=0;say("");for(auto&t:L.talk)t.stay=0,t.next.clear();busy++;
  dispatch_async(desk,^{p->one=cook(bout::topple(*bout::strike(*f,{b.side,a,other(a)})),from,&seam);finish(p);});}
 // 天色跟着两人里血少的那个走，慢慢过渡：满血是晨雾，剩一半日头转红，到斩杀的血线血红合拢。分出生死那一下，天定住半拍
 double omen=-1,held=0,air=0;bool doomed=false;
 void brood(double dt){
  double low=1;for(int k=0;k<2;k++)low=min(low,double(L.hp[k])/max(1,L.top[k]));const double to=low>=.95?0:low>.5?(.95-low)/.45:min(2.,1+(.5-low)/(.5-melee::Bout::LINE/100.));if(omen<0)omen=to;
  if(ended&&landed&&!doomed)doomed=true,held=.5;if(held>0){held-=dt;return;}air+=dt;omen+=clamp(to-omen,-dt*.25,dt*.30);}
 void step(double dt,bool autoplay,bool fast)override{
  brood(dt*(fast?1.6:1));
  if(!autoplay&&!racked){racked=true;forge({10,11,12,13,14,5,6,7,8,9});}      // 手动才用得上：先破招，再斩杀
  if(L.mode==DONE)return;automatic=autoplay;hurry=fast;if(asked>=0)L.hint=how(asked);L.said+=dt;L.lit+=dt;L.spent=called||plan_burst;for(int s=0;s<2;s++){auto&t=L.talk[s];t.age+=dt;if(t.age<t.stay){const double d=back(s)-t.x;const bool off=s?d>0:d<0;if(fabs(d)<260&&(off||L.mode!=ART))t.x+=d*(1-exp(-dt*(off?26:3)));}      // 他退就赶紧让开，他进就慢慢跟；奥义里两人会换位，只让不跟
   if(t.age>=t.stay&&!t.next.empty()&&taken){string w;w.swap(t.next);speak(s,w);t.low=t.nextLow;}}opened+=dt;if(!L.talk[0].turn&&!taken&&!jump)dare();if(!taken&&opened>1&&!jump)taken=true,utter(1,TAKE);L.dark=max(0.,L.dark-dt*3);double r=fast?2:1;
  for(auto&q:L.rings)q.age+=dt;for(auto&q:L.losses)q.age+=dt;L.rings.erase(remove_if(L.rings.begin(),L.rings.end(),[](auto&q){return q.age>.42;}),L.rings.end());L.losses.erase(remove_if(L.losses.begin(),L.losses.end(),[](auto&q){return q.age>1.2;}),L.losses.end());
  if(L.mode==ASK){slow-=dt;r=CREEP/FPS/span;if(automatic)attack(char('A'+pick(3)),rule.luck(plan->kind));else if(slow<=0){const char z=char('A'+pick(3));attack(z,wards(z));say("慢了","随手砍了一刀");}}
  if(L.mode==RUSH&&plan->sham&&!shammed&&i>=now.cue-HOLD){L.mode=SHAM;lure=heft::SHAM;if(poke.x>-1e8&&hits_(poke.x,poke.y)&&!automatic)fooled=true,stung++,ring(L.blade,false,46);}
  if(L.mode==SHAM){lure-=dt;r=HANG/FPS/heft::SHAM;if(lure<=0)swerve(),r=fast?2:1;}
  if(L.mode==RUSH&&i>=now.cue-HOLD){                          // 举到位了，慢下来
   if(automatic)defend(rule.luck(plan->kind));else if(poke.x>-1e8&&hits_(poke.x,poke.y)){ring(L.blade,true,46);defend(true);}else{L.mode=TELL;told++;L.aim=plan->aim;open_(patience());if(fatal())dire++;if(!plan->sham){if(his.size()<4)ask("看招",1);else say("看招");}else{const char*h=L.hint;say(L.say,h);}}}
  if(L.mode==TELL){slow-=dt;r=HANG/FPS/span;if(automatic)defend(rule.luck(plan->kind));else if(slow<=0){ring(L.blade,false,46);defend(false);}}
  if(L.mode==GO&&!automatic&&!jump&&!called&&landed&&plan&&!plan->side&&(plan->burst||plan->art)&&planned()&&i>=now.end-BRINK){      // 斩杀到手，给他一下亲手放出去的机会
   auto&f=shown[min(int(i),int(shown.size())-1)];L.mode=CALL;L.call={(f.actor[0].shade+f.actor[1].shade)/2,72};      // 两人膝前的空当，不挡脸和刀
   open_(CALLING);ask("斩杀",2);}
  if(L.mode==CALL){slow-=dt;r=BRINK/FPS/span*.8;if(automatic||slow<=0)unleash(false);}
  const bool wait=L.mode==ASK||L.mode==TELL||L.mode==CALL;L.left=wait?max(0.,slow/span):0;L.burn+=((wait?1:0)-L.burn)*(1-pow(.0005,dt));L.lean+=((L.mode==CALL?1.13:L.mode==TELL?1.09:L.mode==ASK?1.05:1)-L.lean)*(1-pow(.02,dt));if(!wait)L.aim=0;
  queue();const double end=now.end;double to=i+dt*FPS*r;if(jump&&planned())to=end;if(to<end&&!film->ready(int(to))){film->want(int(i));if(int(to)>int(i)){stalls++;to=min(to,floor(i)+.99);}}      // 下一格还没画好就停在这一格
  if(L.mode==CALL)to=min(to,end-1e-3);
  if(L.mode!=LAST&&to>=end){if(ended){L.mode=LAST;say(blow.side?"倒下了":"得胜");}else if(planned()){i=max(i,end);next();to=max(i,end);}else{if(to-i>1e-9&&i<end-1e-3)stalls++;to=end-1e-3;}}
  if(ended&&to>=now.end-tail){to=min(to,now.end-1e-3);rest+=dt;if(rest>(tail?.12:.6))L.mode=DONE;}      // 收了势就翻到胜负页，不让两个人干站着
  i=max(i,to);film->want(int(i));if(!landed&&i>=now.cue)contact();}
 // ———— 对外 ————
 bool ready()override{return film&&film->ready(0)&&planned();}
 bool settled()override{return busy==0&&film->ready(min(int(i),int(shown.size())-1))&&film->ready(min(int(i)+2,int(shown.size())-1));}
 const Look&look()override{return L;}
 double frame()override{return i;}
 bool draw(id<MTLCommandBuffer>cb,id<MTLTexture>to,Vista v)override{const int n=min(int(i),int(shown.size())-1);if(!film->ready(n))return false;film->lean=float(L.lean);v.time=air;v.omen=float(max(0.,omen));v.hold=float(held>0?min(1.,held/.12):0);film->draw(cb,to,n,v);return true;}
 Spot world(simd_float2 uv)override{auto p=film->world(int(i),uv);return {p.x,p.y};}
 simd_float3 place(Spot s)override{return film->place(int(i),{float(s.x),float(s.y)});}
 void leave(MeleeLeave*q,int a,int b)override{*q={};rule.e.crew[0]=a;rule.e.crew[1]=b;rule.settle(*q);q->hand=byHand;
  if(byHand){string by;for(int k=0;k<4;k++)if(auto&t=took[k];!t.empty()){sort(t.begin(),t.end());char c[96];snprintf(c,sizeof c,"，%s点中 %zu 次、中位 %.2f 秒",(const char*[]){"手指","鼠标","键盘","手柄"}[k],t.size(),t[t.size()/2]);by+=c;}      // 手里的东西不一样，快慢差得远，分开记
   NSLog(@"[单挑] 自己打的%@，剑术 %d 对 %d，%d 招，举刀 %d 次%@，见过 %d 回假动作、上当 %d 回，给看 %.2f 秒，防不住就输的那种刀 %d 回，下一格没画好等过 %d 回",rule.b.who[0].hp>0?@"赢":@"输",born[0],born[1],L.round,told,by.empty()?@"，一次没点中":@(by.c_str()),shams,stung,heft::window(gap(),false,false),dire,stalls);}}
 MeleeStats stats()override{return film->stats();}
};
}
shared_ptr<Duel> open(id<MTLDevice>dev,NSString*root,const MeleeEnter&e,int mine,unsigned dice,int ship,string*why){
 if(!foley::open(string(root.UTF8String)+"/melee/sfx",why))return nullptr;auto d=make_shared<Live>(e,mine,dice);d->green=e.fought<heft::GREEN;d->root=root;d->seed=dice;if(!show::stage(root,ship,d->ground,why))return nullptr;
 for(int k=0;k<2;k++)if(d->name[k]=show::figure(d->rule.b.who[k].id,e.mine[e.me].id);!(d->man[k]=show::man(root,d->name[k],why)))return nullptr;
 for(int k=0;k<2;k++)if(!strcmp(d->name[k],"udinold")&&!(d->guest[k]=show::man(root,"udin",why)))return nullptr;      // 伍丁当商会提督时穿的那身没画奥义：沙海蜃楼里现出年轻时的样子，蜃楼散了还是他
 auto&w=d->rule.b.who;for(int k=0;k<2;k++)d->L.hp[k]=w[k].hp,d->L.top[k]=w[k].hpMax,d->L.sword[k]=melee::blade(w[k]),d->L.id[k]=w[k].id;d->L.round=0;
 int s,k;d->rule.turn(s,k);auto f=bout::face(*d->man[0],*d->man[1],d->ground,{s,'A','B'});Leg l;l.f=f;l.R=bout::settle(*f,bout::now(*f));l.end=int(l.R.size());l.cue=1<<30;l.cels=[NSMutableArray array];for(auto&r:l.R)[l.cels addObject:show::cel({&r},r.cam)];
 NSString*bad=nil;NSMutableDictionary*all=[show::score({{d->name[0],d->name[1]}},{{0,9}},show::SOLO,l.cels,ship) mutableCopy];if(d->guest[0]||d->guest[1]){NSMutableDictionary*q=[all[@"pairs"][0] mutableCopy];q[@"who"]=[q[@"who"] arrayByAddingObject:@"udin"];all[@"pairs"]=@[q];}all[@"night"]=@(e.night);d->film=meleeOpen(dev,root,all,&bad);if(!d->film){if(why)*why=bad.UTF8String;return nullptr;}d->now=l;d->shown=l.R;d->automatic=option_get(OPTION_MELEE_AUTO);d->ahead(s,k);d->forge({Live::MEETING*5+2});return d;}
}
