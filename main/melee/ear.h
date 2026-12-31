// 单挑的声音：到时候响的一小条一小条现混，底下垫海浪。真打时接到喇叭上，出片时自己一段段往外取。
#pragma once
#include <memory>
#include <vector>
#include "spar.h"
struct Ear{
 virtual ~Ear(){}
 virtual void play(std::vector<spar::Sound>&)=0;             // 拿走这些，各自到点就响
 virtual void loud(float)=0;
 virtual void fade()=0;                                      // 演完了，三分之一秒收掉
 virtual void pull(float*stereo,int n)=0;};                  // 往下混 n 个采样；live 的由系统来取，别自己调
std::unique_ptr<Ear> ear_open(bool live,float sea);      // sea：底下垫的海浪多响，1 是平常，0 不垫
