// 运行时给宿主用的
#pragma once
#include "port.h"
#ifdef __cplusplus
extern "C" {
#endif
enum{PORT_HOP=48};
typedef struct{V v[8];u64 r[6],to,kind;const u64 *stack;u64 pad;}Args;   // 位置在 entry.S 里写死了
extern int (*port_special)(C *c,u64 to);
extern void (*port_fatal)(const char *what);
C *port_self(void);
void *port_caller(void);                                   // 宿主函数里问“原程序从哪调的我”，替 __builtin_return_address(0)
void *port_frame(void);                                    // 替 __builtin_frame_address(0)
void port_run(u64 entry,u64 arg,u64 sp);                   // 新线程从这里进
#if defined(_WIN32)
SYSV void port_host_sysv(C *c,u64 to),port_host_ms(C *c,u64 to);
void port_host(C *c,u64 to);                               // 原程序 → 我们的函数：照登记挑约定（port/win/abi.c）
#else
void port_host(C *c,u64 to);                               // 原程序 → 我们的函数（entry.S）
#endif
int port_stubs(int m,u8 *text,u32 hop);                    // 往代码段里放转接码，返回放不下的个数
u32 port_word(const u32 *p);                               // 原程序这个地址上原来的指令
int port_load(const char *name,u8 *base,const char *file);                // 模块装在哪；认不出返回 -1
int port_find(u64 a,u32 *off);
#ifdef __cplusplus
}
#endif
