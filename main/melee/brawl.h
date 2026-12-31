// 全员一对一：几对同时打，一直自动。胜负在 rules.h，编排在 show.h，这里管往下演：谁分出胜负、盾牌计数、喊话、收场。规则见 交接/单挑规则.md 第七节。
#pragma once
#include "melee.h"
#include "show.h"
#include "spar.h"
namespace brawl{
enum Mode{READY,FIGHT,TALLY,DONE};                          // 开打；全判完了，报几胜几败
struct Shield{int side,slot;double age;int pair;double x;};  // 分出胜负时从两人中间飞到胜方名下的一面盾：记在哪边、第几面、飞了多久、从哪起
struct Look{                                                 // 界面照这个画
 Mode mode=READY;int wins[2]={},of=0;std::vector<Shield> fly;double told=0;      // of：一共几对；told：收场大字出来多久了
 const char*say="";int pair=0,side=0;double said=0;};        // 谁在喊、喊了多久
struct Brawl{
 virtual ~Brawl(){}
 virtual bool ready()=0;
 virtual bool settled()=0;                                   // 出片用：眼下和下一格都画得了
 virtual void step(double dt,bool fast)=0;
 virtual void skip()=0;
 virtual const Look&look()=0;
 virtual bool draw(id<MTLCommandBuffer>cb,id<MTLTexture>to,Vista)=0;
 virtual simd_float3 head(int pair,int side)=0;              // 这个人头顶在画面哪里（0–1，左上起）；第三个数是世界一个像素合画面高的几分之一
 virtual void hear(std::vector<spar::Sound>&out)=0;
 virtual MeleeStats stats()=0;
 int stalls=0;float inset=.045f;};      // inset：站位两边各让出屏幕宽的几成
// 后台线程调。t 是 melee::tale 算好的
std::shared_ptr<Brawl> open(id<MTLDevice>dev,NSString*root,const MeleeEnter&e,const melee::Tale&t,std::string*why);
}
