// 接管：原程序叫某个名字时，改由宿主的函数答。写法 HLE("修饰过的名字", 返回类型, 函数名, 参数…){…}
// 两边调用约定差两处。小于 32 位的参数（bool、char、short），苹果要调用的人先扩展好，主机不扩展，所以这种参数一律写成 int、unsigned 自己截；
// 可变参数苹果放栈上、主机放寄存器，所以可变参数的函数不能直接接。
#pragma once
#include "dm.h"
#include "registration.h"
#include <fcntl.h>
#include <stddef.h>

typedef uint32_t Result;                                     // nn::Result，0 是成功
#define RES_OK 0u
#define RES_FAIL 0x2A2u                                      // 没有的服务一律回它
typedef struct{const char *name;void *fn;}hle_ent;

// HLE：十个模块里都没人有这个名字，才用宿主的
#define HLE(mangled, ret, cname, ...) static ret cname(__VA_ARGS__);DM_REGISTER("swhle", hle_ent, hle_ent_##cname, {mangled,(void *)cname});static ret cname(__VA_ARGS__)
// HLE_FORCE：模块里有也不用它的，全改到宿主这边。why 写明为什么要接，只给看代码的人看。
// 宿主代码要的栈比原程序的线程给的大（有的只有几 KB），所以登记的是个小门：把真函数的地址放进 x16、栈上参数的字节数放进 x17，去 dm_bigstack_enter_n 换栈（hle_bigstack.c）。
// 头八个参数走寄存器，栈上最多再带 64 字节
#define HLE_COUNT(...) HLE_PICK(__VA_ARGS__,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1)
#define HLE_PICK(a,b,c,d,e,f,g,h,i,j,k,l,m,n,o,p,q,count,...) count
#define HLE_SPILL(n) ((n)>8?((n)-7)/2*16:0)
#if defined(__x86_64__)                                      // x86 上我们的函数本来就在宿主栈上跑
#define HLE_FORCE(mangled, why, ret, cname, ...) HLE_FORCE_DIRECT(mangled,why,ret,cname,__VA_ARGS__)
#else
#ifdef __ELF__
#define HLE_DOOR "adrp x16,%0\nadd x16,x16,:lo12:%0\nmov x17,%1\nb dm_bigstack_enter_n"
#else
#define HLE_DOOR "adrp x16,%0@PAGE\nadd x16,x16,%0@PAGEOFF\nmov x17,%1\nb _dm_bigstack_enter_n"
#endif
#define HLE_FORCE(mangled, why, ret, cname, ...) \
    _Static_assert(HLE_COUNT(__VA_ARGS__)<=16,#cname " 的参数太多，换栈时带不过去"); \
    static ret cname(__VA_ARGS__) __attribute__((used)); \
    static __attribute__((naked)) void cname##_door(void){__asm__(HLE_DOOR::"S"(cname),"i"(HLE_SPILL(HLE_COUNT(__VA_ARGS__))));} \
    DM_REGISTER("swforce", hle_ent, hle_force_##cname, {mangled,(void *)cname##_door}); \
    static ret cname(__VA_ARGS__)
#endif
// HLE_FORCE_DIRECT：同上，但不换栈。只给里头要跑原程序自己代码的用（小模块的开头、收尾）：那边要多大的栈由游戏定，还可能自己换栈
#define HLE_FORCE_DIRECT(mangled, why, ret, cname, ...) static ret cname(__VA_ARGS__);DM_REGISTER("swforce", hle_ent, hle_force_##cname, {mangled,(void *)cname});static ret cname(__VA_ARGS__)
void *dm_bigstack_caller(void *ra);                          // HLE_FORCE 的函数里问“原程序从哪叫的我”：传 __builtin_return_address(0)

// ---------- 对名字时用（hle.c） ----------
static inline uint32_t hle_hash(const char *s){uint32_t h=5381;for(;*s;s++)h=h*33+(uint8_t)*s;return h;}      // ELF 的 GNU 散列，模块自带的表也是它
void *hle_find(const char *name,uint32_t hash,int force);    // 宿主有没有接这个名字
void *hle_stub(const char *name);                            // 没人有的名字：给一个叫到了才报的占位
void gate_add(uint64_t ret,uint64_t base,const char *kind,unsigned arg,uint32_t from),gate_seal(void);

// ---------- 线程（hle_thread.c） ----------
uint64_t dm_guest_frame(void);                               // 上过多少次屏

// ---------- 系统、文件、手柄 ----------
enum{DM_APPLET_RESOURCE_USER_ID=0x80};

// ---------- 存档夹（hle_save.c）。原程序的 save: 由 hle_fs.c 转过来，路径连 save: 一起给 ----------
Result dm_save_mount(void),dm_save_commit(void),dm_save_type(int32_t *out,const char *path),dm_save_create(const char *path,int64_t size),dm_save_delete(const char *path);
Result dm_save_open(uint64_t *out,const char *path,int how),dm_save_size(int64_t *out,uint64_t h),dm_save_read(size_t *got,uint64_t h,int64_t at,void *to,size_t n),dm_save_write(uint64_t h,int64_t at,const void *from,size_t n);      // how：1 读，2 写
void dm_save_close(uint64_t h);
uint64_t dm_fs_commit_count(void);void dm_fs_save_revive(void),dm_fs_save_settle(void),dm_fs_poison_save(int why);int dm_fs_save_sealed(void),dm_fs_save_busy(void),dm_fs_save_wait(int ms);      // 给 ledger.h、sidebook.h、退出那头：等后台那份存完；提交成了几回；动笔之前补救；旁边的小账没写成，这次提交作废；是不是只读顶着

// ---------- 声音 ----------
void dm_audio_suspend(int on),dm_audio_reset(void),dm_audio_mute_set(int on),dm_audio_route_changed(void);      // 外头叫的：切后台、来电、退出；声音服务重启；静音；换耳机
// 出声口（hle_audio.c），只有出帧线程（hle_audren.c）叫
int dm_out_open(void);                                       // 在后台队列上开，立刻返回
void dm_out_push(const int32_t *l,const int32_t *r,int n);   // 削顶、要存盘就存、进环。没地方了就丢，照 dm_out_room 来不会丢
int dm_out_room(void);                                       // 离“备多少”还差几格，不大于 0 是够了
int dm_out_wait(int ms);                                     // 睡到声卡拿过一次或到点，返回还差几格。声卡没来、按钟点扔、重开都在这里顺手做
void dm_out_period(uint64_t *ns);                            // 声卡多久来一次
