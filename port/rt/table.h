#pragma once
#include "port.h"
typedef struct{const char *name;const Fn *fn;const u32 *at,*n,*text;const u16 *slot;}PortMod;   // 一个模块的译文：第几个入口在哪、叫什么、每 16 字节一格从第几个入口找起
extern const PortMod port_mods[];extern const int port_nmods;
