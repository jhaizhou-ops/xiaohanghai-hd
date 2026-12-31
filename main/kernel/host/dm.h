// 宿主层公用的声明：原版程序的十个模块、地址空间、时钟、崩溃记录、画图和声音的起停。接管函数用的宏在 hle.h
#pragma once
#include <TargetConditionals.h>
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "game_profile.h"

// ---------- 日志 ----------
// 一次写一整行。在原程序的小栈上叫也行，会先换到大栈再排版（hle_bigstack.c）
void dm_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#define LOG(...) dm_log("[dm] " __VA_ARGS__)
#define die(...) do{LOG("FATAL " __VA_ARGS__);abort();}while(0)
extern struct dm_flags{int thr,svc,fs,dbg,imports,bootprof;} g_flag;      // 调试开关，main.c 开机时读一次环境变量
extern uint64_t g_t0_ns;                                     // 开机时刻

// ---------- 模块和名字（loader.c） ----------
typedef struct module{
    char name[16],build_id[33];
    uint8_t *base;size_t size;                               // 装在哪、连补丁区一共多大
    uint64_t text_end,ro_off,data_off,key_page_off,key_page_size,patch_off,key_idx[4];      // 照 fixups.tsv 的头；key_idx 是四个线程槽在钥匙页里的格号
    const struct elf_sym *sym;const char *str;const uint32_t *gnu;      // 符号表、名字、它自带的散列表
    const struct elf_rela *rel[2];unsigned nrel[2];          // RELA 和 JMPREL
    const struct elf_rela **loose;unsigned nloose;           // 没绑死的引用：小模块装上、撤下时要重找
    uint64_t init,fini;
    uint8_t sha[32],*first;                                  // 小模块：文件的 SHA-256；数据段的头一份，再装时拷回去
}module_t;
extern module_t *g_mod;extern int g_nmod;                    // main、sdk，后面是八个小模块；装完地址不再变
extern pthread_key_t g_key18,g_keytls,g_keytlr,g_keygate;    // 顶替 x18、tpidr_el0、tpidrro_el0，和进宿主的关口
void load_modules(const char *dir,const char **names,int n);
void run_module_inits(void);
void *guest_sym(const char *name);                           // 只在装好的模块里找，不看宿主接管的
void *module_sym(module_t *m,const char *name);
module_t *module_of(const void *p);

// ---------- 关口和系统调用（hle.c、hle_svc.c） ----------
uint64_t gate_dispatch(uint64_t ret,uint64_t *regs);         // ret：从关口回去的地址；regs：x0–x30
void dm_as_reserve(void);                                    // 开机占下原程序的地址块
extern __attribute__((visibility("hidden"))) uint64_t dm_guest_as[2];      // 那一块的起点和大小，换栈的汇编也读
int dm_guest_as_contains(uintptr_t a);void dm_room_tell(void);
void dm_device_share(const void *p,uint64_t size,int share); // 显卡内存池登记（1）、注销（0）：装着的时候不许收回这段内存

// ---------- 线程（entry.S、thread.c、hle_thread.c） ----------
void guest_thread_init(void);                                // 每条要跑原程序代码的线程，头一件事
void guest_gate_stack(void);                                 // 主线程另开一块关口栈；别的线程用自己系统栈剩下的
void dm_gate(void);                                          // 关口，改写过的代码从 g_keygate 那一格跳来
void dm_thread_enter(uint64_t entry,uint64_t arg,uint64_t sp),dm_thread_returned(void);      // 换到原程序的栈，进去就不回来；万一回来了叫后一个，那边停机
int svc_thread(int num,uint64_t *regs);uint32_t svc_thread_main_init(void);
void *dm_guest_thread_spawn(void (*fn)(void *),void *arg,int prio,size_t stack_size);void dm_guest_thread_join(void *t),dm_thread_ours(void);      // 宿主借 sdk 开一条齐全的线程，只能在原程序的线程上叫。那条开跑时叫一次 dm_thread_ours：报线程数时不算它
// 压测专用（qa/线程）：在容易出错的缝里按种子歇一会儿。1 拿到大锁后，2 放开大锁后，3 真叫醒前，4 从系统等待里出来后，5 记成已退出后，6 关句柄前，7 等条件时放了锁、还没睡下
#ifdef DM_CHAOS
void dm_chaos(int where);
#else
#define dm_chaos(where) ((void)0)
#endif

// ---------- 时钟（hle_os.c） ----------
uint64_t now_ns(void),guest_ns(void),guest_ticks(void);      // 真时间；原程序的时间，冻住时不走；后者折成 19.2 MHz 的计数
int guest_clock_frozen(void);
void guest_clock_freeze_for(int reason,int on),guest_clock_read_wait(void);      // 冻住；原程序读时钟之前，冻着就等；系统调用回去之前，暂停着就等
void dm_guest_frame_tick(void);

// ---------- 系统事件 ----------
// 服务那层的 SystemEvent（hle_thread.c）：绑到一个内核事件上
void hle_bind_system_event(void *g,int autoclear),hle_clear_system_event(void *g);
uint32_t hle_dup_readable_handle(uint32_t h);
typedef struct{uintptr_t address;size_t size;uint32_t owner_perm;}hle_transfer_memory;uint32_t hle_new_transfer_memory(hle_transfer_memory memory);

// ---------- 缺页和崩溃（crash.c） ----------
void dm_backtrace(uint64_t fp);
void crash_watch_frame(void),crash_dump_now(const char *why);

// ---------- 切后台、退出 ----------
void dm_gfx_suspend(int on);
void dm_gfx_shot_at(long k,const char *path);
void dm_host_shutdown(const char *why);
