// 原程序 → 我们的函数，在 Windows 上挑约定。默认当 Windows 约定；宿主层登记过的按 System V；浮点、整数混着传的 Windows 函数按登记的样子重排
#include "run.h"
#include "abi.h"
#include <stdio.h>
#include <stdlib.h>
enum{CAP=1<<14};static struct{u64 f;const char *how;}tab[CAP];
void port_say_abi(void *f,const char *how){for(u32 i=(u32)((u64)f*0x9e3779b97f4a7c15ull>>50);;i=(i+1)&(CAP-1))if(!tab[i].f||tab[i].f==(u64)f){tab[i].how=how;tab[i].f=(u64)f;return;}}
static int watch;__attribute__((constructor)) static void look(void){watch=getenv("PORT_ABI")!=0;}
void port_host(C *c,u64 to){
    const char *how=0;for(u32 i=(u32)(to*0x9e3779b97f4a7c15ull>>50);tab[i].f;i=(i+1)&(CAP-1))if(tab[i].f==to){how=tab[i].how;break;}
    // PORT_ABI=1：没登记过的逐个报出来，拿去和挂钩表对
    if(!how){if(watch){static volatile long lock;static u64 seen[4096];static int n;while(__sync_lock_test_and_set(&lock,1));int k=0;while(k<n&&seen[k]!=to)k++;if(k==n&&n<4096){seen[n++]=to;extern char __ImageBase;fprintf(stderr,"[约定] %llx\n",(unsigned long long)(to-(u64)&__ImageBase));}__sync_lock_release(&lock);}port_host_ms(c,to);return;}
    if(how[0]=='s'){port_host_sysv(c,to);return;}
    if(how[0]=='i'){port_host_ms(c,to);return;}            // 全是一类参数：不用重排
    _Alignas(16) C k;memcpy(&k,c,offsetof(C,lr_host));u64 st[8];int x=0,v=0,n=0;for(const char *p=how;*p;p++,n++){const u64 q=*p=='f'?c->v[v++].d[0]:x<8?c->x[x++]:((u64*)c->sp)[x++-8];if(n<8)k.x[n]=q;else st[n-8]=q;if(n<8)k.v[n].d[0]=q;}
    if(n>8){k.sp=(u64)st;}else k.sp=c->sp;port_host_ms(&k,to);c->x[0]=k.x[0];c->v[0]=k.v[0];
}
