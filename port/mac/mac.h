// 编 Intel Mac 版时排在每个文件最前（-include），main/ 里的源码不用改。
#pragma once
#ifndef __ASSEMBLER__
// 页面里几十处把 mach_absolute_time 当成一秒 2400 万下（苹果芯片的走法），Intel 上它数的是纳秒，会快四十多倍。换成同样的走法，连同它的换算表和“睡到几点”。
// 只有这三个名字，别处拿系统时刻的（CACurrentMediaTime、事件的时间戳）本来就是秒
#include <mach/mach_time.h>
static inline uint64_t mac24_now(void){static mach_timebase_info_data_t b;if(!b.denom)mach_timebase_info(&b);return (uint64_t)((unsigned __int128)mach_absolute_time()*b.numer*3/((unsigned __int128)b.denom*125));}
static inline kern_return_t mac24_base(mach_timebase_info_t b){b->numer=125;b->denom=3;return 0;}
static inline kern_return_t mac24_until(uint64_t t){static mach_timebase_info_data_t b;if(!b.denom)mach_timebase_info(&b);return mach_wait_until((uint64_t)((unsigned __int128)t*125*b.denom/(3*(unsigned __int128)b.numer)));}
#define mach_absolute_time mac24_now
#define mach_timebase_info mac24_base
#define mach_wait_until mac24_until
// 用哪块显卡只在一处定（pick.h）。换在 Metal 的头文件之前，它自己的声明就成了 mac_gpu 的声明
#define MTLCreateSystemDefaultDevice mac_gpu
#ifdef __cplusplus
extern "C" void mac_own_drew(void);extern "C" int mac_own_just(void);      // fell.mm：正画着捏的船（main/forge/own.inc 说）；刚刚为它停过一回，还没告诉玩家（hud.inc 来问）
#endif
#endif
