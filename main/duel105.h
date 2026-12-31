#pragma once
// 能上场单挑的人，照原程序眼下的数值。海战这边带着走的样子；规则只有一份，在 melee/rules.h。
#include "melee/rules.h"
struct Duelist105 {
 int id=-1;                       // 原版人物编号
 int hp=0,top=0;                  // 生命、上限
 int health=0;                    // 0 健康 1 疲劳 2 轻伤 3 重伤 4 濒死 5 疾病
 int quick=0;                     // 运气，裸资质：重击、奥义和躲炮伤都看它
 int sword[6]{},command[6]{};     // 剑术、统率力，在六种伤病下各是多少（原函数 e6630 算的，含武器防具）
 int post=0,berth=-1,levels=0;    // 岗位（7 冲锋队长 2 甲板主管 1 了望手，-1 敌提督）、旗舰舱位、两种等级之和
 int nerve=0,mazed[6]{};bool dazed=false;      // 战斗等级；吓懵了以后的剑术；懵着没有
 int blade()const{return (dazed?mazed:sword)[health];}
 RulesPerson person()const{RulesPerson p{};p.id=id;p.berth=berth;p.post=std::max(0,post);p.hp=hp;p.hpMax=top;p.health=health;p.quick=quick;p.levels=levels;std::copy(dazed?mazed:sword,(dazed?mazed:sword)+6,p.sword);std::copy(command,command+6,p.lead);return p;}
};
