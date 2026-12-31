// 配音：按画面里真正发生的事放真录音。素材在 melee/sfx。
#pragma once
#include "bout.h"
#include <functional>
#include <memory>
namespace foley{
constexpr int RATE=48000;
bool open(const std::string&dir,std::string*why);            // 读素材，整个程序一次
// 一件事一小条，到时候再响。pan 左负右正
constexpr double PEAK=.15;                                   // 破风声从起势到最响要几秒
std::vector<float> swing(char kind,double pan,bool miss,unsigned seed);
std::vector<float> hit(const char*what,char kind,double pan,int turn,unsigned seed);      // what 同 bout::Event
std::vector<float> foot(const std::string&move,double pan,bool soft,unsigned seed);      // move：他在做哪段动作
std::vector<float> kneel(bool blade,double pan,unsigned seed);      // 膝盖着地；blade 是刀尖拄地
typedef std::vector<float>(^Make)();
// 群战用的现成一套：几对人同时打，一声一声现配要占掉小半个核，还全堆在内存里。每种声备几个变样，头一回用到才配，往后几局都用它。
// 十六位双声道，摆在正中；左右和轻重响的时候再乘
typedef std::shared_ptr<const std::vector<int16_t>> Ready;
void stock(const std::vector<bout::Frame>&F,const bout::Man*const man[2],unsigned seed,const std::function<void(int n,double wait,Ready)>&add);
// 从第 from 格起每件该响的事：第 n 格再过 wait 秒，make 现配，hush 是前面的余音让开。单挑、群战都用它
void cues(const std::vector<bout::Frame>&F,const bout::Man*const man[2],int from,unsigned seed,const std::function<double(double x,int n)>&pan,const std::function<void(int n,double wait,bool hush,Make)>&add);
std::vector<float> tick(unsigned seed);                      // 慢下来那一声
struct Stem{std::string dry,clean;double gain[2];bool swap;};      // 奥义自己的声音，tools/bake_spell.py 录好的：干的、净的各一条（没有就空着），左右要不要对调
std::vector<float> song(const Stem&);
std::vector<float> sea();                                    // 垫底的海浪，循环放
}
