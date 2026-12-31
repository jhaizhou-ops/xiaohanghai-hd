// 全函数对拍的一头：每个入口拿随机参数跑几遍，记下返回的寄存器和改过的内存。同一份源码编两种：ARM 直接跑原指令，x86 跑译文。
// 用法：fuzz <代码目录> <模块 0/1> <入口清单> <从第几个> <隔几个> <跑几遍> [只看第几遍]
#include "bare.h"
#include <setjmp.h>
#include <signal.h>
#include <stddef.h>
#include <sys/time.h>
static u64 seed;static u64 dice(void){u64 z=(seed+=0x9e3779b97f4a7c15ull);z=(z^z>>30)*0xbf58476d1ce4e5b9ull;z=(z^z>>27)*0x94d049bb133111ebull;return z^z>>31;}
enum{AR=0x40000,ST=0x80000,CH=0x4000,MAXD=4096};
enum{OK,FAULT,SYS,LATE,TRAP,WILD};                          // WILD：崩在我们摆的内存之外，另一头可能恰好踩进测试程序自己的内存，不能比
static sigjmp_buf out;static volatile int live;
static struct{u8 *lo,*hi;}reg[3];static u8 *dirty[MAXD],*copy;static int nd;
static u64 mix(u64 h,u64 v){h=(h^v)*0x9e3779b97f4a7c15ull;return h^h>>29;}
static u64 hh;static int calls;static u64 cs;
static u64 word(void){
    u64 r=dice();switch(r%20){case 0:case 1:case 2:case 3:case 4:case 5:case 6:return ARENA+(r>>8)%(AR*3/4)/8*8;case 7:case 8:case 9:return (r>>8)%100;case 10:case 11:case 12:case 13:return 0;case 14:return VTAB;
    case 15:{float f[2]={(float)(i32)(r>>32)/65536,(float)((r>>8)%1000)};u64 v;memcpy(&v,f,8);return v;}case 16:{double d=(double)(i64)dice()/(double)(1ull<<(r>>8)%60);u64 v;memcpy(&v,&d,8);return v;}case 17:return (r>>8)%0x10000;default:return dice();}
}
// 假函数：第几次被叫、参数是什么都记进指纹；还回一个按种子定的数
void hooked(C *c){u64 s=seed;calls++;hh=mix(hh,c->x[0]);hh=mix(hh,c->x[1]);hh=mix(hh,c->x[2]);hh=mix(hh,c->v[0].d[0]);if(calls>3000)siglongjmp(out,LATE);seed=cs+=0x1234567;c->x[0]=word();c->v[0]=(V){.d={word()}};seed=s;}
#if defined(__x86_64__)
static int special(C *c,u64 to){if(to==HOOKP){hooked(c);return 1;}siglongjmp(out,to==GATE?SYS:WILD);}   // 随机数当函数指针跳：原生那头会当场崩，这边也算崩
static void fatal(const char *s){if(getenv("SAY"))fprintf(stderr,"%s\n",s);siglongjmp(out,TRAP);}
static void enter(C *c,u64 f){c->to=f;port_icall(c,f);}
#else
extern void enter(C *c,u64 f);C *cur,hookc;
#endif
static int say;
static void onsig(int s,siginfo_t *i,void *u){
    u8 *a=(u8*)i->si_addr;if(!live){if(s==SIGALRM)return;fprintf(stderr,"测试程序自己崩了：信号 %d 地址 %p\n",s,(void*)a);_exit(9);}
#if defined(__arm64__)
    {ucontext_t *k=u;u64 pc=k->uc_mcontext->__ss.__pc;if(pc==HOOKP){k->uc_mcontext->__ss.__pc=(u64)hooktramp;return;}if(pc==GATE)siglongjmp(out,SYS);if(s!=SIGALRM&&(pc>=0x400000000000ull||pc<BASE0)&&(u64)a==pc)siglongjmp(out,WILD);}
#endif
    if(s==SIGSEGV||s==SIGBUS)for(int k=0;k<3;k++)if(a>=reg[k].lo&&a<reg[k].hi){
        a=(u8*)((u64)a&~(u64)(CH-1));for(int j=0;j<nd;j++)if(dirty[j]==a)siglongjmp(out,FAULT);
        if(nd>=MAXD)siglongjmp(out,LATE);memcpy(copy+(u64)nd*CH,a,CH);dirty[nd++]=a;mprotect(a,CH,PROT_READ|PROT_WRITE);return;}
#if defined(__arm64__)
    if(say){ucontext_t *k=u;u64 pc=k->uc_mcontext->__ss.__pc,lr=k->uc_mcontext->__ss.__lr;fprintf(stderr,"信号 %d 地址 %p 在 %#llx 上一层 %#llx\n",s,(void*)a,(unsigned long long)(pc&0x1fffffffffull),(unsigned long long)(lr&0x1fffffffffull));}
#else
    if(say)fprintf(stderr,"信号 %d 地址 %p 上一层 %#llx\n",s,(void*)a,(unsigned long long)(port_self()->x[30]&0x1fffffffffull));
#endif
    if(s==SIGBUS&&i->si_code==BUS_ADRALN)siglongjmp(out,WILD);   // 随机指针没对齐：ARM 的独占读写会报错，x86 不会
    siglongjmp(out,s==SIGALRM?LATE:s==SIGTRAP||s==SIGILL?TRAP:(u64)a<BASE0||(u64)a>=0x400000000000ull?WILD:FAULT);
}
int main(int n,char **v){
    if(n<7){fprintf(stderr,"参数不够\n");return 2;}
    load(v[1]);int mod=atoi(v[2]),from=atoi(v[4]),step=atoi(v[5]),runs=atoi(v[6]),only=n>7?atoi(v[7]):-1;
    static u32 at[80000];int na=0;FILE *f=fopen(v[3],"r");while(na<80000&&fscanf(f,"%x",at+na)==1)na++;fclose(f);
    u64 *arena=fixed(ARENA,AR+CH,PROT_READ|PROT_WRITE),*vt=fixed(VTAB,CH,PROT_READ|PROT_WRITE);u8 *stack=fixed(ARENA+0x10000000,ST+CH,PROT_READ|PROT_WRITE);for(int i=0;i<CH/8;i++)vt[i]=HOOKP;
    if(getenv("FILL")){seed=atoi(getenv("FILL"));u8 *b=bin[0].b;for(u64 *p=(u64*)(b+0x54d010),*e=(u64*)(b+bin[0].key);p<e;p++)*p=dice()%5?ARENA+(dice()%(AR*3/4))/8*8:word();}   // 主程序的全局变量填上像样的数，免得一上来就踩空指针
mprotect(vt,CH,PROT_READ);
    copy=mmap(0,(u64)MAXD*CH,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);
    for(int k=0;k<2;k++){reg[k].lo=bin[k].b+(bin[k].data&~(u64)(CH-1));reg[k].hi=bin[k].b+(bin[k].key&~(u64)(CH-1));mprotect(reg[k].lo,reg[k].hi-reg[k].lo,PROT_READ);}
#if defined(__x86_64__)
    port_special=special;port_fatal=fatal;C *c=port_self();u8 *own=c->stack;u64 ownn=c->stackSize;
#else
    static C cc;C *c=&cc;
#endif
    stack_t ss={.ss_sp=malloc(1<<16),.ss_size=1<<16};sigaltstack(&ss,0);struct sigaction sa={.sa_sigaction=onsig,.sa_flags=SA_SIGINFO|SA_ONSTACK|SA_NODEFER};int S[]={SIGSEGV,SIGBUS,SIGILL,SIGTRAP,SIGFPE,SIGALRM};for(int i=0;i<6;i++)sigaction(S[i],&sa,0);
    int ms=getenv("MS")?atoi(getenv("MS")):20;struct itimerval on={.it_value={0,ms*1000}},off={0};
    for(int q=from;q<na;q+=step){
        int late=0;say=only>=0;
        for(int r=only<0?0:only;r<(only<0?runs:only+1);r++){
            struct{u64 status,hash,regs;}o={0};
            if(late>=2){o.status=LATE;fwrite(&o,sizeof o,1,stdout);continue;}
            seed=((u64)mod<<56)^((u64)at[q]<<20)^(u64)r*0x9e37;for(int i=0;i<AR/8;i++)arena[i]=word();for(int i=0;i<AR/8;i+=8)if(dice()&1)arena[i]=VTAB;
            memset(stack+ST-0x10000,0,0x10000);memset((void*)TLSP,0,0x10000);
#if defined(__arm64__)
            __asm__ volatile("msr fpsr,xzr");
#else
            _mm_setcsr(0x1f80);
#endif
#if defined(__x86_64__)
            memset(c,0,offsetof(C,user));c->exAddr=~0ull;
#else
            memset(c,0,sizeof *c);
#endif
            for(int i=0;i<8;i++){c->x[i]=word();c->v[i].d[0]=word();}
            if(r&1)c->x[0]=ARENA+(dice()%(AR/2))/64*64;if(r&2)c->x[1]=ARENA+(dice()%(AR/2))/64*64;if(r&4)for(int i=0;i<4;i++){if(r&8)c->v[i].f[0]=(float)(i32)dice()/65536;else c->v[i].g[0]=(double)(i32)dice()/65536;}
            c->x[8]=ARENA+AR*3/4;for(int i=19;i<30;i++)c->x[i]=0x1111000000000000ull*(i&7)+i;for(int i=8;i<16;i++)c->v[i].d[0]=i;c->sp=(u64)stack+ST-0x1000;c->x[30]=0x5e5e5e5e;for(u64 *p=(u64*)c->sp;p<(u64*)(stack+ST);p++)*p=word();
            nd=0;hh=1;calls=0;cs=seed;setitimer(ITIMER_REAL,&on,0);live=1;int st=sigsetjmp(out,1);if(!st)enter(c,(u64)bin[mod].b+at[q]);live=0;setitimer(ITIMER_REAL,&off,0);
#if defined(__x86_64__)
            if(!st&&c->x[30]!=0x5e5e5e5e)st=WILD;           // 返回地址被随机数写坏：真机器会跳飞
#endif

            if(st==LATE)late++;
            u64 h=hh,g=1;
            if(!st){
                g=mix(g,c->x[0]);g=mix(g,c->x[1]);for(int i=0;i<4;i++){g=mix(g,c->v[i].d[0]);g=mix(g,c->v[i].d[1]);}
                for(int i=19;i<30;i++)g=mix(g,c->x[i]);g=mix(g,c->sp);for(int i=8;i<16;i++)g=mix(g,c->v[i].d[0]);
                for(int i=0;i<AR/8;i++)h=mix(h,arena[i]);
                // 改过的页按地址排好再算，两边改的先后可以不一样
                for(int i=1;i<nd;i++)for(int j=i;j&&dirty[j]<dirty[j-1];j--){u8 *t=dirty[j];dirty[j]=dirty[j-1];dirty[j-1]=t;static u8 tmp[CH];memcpy(tmp,copy+(u64)j*CH,CH);memcpy(copy+(u64)j*CH,copy+(u64)(j-1)*CH,CH);memcpy(copy+(u64)(j-1)*CH,tmp,CH);}
                for(int i=0;i<nd;i++){u64 *a=(u64*)dirty[i],*b=(u64*)(copy+(u64)i*CH);for(int j=0;j<CH/8;j++)if(a[j]!=b[j]){h=mix(h,(u64)(a+j));h=mix(h,a[j]);if(only>=0)fprintf(stderr,"改 %s+%#llx = %#llx\n",(u64)a>=BASE1?"sdk":"main",(unsigned long long)((u64)(a+j)&0xfffffffffull),(unsigned long long)a[j]);}}
                if(only>=0){fprintf(stderr,"calls %d hook %#llx\n",calls,(unsigned long long)hh);for(int i=0;i<30;i++)fprintf(stderr,"x%d %#llx\n",i,(unsigned long long)c->x[i]);fprintf(stderr,"sp %#llx\n",(unsigned long long)c->sp);for(int i=0;i<16;i++)fprintf(stderr,"v%d %016llx%016llx\n",i,(unsigned long long)c->v[i].d[1],(unsigned long long)c->v[i].d[0]);for(int i=0;i<AR/8;i++)fprintf(stderr,"arena+%#x %#llx\n",i*8,(unsigned long long)arena[i]);}
            }else if(only>=0)fprintf(stderr,"状态 %d\n",st);
            for(int i=0;i<nd;i++){memcpy(dirty[i],copy+(u64)i*CH,CH);mprotect(dirty[i],CH,PROT_READ);}
            o.status=st;o.hash=h;o.regs=g;fwrite(&o,sizeof o,1,stdout);
        }
    }
    return 0;
}
