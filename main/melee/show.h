// 把算好的结果编成一场戏：谁跟谁、每一格什么样、镜头架在哪、配什么声音。胜负在 rules.h，这里不改。单挑在 spar.h。
#pragma once
#import <Foundation/Foundation.h>
#include <array>
#include "bout.h"
#include "foley.h"
#include "rules.h"
namespace show{
struct Lens{double back,eye,f,horizon;};                     // 比单挑退后几米、眼高、焦距、地平线在 720 行里的第几行
constexpr Lens SOLO{0,2.05,1593,197};                        // 离打斗线 9 米，每米 177 像素
std::shared_ptr<const bout::Man> man(NSString*root,const std::string&name,std::string*why);
bool stage(NSString*root,int ship,bout::Stage&s,std::string*why);      // 这型船的甲板能走多远、镜头能到哪
NSMutableDictionary*cel(const std::vector<const bout::Frame*>&pairs,const double*cam);      // 播放器要的一格：每对人怎样、镜头在哪
void join(std::vector<bout::Frame>&R,int from,const bout::Frame&seam);      // 重排以后从第 from 格起接在 seam 后面：影子、脚、镜头的差几格里匀掉
NSDictionary*score(const std::vector<std::array<const char*,2>>&who,const std::vector<std::array<double,2>>&at,const Lens&lens,NSArray*frames,int ship,const std::vector<std::array<double,3>>&reach={});      // 播放器要的一局。ship 是 -1 就没有甲板，只叠画人。at 平时是米；给了 reach（每对平时在哪、最左、最右）的，at 的头一个数是从左到右第几份，-1 到 1
struct Show{                                                 // 全员一对一：一次排完，一直自动
 NSDictionary*score=nil;int frames=0,settle=0;std::vector<std::array<int,3>> falls;      // falls：第几格、第几对、谁胜。settle：从这一格起报数，后面没分胜负的还在打
 std::vector<std::shared_ptr<const bout::Man>> men;std::vector<std::vector<bout::Frame>> pairs;std::vector<std::array<double,2>> at;unsigned seed=0;};      // at：每对站在离甲板正中几米、离打斗线几米
constexpr int SAILOR=0xa7;                                   // 敌方水手。原版喊话一律用这个人的像和口吻
const char*figure(int id,int hero);                          // 原版人物编号 → 动作素材；hero 是主角的编号
bool boards(NSString*root,int ship);                         // 这型船有没有甲板可演
struct Pair{const char*me,*foe;int rounds,won;};                         // 第几次交手分出来的；0 我胜 1 敌胜 2 平
std::shared_ptr<Show> crew(NSString*root,const std::vector<Pair>&pairs,unsigned seed,int ship,std::string*why);      // 全员一对一，第一对是对上敌提督的
}
