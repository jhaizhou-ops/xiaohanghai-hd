// 白刃战的原版规则，只此一份。算式逐条照原程序（main.patched.bin，行尾是函数地址），和原函数对拍过；说明在 交接/单挑规则.md。
// 只算数：不碰画面，不读时钟，同样的 MeleeEnter 结果一样。对外是 app/scenes.h 的 melee_call、melee_judge；单挑一招一招走，用 melee::Duel。
// 有两条不是原版的（交接/看招.md，作者 定），自动、手动、跳过、只算结果都一样：防对了，这一下不掉血，奥义除外，没人看招时双方各有三分之一碰对；挨打的一方血不到三成才放得出奥义，放出来就斩杀，不到这一步掷中了只算重击，我方连着砍中三下就攒住一招斩杀，等他血不到三成放出来。
#pragma once
#include "../app/scenes.h"
#include <algorithm>
#include <cstdlib>
#include <vector>
namespace melee{
struct Blow{int side,kind,hurt,left,health;bool maimed=false;int chip=0;};              // 谁打的；0 普通 1 重击 2 危急反扑 3 奥义；扣多少，0 是被防住了；挨打的人还剩多少、伤病成了什么；这一下打没打伤人；防住了还震掉多少（heft.h，只有自己打的时候才有）
enum{CRY_YELL,CRY_ROLL,CRY_RALLY};                         // 喊话：接敌；连胜的一方乘势；落后的一方缓过来
struct Cry{int side=-1,kind=0;};                           // 哪边喊，-1 没喊；喊哪一类
struct Pair{int mine;bool lord;int rounds,won;Cry cry;};   // 我方是 MeleeEnter.mine 里第几个；对手是不是敌提督本人；第几次交手分出来的；0 我胜 1 敌胜 2 平；上场前谁喊了话
struct Tale{std::vector<Pair> pairs;int duelist=-1;unsigned dice=0;MeleeLeave leave{};};      // 全员一对一的每一对；接单挑的是谁，-1 没有单挑；单挑从骰子的哪一步掷起
struct Dice{unsigned at;int operator()(int n){at=at*1664525u+1013904223u;return n<1?0:int((at>>16)%unsigned(n));}};      // 8c4e0：0…n−1，n<1 时为 0
inline int blade(const RulesPerson&p){return p.sword[p.health];}
inline int lead(const RulesPerson&p){return p.lead[p.health];}
inline bool added(int id){return id==0||id==2;}            // 拉斐尔、丽璐：原版没有奥义，作者 2026-12-25 要补上，待遇和另外五位主角一样
inline bool secret(int id){return added(id)||(id>=0&&id<=37&&(0x22D39EF67AULL>>id&1));}      // 15d90：原版有奥义的 23 人
inline int stage(int id){                                  // 15d60：奥义的演出类型
 switch(id){case 3:case 25:return 0;case 5:case 6:case 13:return 1;case 28:return 2;case 12:case 19:case 24:case 31:return 3;case 10:case 15:return 4;case 14:case 18:case 23:return 5;case 1:case 4:case 20:case 30:return 6;case 9:return 7;case 17:return 8;case 33:return 9;case 37:return 10;default:return -1;}
}
inline bool boss(int id){return id>=39&&id<=97&&id!=89;}   // 动画包在 0x27–0x30 的提督（155a0；89 号用包 53）
struct Bout{
 RulesPerson who[2];                                       // 0 我方 1 敌方
 bool may[2];                                              // 准不准放奥义（22300 起手时定的两个标志）
 int spurt[2]={0,0};                                       // 危急反扑过几次
 Bout(const RulesPerson&me,const RulesPerson&foe,int hero):who{me,foe}{const int t=stage(me.id);may[0]=boss(foe.id)||added(me.id)||t==0||t==1||t==2||t==6;may[1]=foe.id!=5||hero>3;}
 // 23560：这一回合谁出手、出什么招
 void turn(Dice&rand,int&side,int&kind){
  const int a=rand(std::max(1,blade(who[0])/20)),b=rand(std::max(1,blade(who[1])/20));const bool mine=a>=b;      // 平手归我方
  const bool low[2]={who[0].hp<=blade(who[1])/8,who[1].hp<=blade(who[0])/8};static const int odds[]={75,40,10,5};
  if(low[0]!=low[1]){const int s=low[0]?0:1;if(spurt[s]<=3&&rand(100)<odds[spurt[s]]){spurt[s]++;side=s;kind=2;return;}}
  side=mine?0:1;kind=0;if(who[side].quick/10>rand(100))kind=secret(who[side].id)&&may[side]&&frail(1-side)?3:1;}
 static constexpr int LINE=30;                              // 斩杀的血线，上限的百分之几。作者 2026-12-25 从四成改成三成；剑上的钉子、单挑的天色都认它
 bool frail(int s)const{return who[s].hp*100<who[s].hpMax*LINE;}      // 挨得上斩杀了
 // 232a0：伤多少；23890：受不受伤；e55d0：扣生命
 Blow land(Dice&rand,int side,int kind,bool kill=false){      // 奥义一放就分胜负
  auto&d=who[1-side];int v=blade(who[side])/8+rand(5)+1;
  if(kind==1)v=v*3/2;else if(kind==2){const int e=v;v=e/3;if(e>=12)v+=rand(e/12);}else if(kind==3)kill=true;
  v=kill?d.hp:std::max(1,std::min(v,d.hp));
  const bool maimed=kind!=2&&rand(kind?10:20)==0;if(maimed)d.health=d.health<2?2:d.health==2?3:d.health;
  d.hp=std::max(0,std::min(d.hp-v,d.hpMax));if(!d.hp)d.health=4;
  return {side,kind,v,d.hp,d.health,maimed};}
};
// e2b70、d3bc4：冲锋队长里还站得住、剑术最高的；没有就在甲板主管里挑；再没有就是主角自己
inline int champion(const MeleeEnter&e){
 for(int post:{7,2}){int r=-1;for(int i=0;i<e.nMine;i++)if(e.mine[i].post==post&&e.mine[i].hp>=1&&(r<0||blade(e.mine[i])>blade(e.mine[r])))r=i;if(r>=0)return r;}
 return e.me;}
// 单挑：一招一招走。掷骰的次序是定死的，自动打、跳过、只算结果，走的是同一份
struct Duel{
 MeleeEnter e;int mine;Bout b;Dice rand;                     // mine：我方谁上
 Duel(const MeleeEnter&e,int mine,unsigned dice):e(e),mine(mine),b(e.mine[mine],e.lord,e.mine[e.me].id),rand{dice}{}
 // 三连：我方砍中算一下，被挡开、挨了打就断。满三下就攒住，不再断；等他血不到三成，下一招归我、躲不开，斩杀：有奥义的放奥义，没有的使一记重击。原版谁不准放奥义是因为没画那段动画，这里不管
 int chain=0;bool burst=false;static constexpr int CHAIN=3;
 void tally(const Blow&w){if(chain>=CHAIN);else if(w.side){if(w.hurt)chain=0;}else if(w.kind!=3)chain=w.hurt?chain+1:0;}
 void turn(int&side,int&kind){if(chain>=CHAIN&&b.frail(1)){chain=0;burst=true;side=0;kind=secret(b.who[0].id)?3:1;}else b.turn(rand,side,kind);}
 bool luck(int kind){return kind!=3&&rand(3)==0;}            // 没有人看招时，防不防得住
 Blow land(int side,int kind){const bool kill=burst&&!side;burst=false;return b.land(rand,side,kind,kill);}
 bool over()const{return b.who[0].hp<1||b.who[1].hp<1;}
 Blow step(){int s,k;turn(s,k);const bool sure=burst;const Blow w=!sure&&luck(k)?Blow{s,k,0,b.who[1-s].hp,b.who[1-s].health}:land(s,k);tally(w);return w;}      // 自动走一招
 void settle(MeleeLeave&q)const{                             // d4198、d432c：输家旗舰按主帅此时的统率力减员，敌提督自己输了已是濒死
  const int lost=b.who[0].hp>0?1:0;q.fought=q.duel=true;if(e.mode==MELEE_DUEL)q.wins[1-lost]=1;const auto&chief=lost?b.who[1]:mine==e.me?b.who[0]:e.mine[e.me];
  q.crewLost[lost]=std::min(q.crewLost[lost]+e.crew[lost]*(500-lead(chief))/500,e.crew[lost]);q.tired[lost]=10;q.nHurts=2;for(int k=0;k<2;k++)q.hurt[k]={b.who[k].id,b.who[k].hp,b.who[k].health};}
};
// 1ccc0：敌提督两种等级之和，按人给几成，算进他那一边每个人的强度
inline int backing(const RulesPerson&p){
 int k=10;switch(p.id){case 39:case 42:case 45:k=50;break;case 1:case 4:case 5:case 19:case 48:case 52:k=40;break;case 3:case 30:case 44:case 54:case 55:k=30;break;case 46:case 47:case 50:case 51:case 53:k=20;break;}
 return p.levels*k/100;}
// 1ecb0、1d9b8：一对交手一次。0 我胜 1 敌胜 2 平
inline int clash(Dice&rand,int mine,int foe,bool lord,const int spirit[2]){
 const int a=spirit[0]*mine/100;int b=foe*spirit[1]/100;if(!lord)b=b*8/10;return std::abs(a-b)>rand(70)?a>b?0:1:2;}
// 1d390：每一对上场前喊话，两边士气跟着变。streak 是连着几次同一结果，won 是上一次分出胜负时是不是我方赢
struct Spirit{
 int at[2]={100,100},streak=0,last=2;bool won=false;
 void add(int s,int v){at[s]=std::clamp(at[s]+v,50,200);}
 Cry shout(Dice&rand){
  const int s=rand(2);
  if(streak>=3&&rand(2)==0){const int k=won?1:0;add(k,50);add(1-k,-20);streak=0;return {k,CRY_RALLY};}      // 落后的一方缓过来
  if(streak>=4&&streak%4==0){const int k=won?0:1;add(k,20);return {k,CRY_ROLL};}
  if(rand(4)==0){add(s,10);add(1-s,-5);return {s,CRY_YELL};}
  return {};}
 void after(int r){                                        // 1dafc–1dc68
  if(r==2)streak=0;else{streak=r==last?streak+1:1;add(r,5);add(1-r,-5);won=r==0;}last=r;}
};
inline Tale tale(const MeleeEnter&e){
 Tale t;auto&q=t.leave;Dice rand{e.seed};
 if(e.mode==MELEE_DUEL)t.duelist=champion(e),q.fought=true;
 else{
  std::vector<int> in;for(int berth=4;berth<=30&&in.size()<20;berth++)for(int i=0;i<e.nMine;i++)if(auto&p=e.mine[i];p.berth==berth&&p.id!=27&&p.id!=32&&p.id!=34&&p.id!=38)in.push_back(i);      // 1c978、e70c0
  if(in.size()<4)return t;                                 // 1ca00：凑不够四个人，什么也不发生
  q.fought=true;for(size_t i=0;i+1<in.size();i++)std::swap(in[i],in[i+rand(int(in.size()-i))]);
  const int lord=rand(int(in.size())),extra=backing(e.lord);Spirit s;
  for(int i=0;i<int(in.size());i++){
   Pair p{in[i],i==lord,0,2,{}};const int mine=blade(e.mine[p.mine]);
   if(e.mode==MELEE_FLAGSHIP){p.cry=s.shout(rand);p.won=clash(rand,mine,blade(e.lord)+extra,p.lord,s.at);p.rounds=1;s.after(p.won);if(p.lord&&!p.won&&e.mine[p.mine].hp>=31&&e.lord.hp>=31)t.duelist=p.mine;}      // 1ce08：赢了提督本人的，接着和他单挑
   t.pairs.push_back(p);}
  if(e.mode==MELEE_CONSORT){const int foe=blade(e.lord)+rand(extra);for(auto&p:t.pairs)while(p.won==2&&p.rounds<8){p.won=clash(rand,blade(e.mine[p.mine]),foe,p.lord,s.at);p.rounds++;}}      // 1efd0：平了再打，最多八次
  for(auto&p:t.pairs)if(p.won<2)q.wins[p.won]++;
  for(int k=0;k<2;k++)q.crewLost[k]=5*q.wins[1-k];}        // d3f44
 for(int k=0;k<2;k++)q.crewLost[k]=std::min(q.crewLost[k],e.crew[k]);
 t.dice=rand.at;if(t.duelist>=0){Duel d(e,t.duelist,t.dice);while(!d.over())d.step();d.settle(q);}      // d3f78、d418c
 return t;}
}
extern "C"{
// d3bf8–d3d5c：先看单挑，再看全员一对一。单挑要双方生命都够 31，剑术差得越多越容易
inline int melee_call(const MeleeEnter*e,bool flagship,int(*dice)(void*,int),void*from){
 if(flagship){const auto&p=e->mine[melee::champion(*e)];if(p.hp>=31&&e->lord.hp>=31&&dice(from,10-std::abs(melee::blade(p)-melee::blade(e->lord))/100)==0)return MELEE_DUEL;}
 return dice(from,10)==0?flagship?MELEE_FLAGSHIP:MELEE_CONSORT:-1;}
inline void melee_judge(const MeleeEnter*e,MeleeLeave*q){*q=melee::tale(*e).leave;}
}
