// 宿主层里原来用 ARM 汇编写的几样，在 x86 上的替身：系统调用关口、新线程进原程序、没人实现的函数。只给 port/host.py 编。
#include "dm.h"
#include "run.h"
#include <pthread.h>
const uint8_t unimpl_stubs[4096*8]={1};void dm_gate(void){__builtin_trap();}      // 只当地址用，没人执行
uint64_t gate_dispatch(uint64_t ret,uint64_t *regs);uint64_t unimpl_c(unsigned k,const uint64_t *regs);
#ifdef _WIN32
void *w_tsd(void);u64 port_tsd(void){return (u64)w_tsd();}       // port/win/apple.c 自己备的那一排
#else
u64 port_tsd(void){return (u64)pthread_self()+224;}        // macOS x86-64 的线程槽数组从这里起；loader.c 的 key_check 开机时核对
#endif
uint64_t *port_regs(void){return port_self()->x;}
uint64_t *port_sret(void){return (uint64_t*)port_self()->x[8];}
static int special(C *c,u64 to){
    if(to==(u64)dm_gate){        // 关口：改写器先把 x29、x30 压在 [sp]，再 blr 过来；x30 就是关口的编号
        struct{u64 x[32];V v[32];u64 nzcv,fpsr,fpcr,sp;}f;memcpy(f.x,c->x,sizeof c->x);f.x[29]=*(u64*)c->sp;memcpy(f.v,c->v,sizeof f.v);f.nzcv=c->nzcv;f.fpsr=c->fpsr;f.fpcr=c->fpcr;f.sp=c->sp;const u64 sp=c->sp;
        gate_dispatch(c->x[30],f.x);memcpy(c->x,f.x,29*8);memcpy(c->v,f.v,sizeof f.v);c->sp=sp;return 1;
    }
    if(to-(u64)unimpl_stubs<sizeof unimpl_stubs){c->x[0]=unimpl_c((unsigned)((to-(u64)unimpl_stubs)/8),c->x);return 1;}
    return 0;
}
static void fatal(const char *s){dm_backtrace(port_self()->x[29]);die("%s",s);}
__attribute__((constructor)) static void up(void){port_special=special;port_fatal=fatal;}
void dm_thread_enter(uint64_t entry,uint64_t arg,uint64_t sp){port_run(entry,arg,sp);dm_thread_returned();}
void probe_install(void){}void probe_atrace(uint64_t a,uint64_t n){}      // 调试探头，只认 ARM
