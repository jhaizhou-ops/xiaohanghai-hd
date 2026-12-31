// 运行时：地址 → 译文、每条线程的寄存器、两边互相调的转接。只在 x86-64 上编。
// 规矩：原程序的指针就是真地址，两边共用一份内存。原程序的函数地址上放了几个字节的 x86 转接码，所以我们的 C 代码照地址直接调得通，CALL 不用改。
#include "port.h"
#include "run.h"
#include "table.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sched.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#ifdef __APPLE__
#include <mach/mach_time.h>
#endif
u64 port_base[16];
#define T port_mods
static __thread C *self;
int (*port_special)(C *c,u64 to);                          // 宿主自己要接的特殊地址（系统调用关口），接了返回 1
void (*port_fatal)(const char *what);

static void die_(const char *s){if(port_fatal)port_fatal(s);fprintf(stderr,"[译文] %s\n",s);abort();}
int port_find(u64 a,u32 *off){for(int m=0;m<port_nmods;m++)if(port_base[m]&&a-port_base[m]<*T[m].text){*off=(u32)(a-port_base[m]);return m;}return -1;}
_Noreturn void port_trap(C *c,int mod,u32 at,const char *why){char s[200];snprintf(s,sizeof s,"停在 %s+%#x：%s（上一层 %#llx）",T[mod].name,at,why,(unsigned long long)c->x[30]);die_(s);__builtin_unreachable();}
static inline Fn look(int m,u32 off){
    u32 i=T[m].slot[off>>4];if(i)for(;T[m].at[i]<=off;i++)if(T[m].at[i]==off)return T[m].fn[i];return 0;
}
static COLD void lost(C *c,int m,u32 off){char s[200];snprintf(s,sizeof s,"%s+%#x 不是已知的函数开头（从 %#llx 来）",T[m].name,off,(unsigned long long)c->x[30]);die_(s);}
void port_icall(C *c,u64 to){
    for(int m=0;m<port_nmods;m++)if(to-port_base[m]<*T[m].text&&port_base[m]){Fn f=look(m,(u32)(to-port_base[m]));if(!f)lost(c,m,(u32)(to-port_base[m]));f(c);return;}
    const u64 lr=c->x[30];if(port_special&&port_special(c,to)){c->x[30]=lr;return;}
    const u64 was=c->lr_host;c->lr_host=lr;port_host(c,to);c->lr_host=was;c->x[30]=lr;       // 我们的函数里再调原程序、再绕回来，“谁调的我”不能变
}
void port_jcall(C *c){port_icall(c,c->to);}

// ---------- 线程 ----------
static pthread_key_t gone;static pthread_once_t once=PTHREAD_ONCE_INIT;
enum{STACK=4<<20,GUARD=16384};
#if defined(_WIN32)
#include <malloc.h>
static void *aligned(size_t n){return _aligned_malloc(n,64);}static void unaligned(void *p){_aligned_free(p);}
#else
static void *aligned(size_t n){void *p;return posix_memalign(&p,64,n)?0:p;}static void unaligned(void *p){free(p);}
#endif
static void drop(void *p){C *c=p;if(c->stack)munmap(c->stack,c->stackSize);unaligned(c);}
static void key(void){pthread_key_create(&gone,drop);}
static COLD C *fresh(void){
    pthread_once(&once,key);C *c=aligned(sizeof *c);if(!c)abort();memset(c,0,sizeof *c);c->exAddr=~0ull;
    c->stackSize=STACK+GUARD;c->stack=mmap(0,c->stackSize,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);if(c->stack==MAP_FAILED)abort();mprotect(c->stack,GUARD,PROT_NONE);
    c->sp=(u64)c->stack+c->stackSize-256;self=c;pthread_setspecific(gone,c);return c;
}
C *port_self(void){C *c=self;return c?c:fresh();}
void *port_caller(void){return (void*)port_self()->lr_host;}
void *port_frame(void){C *c=port_self();u64 *f=(u64*)((c->sp-256)&~15ull);f[0]=c->x[29];f[1]=c->lr_host;return f;}      // 摆在原程序的栈顶下面，地址比它的各层栈帧都低，和 ARM 上一样
void port_run(u64 entry,u64 arg,u64 sp){C *c=port_self();c->sp=sp;c->x[29]=0;c->x[30]=0;c->x[0]=arg;port_icall(c,entry);}

// ---------- 我们的代码 → 原程序。entry.S 把 x86 的参数寄存器排成一份 Args 交过来 ----------
SYSV void port_enter_c(Args *a){
    C *c=port_self();u64 to=a->to,sp=c->sp;const u64 *st=a->stack;int k=0;
    if(a->kind==2){                                        // Windows 约定：前四个参数按位置，整数、浮点各占一套寄存器的同一位；栈上先空 32 字节
        for(int i=0;i<4;i++)c->x[i]=a->r[i];for(int i=4;i<8;i++)c->x[i]=st[i];k=8;
    }else{
        if(a->kind){c->x[8]=a->r[0];for(int i=0;i<5;i++)c->x[i]=a->r[i+1];c->x[5]=st[k++];}else for(int i=0;i<6;i++)c->x[i]=a->r[i];
        c->x[6]=st[k++];c->x[7]=st[k++];
    }
    c->sp=(sp-64)&~15ull;memcpy((void*)c->sp,st+k,64);        // 第九个起的参数，两边都是一格八字节
    memcpy(c->v,a->v,sizeof a->v);c->x[30]=st[-1];
    u32 off;int m=port_find(to,&off);Fn f=look(m,off);if(!f)lost(c,m,off);
    f(c);
    a->r[0]=a->kind==1?c->x[8]:c->x[0];a->r[1]=c->x[1];a->v[0]=c->v[0];a->v[1]=c->v[1];c->sp=sp;
}
// 每个入口地址上放几扇门，每扇是一条 5 字节的 call：
//   Mac：+0 普通，+8 返回大结构体的。Windows：+0 给 Windows 约定的普通函数指针，+5 给 CALL、VT 宏，+10 是宏里返回大结构体的（宏标了和 Mac 相同的约定）
// 隔得不够远的入口（系统库里手写的汇编）只放得下第一扇，或者一扇也放不下，返回放不下的个数
#if defined(_WIN32)
enum{DOORS=3,STEP=5};
#else
enum{DOORS=2,STEP=8};
#endif
int port_stubs(int m,u8 *text,u32 hop){                    // hop：代码段后面空着的 PORT_HOP 字节（段尾到下一页），放几格远跳
    extern void port_enter(void),port_enter_sret(void);int bad=0;u32 n=*T[m].n;const u32 *at=T[m].at;
#if defined(_WIN32)
    extern void port_enter_ms(void);const u64 far_[DOORS]={(u64)port_enter_ms,(u64)port_enter,(u64)port_enter_sret};
#else
    const u64 far_[DOORS]={(u64)port_enter,(u64)port_enter_sret};
#endif
    for(int k=0;k<DOORS;k++){u8 *p=text+hop+16*k;p[0]=0xff;p[1]=0x25;memset(p+2,0,4);memcpy(p+6,&far_[k],8);}    // jmp [rip+0]，后面跟八字节地址
    for(u32 i=1;i<=n;i++){
        u32 a=at[i],b=at[i+1]==0xffffffff?*T[m].text:at[i+1];
        for(int k=0;k<DOORS;k++){u32 q=a+STEP*k;if(q+5>b){if(!k)bad++;break;}i32 rel=(i32)(hop+16*k-(q+5));text[q]=0xe8;memcpy(text+q+1,&rel,4);}
    }
    return bad;
}

// ---------- 长跳转 ----------
enum{NJ=32};static __thread struct{u64 at;u64 sp;PortJmp jb;}jump[NJ];static __thread int jnext;
PortJmp *port_setjmp(C *c){int k=-1;for(int i=0;i<NJ;i++)if(jump[i].at==c->x[0])k=i;if(k<0)k=jnext++%NJ;jump[k].at=c->x[0];jump[k].sp=c->sp;return &jump[k].jb;}
void port_longjmp(C *c,u64 jb){for(int i=0;i<NJ;i++)if(jump[i].at==jb&&jb)PORT_JUMP(jump[i].jb);die_("长跳转的去处不在表里");__builtin_unreachable();}
#ifdef RETCHK
void port_badret(C *c,u64 want){char s[200];u32 a,b;int m=port_find(want,&a),n=port_find(c->x[30],&b);snprintf(s,sizeof s,"该回 %s+%#x，却要回 %#llx（模块 %d）",m<0?"?":T[m].name,a,(unsigned long long)c->x[30],n);die_(s);__builtin_unreachable();}
#endif

static const u8 *raw[16];                                  // 改写过的代码文件，只读映射：宿主要看原指令时从这里读，内存里那份开头几个字节是转接码
u32 port_word(const u32 *p){u32 off;int m=port_find((u64)p,&off);return m>=0&&raw[m]?*(const u32*)(raw[m]+off):*p;}
int port_load(const char *name,u8 *base,const char *file){                  // 装载时叫一次，代码段还能写的时候
    for(int m=0;m<port_nmods;m++)if(!strcmp(T[m].name,name)){
        u32 hop=(*T[m].text+15)&~15u;static const u8 zero[PORT_HOP];if(!(hop&4095)||(hop&4095)>4096-PORT_HOP||memcmp(base+hop,zero,PORT_HOP))hop=(*T[m].text-PORT_HOP)&~15u;   // 段尾到下一页的空隙；没有就用段里最后那几十个字节的零
        if(memcmp(base+hop,zero,PORT_HOP))return -1;
        port_base[m]=(u64)base;port_stubs(m,base,hop);int f=open(file,O_RDONLY);if(f>=0){void *q=mmap(0,*T[m].text,PROT_READ,MAP_PRIVATE,f,0);if(q!=MAP_FAILED)raw[m]=q;close(f);}return 0;
    }
    return -1;
}

// ---------- 杂 ----------
u64 port_ticks(void){                                      // Switch 的计数器 19.2 MHz
    struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (u64)t.tv_sec*19200000ull+(u64)t.tv_nsec*12/625;
}
#if defined(__x86_64__)
void port_pause(void){_mm_pause();}
static const u8 FX[6][2]={{0,0},{1,7},{2,1},{3,2},{4,3},{5,4}};   // mxcsr 的位 → fpsr 的位：无效、非规格数、除零、上溢、下溢、不精确
u32 port_fpsr(C *c){u32 m=_mm_getcsr(),r=c->fpsr;for(int i=0;i<6;i++)if(i!=1&&m>>FX[i][0]&1)r|=1u<<FX[i][1];return r;}
void port_fpsr_put(C *c,u32 v){c->fpsr=v;_mm_setcsr(_mm_getcsr()&~63u);}
void port_fpcr(C *c,u32 v){
    static const unsigned R[4]={_MM_ROUND_NEAREST,_MM_ROUND_UP,_MM_ROUND_DOWN,_MM_ROUND_TOWARD_ZERO};c->fpcr=v;
    _mm_setcsr((_mm_getcsr()&~(_MM_ROUND_MASK|_MM_FLUSH_ZERO_MASK|0x40))|R[v>>22&3]|(v>>24&1?_MM_FLUSH_ZERO_ON|0x40:0));
}
#else                                                      // ARM 上只为拆账用，不跑整个游戏
void port_pause(void){}u32 port_fpsr(C *c){return c->fpsr;}void port_fpsr_put(C *c,u32 v){c->fpsr=v;}void port_fpcr(C *c,u32 v){c->fpcr=v;}void port_host(C *c,u64 to){abort();}void port_enter(void){abort();}void port_enter_sret(void){abort();}
#endif
