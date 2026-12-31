// 这个游戏的几个常数
#pragma once
#define DM_GAME_PROGRAM_ID 0x0100F0E0136BE000ull
// 内存：地址块（堆、栈和别名各留的底数）、报给游戏的内存池、开机就算已用的那份
#define DM_GAME_MEM_HEAP (3328ull<<20)
#define DM_GAME_MEM_ALIAS (256ull<<20)
#define DM_GAME_MEM_STACK (256ull<<20)
#define DM_GAME_APP_POOL 0xcd500000ull
#define DM_GAME_MEM_USED (64ull<<20)
