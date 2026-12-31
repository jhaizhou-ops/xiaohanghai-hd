// 每条线程的家当：四个线程槽、关口用的栈；和宿主借 sdk 开一条齐全的线程
#include "hle.h"
#include <sys/mman.h>
enum{TLS=8<<10,TLR=0x200,OBJECT=0x400,GATE=1<<20};
static pthread_key_t own,top;                                // 申请到的那块内存；关口栈的栈顶
__attribute__((constructor)) static void up(void){if(pthread_key_create(&own,free)||pthread_key_create(&top,NULL))abort();}
void guest_thread_init(void){
    uint8_t *p=calloc(1,TLS+TLR+OBJECT);if(!p||pthread_setspecific(own,p))die("线程的家当开不出来");      // 原程序会改下面几格，所以放的时候照 own 放
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE,0);      // 主线程也要：不定这一档，机器一挤它会晚醒两三百毫秒（qa/线程 的停钟那项量的）
    pthread_setspecific(g_key18,NULL);
    pthread_setspecific(g_keytls,p);                         // 顶替 tpidr_el0
    pthread_setspecific(g_keytlr,p+TLS);                     // 顶替 tpidrro_el0：系统调用的参数区
    pthread_setspecific(g_keygate,(void *)dm_gate);
    *(void **)(p+TLS+0x1f8)=p+TLS+TLR;                       // 当前线程对象。sdk 自己会来填真的，填之前先指着一块空的，免得头几步读空指针
}

// ---------- 关口栈 ----------
// 关口里的活不能在原程序的栈上干：那块有的只有 16 KB，线程一记成退出还会被别的线程当场收走。普通线程用自己系统栈上剩下的那段；
// 主线程的原版代码就跑在系统栈上，得另开一块。x86 上译文自己有栈，宿主的活本来就在系统栈上
#ifdef __x86_64__
void guest_gate_stack(void){}
#else
__attribute__((visibility("hidden"))) void dm_gate_here(uint64_t sp){pthread_setspecific(top,(void *)sp);}      // entry.S：进原程序之前报一声，往下的都归关口
void guest_gate_stack(void){
    const size_t pg=getpagesize();uint8_t *p=mmap(NULL,GATE+pg,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);
    if(p==MAP_FAILED||mprotect(p,pg,PROT_NONE))die("关口栈开不出来");      // 底下一页不许碰，用穿了当场停
    dm_gate_here((uint64_t)p+pg+GATE);
}
__attribute__((visibility("hidden"))) uint64_t dm_gate_room(uint64_t sp){      // 关口换到哪儿：人已经在关口栈上（宿主的活里又跑了原程序）就接着往下用
    const uint64_t t=(uint64_t)pthread_getspecific(top);
    if(!t){static const char why[]="[dm] FATAL 这条线程没有关口栈\n";write(2,why,sizeof why-1);abort();}      // 人还在小栈上，不排版日志
    return t-sp<GATE?sp:t;
}
#endif

// ---------- 宿主开线程 ----------
// 混音那条要叫游戏自己的分配器和锁，线程对象、句柄、线程槽一样都不能少，所以叫 sdk 自己开
typedef struct{_Alignas(16) uint8_t type[0x200];void (*fn)(void *),*arg,*room;}lent;      // 头一格是 nn::os::ThreadType，0x1c0 字节
static void *need(const char *name){void *p=guest_sym(name);if(!p)die("开线程要的 %s 找不到",name);return p;}
static void lent_main(void *p){lent *t=p;dm_thread_ours();t->fn(t->arg);}
void *dm_guest_thread_spawn(void (*fn)(void *),void *arg,int prio,size_t n){
    enum{PAGE=0x1000};n=(n+PAGE-1)&~(size_t)(PAGE-1);lent *t=calloc(1,sizeof *t);if(!t)die("开线程：内存不够");
    t->fn=fn;t->arg=arg;t->room=((void *(*)(size_t))need("malloc"))(n+PAGE);if(!t->room)die("开线程：原程序的堆里没地方放栈");      // sdk 要拿栈去叫 MapMemory，宿主自己的内存通不过
    void *stack=(void *)(((uint64_t)t->room+PAGE-1)&~(uint64_t)(PAGE-1));
    const int bad=((int (*)(void *,void (*)(void *),void *,void *,size_t,int))need("_ZN2nn2os12CreateThreadEPNS0_10ThreadTypeEPFvPvES3_S3_mi"))(t,lent_main,t,stack,n,prio);
    if(bad)die("sdk 开不出线程 %#x",bad);
    ((void (*)(void *))need("_ZN2nn2os11StartThreadEPNS0_10ThreadTypeE"))(t);return t;
}
void dm_guest_thread_join(void *p){
    lent *t=p;((void (*)(void *))need("_ZN2nn2os10WaitThreadEPNS0_10ThreadTypeE"))(t);((void (*)(void *))need("_ZN2nn2os13DestroyThreadEPNS0_10ThreadTypeE"))(t);
    ((void (*)(void *))need("free"))(t->room);free(t);
}
