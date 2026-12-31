// 大栈：原程序的线程有的只有几 KB 的栈，宿主代码一跑就撑破。被接管的函数和画图接口都先从这里过一道：人在原程序的栈上，就换到本线程专用的一块，办完换回来
#include "hle.h"
#include <stdarg.h>
#include <sys/mman.h>
static void say(const char *fmt,va_list *ap){                // 先排好一整行再写，几条线程一起打也不会串
    char line[2048],*p=line;va_list again;va_copy(again,*ap);int n=vsnprintf(line,sizeof line-1,fmt,*ap);
    if(n>=(int)sizeof line-1&&(p=malloc(n+2)))vsnprintf(p,n+1,fmt,again);else if(n>=(int)sizeof line-1)p=line,n=sizeof line-2;
    va_end(again);if(n<0)return;
    p[n]='\n';fwrite(p,1,n+1,stderr);if(p!=line)free(p);
}
#ifdef __aarch64__
enum{ROOM=512<<10,TOP=16};                                   // 最顶上 16 字节归自己：头一格记着从哪一层换过来的，没人用时是 0
static pthread_key_t key;
static void drop(void *top){const size_t pg=getpagesize();munmap((uint8_t *)top+TOP-ROOM-pg,ROOM+pg);}
__attribute__((constructor)) static void up(void){if(pthread_key_create(&key,drop))abort();}
// 下面两个是汇编叫的，人还在原程序的小栈上，不许排版日志
static _Noreturn void stop(const char *why){write(2,why,strlen(why));abort();}
static __attribute__((noinline)) uint64_t *fresh(void){
    const size_t pg=getpagesize();uint8_t *p=mmap(NULL,ROOM+pg,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);
    if(p==MAP_FAILED||mprotect(p,pg,PROT_NONE))stop("[dm] FATAL 大栈开不出来\n");      // 底下一页不许碰，用穿了当场停
    uint64_t *top=(uint64_t *)(p+pg+ROOM-TOP);pthread_setspecific(key,top);return top;
}
__attribute__((used,visibility("hidden"))) uint64_t *dm_bigstack_top(void){
    uint64_t *top=pthread_getspecific(key);if(!top)top=fresh();
    if(*top)stop("[dm] FATAL 大栈上还有一层没回来，又从原程序的栈上进来了\n");      // 宿主函数里跑原程序、原程序再自己换栈才会这样，这个游戏没有
    return top;
}
// x16 是真要去的函数，x17 是栈上参数的字节数。小栈上留一帧 176 字节：x29 x30 ｜ x0–x8 ｜ x16 x17 ｜ 大栈顶 ｜ d0–d7。
// x29 一直指着这一帧，顺着它往上走，过了宿主那几层正好接回原程序
// 几个名字都不往外露：安卓上露出去的要绕一道转接，转接会把 x16、x17 冲掉
#define INNER __attribute__((visibility("hidden")))
__asm__(".text\n.p2align 2\n.globl _dm_bigstack_enter\n.private_extern _dm_bigstack_enter\n.globl _dm_bigstack_enter_n\n.private_extern _dm_bigstack_enter_n\n"
".globl _dm_bigstack_back\n.private_extern _dm_bigstack_back\n.globl _dm_bigstack_run\n.private_extern _dm_bigstack_run\n"
"_dm_bigstack_run:\n"                                        // (函数, 甲, 乙) → 函数(甲, 乙)
"    mov x16, x0\n    mov x0, x1\n    mov x1, x2\n"
"_dm_bigstack_enter:\n"
"    mov x17, #0\n"
"_dm_bigstack_enter_n:\n"
"    adrp x9, _dm_guest_as@PAGE\n    add x9, x9, _dm_guest_as@PAGEOFF\n    ldp x10, x11, [x9]\n"
"    mov x9, sp\n    sub x9, x9, x10\n    cmp x9, x11\n    b.lo 1f\n    br x16\n"
"1:  stp x29, x30, [sp, #-176]!\n    mov x29, sp\n"
"    stp x0, x1, [x29, #16]\n    stp x2, x3, [x29, #32]\n    stp x4, x5, [x29, #48]\n    stp x6, x7, [x29, #64]\n    str x8, [x29, #80]\n    stp x16, x17, [x29, #88]\n"
"    stp d0, d1, [x29, #112]\n    stp d2, d3, [x29, #128]\n    stp d4, d5, [x29, #144]\n    stp d6, d7, [x29, #160]\n"
"    bl _dm_bigstack_top\n    str x0, [x29, #104]\n    str x29, [x0]\n"
"    ldp x16, x17, [x29, #88]\n    sub x9, x0, x17\n    mov sp, x9\n    add x10, x29, #176\n"
"2:  cbz x17, 3f\n    sub x17, x17, #16\n    add x11, x10, x17\n    ldp x12, x13, [x11]\n    add x11, x9, x17\n    stp x12, x13, [x11]\n    b 2b\n"
"3:  ldp x0, x1, [x29, #16]\n    ldp x2, x3, [x29, #32]\n    ldp x4, x5, [x29, #48]\n    ldp x6, x7, [x29, #64]\n    ldr x8, [x29, #80]\n"
"    ldp d0, d1, [x29, #112]\n    ldp d2, d3, [x29, #128]\n    ldp d4, d5, [x29, #144]\n    ldp d6, d7, [x29, #160]\n"
"    blr x16\n"
"_dm_bigstack_back:\n"
"    ldr x9, [x29, #104]\n    str xzr, [x9]\n    mov sp, x29\n    ldp x29, x30, [sp], #176\n    ret\n");
INNER void dm_bigstack_run(void (*fn)(const char *,va_list *),const char *a,va_list *b);extern INNER const char dm_bigstack_back[];
void *dm_bigstack_caller(void *ra){
    if(ra!=(void *)dm_bigstack_back)return ra;
    return *(void **)(*(uint64_t *)pthread_getspecific(key)+8);      // 留在小栈上那一帧里的 x30
}
#else                                                        // x86：宿主函数本来就在自己的栈上
static void dm_bigstack_run(void (*fn)(const char *,va_list *),const char *a,va_list *b){fn(a,b);}
void *dm_bigstack_caller(void *ra){return ra;}
#endif
void dm_log(const char *fmt,...){const int was=errno;va_list ap;va_start(ap,fmt);dm_bigstack_run(say,fmt,&ap);va_end(ap);errno=was;}
