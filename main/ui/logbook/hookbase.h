// 挂钩怎么摆，打包和运行两边共用。见 hooks.h
#pragma once
#include <stdint.h>
enum{HOOK_ROOM=0x75890,HOOK_ROOM_END=0x75890+0xc88,         // 停用的情报菜单函数，搬走的指令放在这里
     HOOK_CELL=64,                                          // 指针从那一页的第几格起，前面几格是宿主自己用的
     HOP=20,STUB=12,FORK=28};                               // 三种小段各占几字节
#define HOOK_BUILD "b0af08523e1f31067bb9e170532047ac"       // 只认这一版主程序
static inline uint64_t hook_mix(uint64_t h,const char *s,uint32_t at){for(;*s;s++)h=(h^(uint8_t)*s)*0x100000001b3ull;return (h^at)*0x100000001b3ull;}
// 整张表的指纹：烤进代码副本，开游戏时对一遍
static inline uint64_t hook_stamp(void){
    uint64_t h=0xcbf29ce484222325ull;
    #define HOOK(at,f) h=hook_mix(h,"H" #f,at);
    #define KEEP(at,f,old) h=hook_mix(h,"K" #f,at);
    #define SEND(at,to) h=hook_mix(h,"S" #to,at);
    #define GATE(at,to,v) h=hook_mix(h,"G" #to,at);
    #define WORD(at,w) h=hook_mix(h,"W" #w,at);
    #define BODY(name,...) h=hook_mix(h,"B" #name #__VA_ARGS__,0);
    #define CALLS(at,name) h=hook_mix(h,"C" #name,at);
    #include "hooks.h"
    return h;
}
