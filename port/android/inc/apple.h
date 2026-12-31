// 宿主层用到的苹果接口在安卓上的样子：类型和声明用 port/win/inc/apple.h 那一份，这里只补信号现场和几处两边不同的。实现在 port/android/plat.c、port/rt/queue.c
#pragma once
#include <dlfcn.h>
#include <signal.h>
#include <unistd.h>
#include <sys/ucontext.h>
// 苹果的信号现场：代码里到处按这个样子取寄存器，还会改 pc 再回去。a_sigaction 进出时替它倒一遍
typedef struct{uint64_t __x[29],__fp,__lr,__sp,__pc;uint32_t __cpsr,__pad;}a_state;typedef struct{__uint128_t __v[32];uint32_t __fpsr,__fpcr;}a_neon;
typedef struct{struct{uint64_t __far;uint32_t __esr,__exception;}__es;a_state __ss;a_neon __ns;}a_mcontext;typedef struct{a_mcontext *uc_mcontext;}a_ucontext;
#define ucontext_t a_ucontext
#define __darwin_arm_thread_state64 a_plain
#define arm_thread_state64_t a_state
struct a_plain{uint64_t __x[29],__fp,__lr,__sp,__pc;uint32_t __cpsr,__pad;};
#define _STRUCT_ARM_THREAD_STATE64 a_state
#define _STRUCT_ARM_NEON_STATE64 a_neon
#define __darwin_arm_thread_state64_get_pc(s) ((s).__pc)
#define __darwin_arm_thread_state64_get_lr(s) ((s).__lr)
#define __darwin_arm_thread_state64_get_fp(s) ((s).__fp)
#define __darwin_arm_thread_state64_get_sp(s) ((s).__sp)
#define ARM_THREAD_STATE64 6
#define ARM_THREAD_STATE64_COUNT ((unsigned)(sizeof(a_state)/4))
#ifdef __cplusplus
extern "C" {
#endif
int a_sigaction(int,const struct sigaction*,struct sigaction*);
extern uint64_t a_page;
#ifdef __cplusplus
}
#endif
#define sigaction(a,b,c) a_sigaction(a,b,c)
#define vm_page_size a_page
#include "../../win/inc/apple.h"
