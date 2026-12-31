// 单挑：一招一段现接，玩家能出手。玩法、规则、样子见 交接/看招.md；谁先手、扣多少在 rules.h，两人怎么走在 bout.h。
#pragma once
#include "foley.h"
#include "melee.h"
#include "show.h"
namespace spar{
enum Mode{READY,ASK,RUSH,TELL,GO,CALL,ART,LAST,DONE,SHAM};        // 对峙；轮到我攻，等他点；他攻过来；他举刀，慢下来等他点；正在打；三连到手，慢下来等他点，不点也放；奥义；最后一下以后；演完；假动作：刀举在假的那一处，铜环不套实、火绳不烧，马上要转到别处
struct Spot{double x=0,y=0;};                                // 世界像素：横从甲板正中量，竖从脚下往上
struct Ring{Spot at;double age;bool ok;double r;char what=0;};           // 点下去的一圈：点中没有、多大；what 是点着了哪一块牌：A 挑 B 劈 C 扫 S 斩
struct Talk{std::string what,next;double age=0,stay=0,x=0;unsigned turn=0;bool low=false,nextLow=false;};      // 人物自己说的话，原文：说了多久、一共说多久；说话的人背后是世界的哪里；第几句；low 是放奥义时说的，纸条放低，让开竖着的字卡
struct Loss{Spot at;double age;int hurt,side,kind;bool kill=false,held=false;};         // 掉的血，side 是谁打的，kind 是什么招，kill 是斩杀，held 是挡住了还震掉的
struct Look{                                                 // 界面照这个画
 Mode mode=READY;double left=0,burn=0,dark=0,lean=1;         // 火绳剩几成；铜环、火绳浮现几成；跳过时黑一下；镜头再推近多少
 char aim=0;Spot blade,zone[3];                              // 他举刀时出的是哪一招、刀在哪；轮到我攻时他身上三处：挑 A、劈 B、扫 C
 int hp[2]={},top[2]={},sword[2]={},id[2]={},round=1;std::vector<Ring> rings;std::vector<Loss> losses;
 const char*say="",*hint="";double said=0;Talk talk[2];
 int chain=0;bool burst=false,frail=false,spent=false;double lit=9;Spot call;};                 // 连着砍中几下了；眼下这一招是不是三连换来的；他血到没到斩杀的线；攒住的那一招已经放出去了；最近一次变化过了多久；斩的牌立在哪儿                 // 我们写的操作提示：大字和小字，说了多久。talk：我、敌各自说的话，和提示是两回事
struct Sound{double at;std::vector<float> wave;bool hush;};  // 第几秒响起、双声道；hush：前面的余音让开
struct Duel{
 virtual ~Duel(){}
 virtual bool ready()=0;                                     // 可以开打了
 virtual bool settled()=0;                                   // 出片用：该排的排完了，眼下和下一格也画得了
 virtual void step(double dt,bool automatic,bool fast)=0;
 virtual void tap(double x,double y)=0;                      // 点在世界哪里
 virtual void press(char zone)=0;                            // 键盘：A 挑 B 劈 C 扫；他出刀时按哪个都算点他的刀
 virtual void skip()=0;
 virtual void face(double pan)=0;                             // 开场亮相，两把剑相撞那一声
 virtual const Look&look()=0;
 virtual double frame()=0;                                   // 眼下演到第几格
 virtual bool draw(id<MTLCommandBuffer>cb,id<MTLTexture>to,Vista)=0;      // 这一格还没备好就不画，回 false；天色由这里填
 virtual Spot world(simd_float2 uv)=0;                       // 画面上的一点（0–1，左上起）在世界哪里
 virtual simd_float3 place(Spot)=0;                          // 反过来；第三个数是世界一个像素合画面高的几分之一
 virtual void leave(MeleeLeave*,int mine,int foe)=0;          // 演完以后的结果。mine、foe：两条旗舰眼下各有多少水手
 virtual void hear(std::vector<Sound>&out)=0;                // 上次问过以后该响的
 virtual MeleeStats stats()=0;
 int stalls=0;};                                             // 该接下一段了还没备好，停了几次
// 后台线程调。mine 是我方谁上，dice 是单挑的骰子（见 melee::tale）
std::shared_ptr<Duel> open(id<MTLDevice>dev,NSString*root,const MeleeEnter&e,int mine,unsigned dice,int ship,std::string*why);
}
