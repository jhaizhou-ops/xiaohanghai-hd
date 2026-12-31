// 光杆装载：两个模块装到固定地址，绑好互相的引用，不起系统。两种机器上同一份代码、同样的地址，所以连指针都能逐位比。
#pragma once
#include "port.h"
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/mman.h>
#include <sys/stat.h>
#define BASE0 0x200000000000ull
#define BASE1 0x201000000000ull
#define ARENA 0x300000000000ull
#define VTAB  0x301000000000ull
#define HOOKP 0x302000000000ull                             // 假函数的地址：虚表、挂钩、没人实现的外部函数都指到这里。那页谁都不许读，跳过来才算数
#define GATE  0x303000000000ull                             // 系统调用关口
#define TLSP  0x304000000000ull                             // 线程存储
typedef struct{const char *name;u8 *b;u64 size,text,ro,data,key,patch,file;}Bin;
static Bin bin[2]={{.name="main"},{.name="sdk"}};
#if defined(__x86_64__)||defined(XLARM)
#include "run.h"
#endif
#if !defined(__x86_64__)
#include <libkern/OSCacheControl.h>
#ifdef __cplusplus
extern "C"
#endif
void hooktramp(void);
#endif
static void *fixed(u64 at,u64 n,int prot){void *p=mmap((void*)at,n,prot,MAP_PRIVATE|MAP_ANON|MAP_FIXED,-1,0);if(p==MAP_FAILED){perror("mmap");exit(3);}return p;}
static u64 fixup(const char *dir,const char *m,const char *k){char p[2000],l[500],name[64];u64 v;snprintf(p,sizeof p,"%s/%s.fixups.tsv",dir,m);FILE *f=fopen(p,"r");if(!f){perror(p);exit(3);}while(fgets(l,sizeof l,f))if(sscanf(l,"# %63s %lli",name,(long long*)&v)==2&&!strcmp(name,k)){fclose(f);return v;}fprintf(stderr,"%s 里没有 %s\n",p,k);exit(3);}
typedef struct{u32 name;u8 info,other;u16 shndx;u64 value,size;}Sym;typedef struct{u64 off,info;i64 add;}Rela;
static u64 dyn(Bin *m,i64 tag){u8 *b=m->b;u8 *mod=b+*(u32*)(b+4);u64 *d=(u64*)(mod+*(i32*)(mod+4));for(;d[0];d+=2)if((i64)d[0]==tag)return d[1];return 0;}
static u64 symbol(const char *s){                          // 只有几百个引用、两万多个名字：先排个表
    static struct{u64 h,a;}*tab;static u32 cap=1<<17;if(!tab){*(void**)&tab=calloc(cap,16);for(int k=0;k<2;k++){Bin *m=bin+k;Sym *y=(Sym*)(m->b+dyn(m,6)),*e=(Sym*)(m->b+dyn(m,5));const char *st=(char*)m->b+dyn(m,5);for(;y<e;y++)if(y->shndx){u64 h=5381;for(const char *p=st+y->name;*p;p++)h=h*33+(u8)*p;for(u32 i=h&(cap-1);;i=(i+1)&(cap-1))if(!tab[i].a||tab[i].h==h){if(!tab[i].a)tab[i].h=h,tab[i].a=(u64)m->b+y->value;break;}}}}
    u64 h=5381;for(const char *p=s;*p;p++)h=h*33+(u8)*p;for(u32 i=h&(cap-1);tab[i].a;i=(i+1)&(cap-1))if(tab[i].h==h)return tab[i].a;return 0;
}
static u64 slots_[304];static int bare_stubs;                    // 要不要往代码段放转接码。全函数对拍不放：随机指针会把代码当数据读，两边得一样

#if defined(__x86_64__)||defined(XLARM)
u64 port_tsd(void){return (u64)slots_;}
#endif
static void load(const char *dir){
    u64 at[2]={BASE0,BASE1};
    for(int k=0;k<2;k++){
        Bin *m=bin+k;char p[2000];snprintf(p,sizeof p,"%s/%s.patched.bin",dir,m->name);int f=open(p,O_RDONLY);struct stat s;if(f<0||fstat(f,&s)){perror(p);exit(3);}
        m->file=s.st_size;m->size=(s.st_size+0xffff)&~0xffffull;m->text=fixup(dir,m->name,"TEXT_END");m->ro=fixup(dir,m->name,"RO_OFF");m->data=fixup(dir,m->name,"DATA_OFF");m->key=fixup(dir,m->name,"KEY_PAGE_OFF");m->patch=fixup(dir,m->name,"PATCH_OFF");
        m->b=(u8*)fixed(at[k],m->size,PROT_READ|PROT_WRITE);for(u64 o=0;o<(u64)s.st_size;){ssize_t r=pread(f,m->b+o,1<<24,o);if(r<=0){perror("read");exit(3);}o+=r;}close(f);
    }
    fixed(HOOKP,0x10000,PROT_NONE);fixed(GATE,0x4000,PROT_NONE);
    int none=0;
    for(int k=0;k<2;k++){
        Bin *m=bin+k;u8 *b=m->b;Sym *y=(Sym*)(b+dyn(m,6));const char *st=(char*)b+dyn(m,5);
        for(int t=0;t<2;t++){Rela *r=(Rela*)(b+dyn(m,t?23:7)),*e=(Rela*)((u8*)r+dyn(m,t?2:8));for(;r<e;r++){
            u32 ty=(u32)r->info,si=(u32)(r->info>>32);u64 v;if(ty==1027)v=(u64)b+r->add;else{Sym *s=y+si;v=s->shndx?(u64)b+s->value:symbol(st+s->name);if(!v)v=HOOKP,none++;v+=ty==1026?0:r->add;}*(u64*)(b+r->off)=v;}}
        u64 *key=(u64*)(b+m->key);
#if defined(__x86_64__)||defined(XLARM)
        for(int i=0;i<4;i++)key[i]=8*(300+i);
#else
        static pthread_key_t q[4]={300,301,302,303};if(!k){pthread_key_t t=0;while(t<303)if(pthread_key_create(&t,0)){fprintf(stderr,"线程槽不够\n");exit(3);}pthread_setspecific(q[3],(void*)GATE);u64 *tls=(u64*)fixed(TLSP,0x10000,PROT_READ|PROT_WRITE);pthread_setspecific(q[1],tls+0x400);pthread_setspecific(q[2],tls+0x1000);}
        for(int i=0;i<4;i++)key[i]=8*q[i];
#endif
        for(int i=64;i<1024;i++)key[i]=HOOKP;                // 挂钩的指针格
    }
#if defined(__x86_64__)||defined(XLARM)
    u64 *tls=(u64*)fixed(TLSP,0x10000,PROT_READ|PROT_WRITE);slots_[301]=(u64)(tls+0x400);slots_[302]=(u64)(tls+0x1000);slots_[303]=GATE;
    port_base[0]=BASE0;port_base[1]=BASE1;if(bare_stubs)for(int k=0;k<2;k++){int bad=port_stubs(k,bin[k].b,(u32)(bin[k].text+15&~15ull));if(bad)fprintf(stderr,"%s 有 %d 个入口放不下转接码\n",bin[k].name,bad);}
#else
    for(int k=0;k<2;k++){Bin *m=bin+k;u64 rx=m->data&~0x3fffull;if(mprotect(m->b,rx,PROT_READ|PROT_EXEC)){perror("text");exit(3);}u64 q=m->patch&~0x3fffull;if(mprotect(m->b+q,m->size-q,PROT_READ|PROT_EXEC)){perror("patch");exit(3);}sys_icache_invalidate(m->b,m->size);}
#endif
#if defined(__x86_64__)
    for(int k=0;k<2;k++){Bin *m=bin+k;u64 q=m->patch&~0x3fffull;if(mprotect(m->b,m->data&~0x3fffull,PROT_READ|PROT_EXEC)||mprotect(m->b+q,m->size-q,PROT_READ)){perror("text");exit(3);}}
#endif
    if(getenv("SAY"))fprintf(stderr,"没人实现的引用 %d 处\n",none);
}
