// 赌场那一屏接进游戏。规则、画面都在上屏线程上走（room.m），游戏线程只管开桌、等散场、收账。
#pragma once
#include <stdint.h>
#include "gambler.h"
#include "../../app/screen.h"
enum{CASINO_LAST=GAMBLERS};                                 // 桌号：0–6 七位赌徒，7 家里的最后一桌
typedef struct{int64_t gold;int month,home,site,have,met;uint64_t guests;char homeName[32];int invited;}CasinoSeat;   // 坐下时给：身上的钱、第几个月、有没有大本营和它叫什么、请过谁（一位一人）；最后一桌还要家在哪一处、架子上有哪几件、开场那段话听过没有。散场时回来：gold、met、invited（刚答应来家里的那位，没有是 -1）
void casino_open(int table,const CasinoSeat *s);            // 游戏线程：坐下
int casino_over(void);                                      // 他说完再见、玩家起身了
void casino_leave(void);                                    // 返回键：等于点左上角“离桌”
void casino_keys(unsigned hits,unsigned held);              // 键盘、手柄：这一拍刚按下的、眼下按着的，位子同 app/input.h 的 PAD_；返回键另走上面那个
void casino_shut(CasinoSeat *s);                            // 收账，画面化回去
int casino_full(void);                                      // 整屏都是牌桌，底下的不用画
int casino_showing(void);                                   // 0 没有 1 开着 2 正化回去
float casino_music(void);                                   // 原程序那首曲子该放几成；没开着是 1
void casino_mix(int live,int16_t *to,unsigned n,unsigned ch,float gain);   // 桌上的声音混进 48 千赫的一段
#ifdef __OBJC__
#import <Metal/Metal.h>
int casino_still(const Screen *s,float density,double now,uint64_t pen,uint64_t tap);      // 上屏线程每帧先叫这个：走一步牌局，返回 1 是画面一点没变，这一帧不用画也不用送
id<MTLTexture> casino_draw(id<MTLCommandQueue> q,id<MTLLibrary> (^lib)(void),const Screen *s,float density,double now,uint64_t pen,uint64_t tap,id<MTLTexture> under);   // 画一帧，还回成品。pen：手指在哪，最高位是按着，低 32 位坐标；tap：刚点了一下，没有是 0
#endif
