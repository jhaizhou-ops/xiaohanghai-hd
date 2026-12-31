// 单挑里武力差的分量（第 24 条，作者 2026-12-30 点头；几个数由作者定）。只管玩家自己打的时候，选自动、跳过的一概不变。
// 从前给人看几秒只看对手剑术，从 150 起才收紧，可开局的提督是 76 到 158，几乎谁来都给一秒半到两秒；防对了又一点血不掉，武力高低没有分量。
// 量具 qa/海战84/单挑胜率.cpp 用的是这一份，改了数两边一起变
#pragma once
#include <algorithm>
#include <cmath>
namespace heft{
constexpr int GREEN=3;                                       // 这一局头几场自己打的单挑：不出假动作、不多防，先让人学会
constexpr double GUARD=.26,FOOLED=.6;                        // 他多防住几成；上了当，真的那一下只剩几成时间
constexpr double SHAM=.45;                                   // 假的那一处停几秒，再转
inline double patience(int gap){return std::min(1.25,1.05*std::exp(-.0068*gap));}      // 他举刀，给人看几秒。gap 是他比我高多少：一样 1.05，高 20 是 0.92，高 40 是 0.80；他低就宽，到 1.25 为止
constexpr double SHORTEST=.80,FATAL=1.05;                    // 再高也给这么多，上了当也一样；防不住这一场就输了的那一刀，至少给 1.05
inline double window(int gap,bool fooled,bool fatal){return std::max(fatal?FATAL:SHORTEST,patience(gap)*(fooled?FOOLED:1));}      // 他举着刀，从铜环出来到合上
inline double sham(int gap){return std::clamp(.10+.003*gap,0.,.25);}      // 几成是假动作
inline int chip(int gap,double blow){return gap<=10?0:std::max(1,int(std::lround(blow*std::min(.15,.05+.005*(gap-10)))));}      // 出手的比挡的高过 10：挡住了也震掉一点，最多那一刀的一成半。我比他高也一样
}
