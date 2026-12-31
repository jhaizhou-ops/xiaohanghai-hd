// 第一关（乙）：我们真在用的那些函数，走我们真在用的 CALL、VT 宏。两种机器同一份源码。每项把每一遍的结果记成一个数，写到 <输出目录>/<名字>
#include "bare.h"
#include <setjmp.h>
#include <signal.h>
#include "../../main/ui/logbook/bridge.h"
#include "call.h"
#ifndef PORT_CC
#define PORT_CC
#define PORT_DOOR(R) 0
#endif
uint8_t *lbBase;
#define W(off) AT(uint8_t*,WORLD+(off))
#define FLEET(i) (W(0x28)+(i)*0xd8)
#define ITEM(i) (W(0x7778)+(i)*0x50)
#define SHIP(i) (W(0x14240)+(i)*0xa8)
#define TOWN(i) (W(0xf570)+(i)*0x88)
#define MAN(i) (W(0xbfb8)+(i)*0x38)
static u64 seed;static u64 dice(void){u64 z=(seed+=0x9e3779b97f4a7c15ull);z=(z^z>>30)*0xbf58476d1ce4e5b9ull;z=(z^z>>27)*0x94d049bb133111ebull;return z^z>>31;}
static sigjmp_buf out;static volatile int live;
static void onsig(int s,siginfo_t *i,void *u){
#if defined(__arm64__)
    ucontext_t *k=u;if(k->uc_mcontext->__ss.__pc==HOOKP){k->uc_mcontext->__ss.__pc=k->uc_mcontext->__ss.__lr;k->uc_mcontext->__ss.__x[0]=0;return;}   // 没人实现的外部函数：还回 0
#endif
    if(!live){fprintf(stderr,"测试程序自己崩了 %d %p\n",s,i->si_addr);_exit(9);}siglongjmp(out,1);}
#if defined(__arm64__)
void hooktramp(void){} C *cur,hookc;void hooked(C *c){}
#else
static int cmpHost(const void*,const void*);
static int special(C *c,u64 to){if(to==HOOKP){c->x[0]=0;return 1;}if(to==(u64)cmpHost)return 0;siglongjmp(out,1);}   // 真回调放行，别的是随机数当函数指针
static void fatal(const char *s){if(live)siglongjmp(out,1);fprintf(stderr,"%s\n",s);_exit(9);}
#endif
static u64 mix(u64 h,u64 v){h=(h^v)*0x9e3779b97f4a7c15ull;return h^h>>29;}
static u64 str(const char *s){u64 h=1;if(!s)return 0;for(int i=0;i<4000&&s[i];i++)h=mix(h,(u8)s[i]);return h;}
static u64 fl(float f){u32 u;memcpy(&u,&f,4);return u;}static u64 db_(double f){u64 u;memcpy(&u,&f,8);return u;}
static float anyf(void){u64 r=dice();return r&1?(float)(i32)(r>>32)/65536.f:(float)(i32)(r>>32)/3e8f;}
static double anyd(void){u64 r=dice();return r&1?(double)(i64)dice()/1e15:(double)(i32)(r>>32)/3e8;}
typedef struct{void *vt;int kind,who;void *pad;}Owner;typedef struct{int64_t x,y;}Spot;typedef struct{double a,b,c;}Tri;
// 回调：原程序的排序叫我们的比较函数，比较函数里又去叫原程序的函数
static int depth;static u64 sent;
static int cmpHost(const void *a,const void *b){int x=*(const int*)a,y=*(const int*)b;sent=mix(sent,(u64)x<<32|(u32)y);x=CALL(int,0x7f820,unsigned)((unsigned)x%13)*1000+x%997;y=CALL(int,0x7f820,unsigned)((unsigned)y%13)*1000+y%997;return x<y?-1:x>y;}
#if defined(__x86_64__)
#define SP_BACK port_self()->sp=(u64)port_self()->stack+port_self()->stackSize-256;    // 崩了是半路跳出来的，原程序的栈要自己还原
#else
#define SP_BACK
#endif
#define ON(name,n,e) {char p[600];snprintf(p,sizeof p,"%s/%s",v[2],name);FILE *o=fopen(p,"w");for(int k=0;k<(n);k++){seed=(u64)k*7919+__LINE__;u64 r;live=1;if(!sigsetjmp(out,1)){r=(e);}else r=0xdeadull<<48;live=0;SP_BACK;fwrite(&r,8,1,o);}fclose(o);}
static u8 keep[0x24000];static void shake(void){           // 整个世界的字段换一遍，虚表不动
    memcpy(W(0),keep,sizeof keep);
    struct{u8 *b;int n,size;}A[]={{FLEET(0),69,0xd8},{ITEM(0),231,0x50},{SHIP(0),100,0xa8},{TOWN(0),97,0x88},{MAN(0),240,0x38}};
    for(int a=0;a<5;a++)for(int i=0;i<A[a].n;i++){u8 *o=A[a].b+(u64)i*A[a].size;for(int k=8;k<A[a].size;k++){u64 r=dice();o[k]=r&3?(r>>8)%30:r&4?0:r>>8;}if(a==1)o[0x10+0x17]=0;}
}
int main(int n,char **v){
    bare_stubs=1;load(v[1]);lbBase=bin[0].b;int R=n>3?atoi(v[3]):4000;
#if defined(__x86_64__)
    port_special=special;port_fatal=fatal;
#endif
    stack_t ss={.ss_sp=malloc(1<<16),.ss_size=1<<16};sigaltstack(&ss,0);struct sigaction sa={.sa_sigaction=onsig,.sa_flags=SA_SIGINFO|SA_ONSTACK|SA_NODEFER};int S[]={SIGSEGV,SIGBUS,SIGILL,SIGTRAP,SIGFPE};for(int i=0;i<5;i++)sigaction(S[i],&sa,0);
    static const u32 INIT[]={0x9510,0xba10,0xd6e0,0xe340,0x3c7f0,0x722f0,0x749c0,0x92ac0,0xbbd20,0x10e900,0x171ef0,0x1780e0,0x1a8050,0x207610,0x28ca60,0x29ae30,0x2a3cc0};int okd=0;
    for(int i=0;i<17;i++){live=1;if(!sigsetjmp(out,1)){CALL(void,INIT[i],void)();okd++;}live=0;SP_BACK;}
    if(getenv("SAY"))fprintf(stderr,"构造函数办成 %d/17，船的虚表 %d\n",okd,*(void**)SHIP(0)!=0);
    memcpy(keep,W(0),sizeof keep);
    // ---------- 规则：人、船、物、队、城 ----------
    #define EACH if(!(k&63))shake();
    ON("主角号_e7350",R/8,({EACH;(u64)CALL(int,0xe7350,void)();}))
    ON("物归谁_7ffe0_返回结构体",R,({EACH;Owner w=CALL(Owner,0x7ffe0,void*)(ITEM(dice()%231));mix(mix((u64)w.vt-(u64)lbBase,w.kind),w.who);}))
    ON("我方舰队_5e5a0",R/8,({EACH;(u64)CALL(int,0x5e5a0,void)();}))
    ON("舱位岗位_11c60",R,(u64)CALL(unsigned,0x11c60,unsigned)(dice()%40))
    ON("岗位表_11ca0",R,({u8 *q=CALL(uint8_t*,0x11ca0,unsigned)(dice()%24);q?mix(q[0x10],*(u16*)(q+0x12)):0;}))
    ON("健康叫法_e5cd0",R,({EACH;str(CALL(const char*,0xe5cd0,void*)(MAN(dice()%240)));}))
    ON("心情叫法_e5fb0",R,({EACH;str(CALL(const char*,0xe5fb0,void*)(MAN(dice()%240)));}))
    ON("等级之和_e4bf0",R,({EACH;(u64)CALL(int,0xe4bf0,void*)(MAN(dice()%240));}))
    ON("能力_e6630",R*4,({EACH;int a=dice()%240,b=dice()%10;(u64)CALL(int,0xe6630,void*,int)(MAN(a),b);}))
    ON("裸能力_e6250",R*4,({EACH;int a=dice()%240,b=dice()%10;(u64)CALL(int,0xe6250,void*,int,int)(MAN(a),b,1);}))
    ON("岗位门槛_e64c0",R*4,({EACH;int a=dice()%240,b=dice()%10,j=dice()%21;(u64)CALL(int,0xe64c0,void*,int,int)(MAN(a),b,j);}))
    ON("船舱格数_12da70",R*4,({EACH;int a=dice()%100,b=dice()%11;(u64)CALL(int,0x12da70,void*,int)(SHIP(a),b);}))
    ON("必要水手_12e880",R,({EACH;(u64)CALL(int,0x12e880,void*)(SHIP(dice()%100));}))
    ON("最多水手_12e960",R,({EACH;(u64)CALL(int,0x12e960,void*)(SHIP(dice()%100));}))
    ON("耐久上限_12d750",R,({EACH;(u64)CALL(int,0x12d750,void*)(SHIP(dice()%100));}))
    ON("帆力甲_12e050",R,({EACH;u8 *s=SHIP(dice()%100);mix(CALL(int,0x12e050,void*)(s),CALL(int,0x12e1a0,void*)(s));}))
    ON("帆力乙_12e330",R,({EACH;u8 *s=SHIP(dice()%100);mix(CALL(int,0x12e330,void*)(s),CALL(int,0x12e480,void*)(s));}))
    ON("炮门数_12df80",R,({EACH;(u64)CALL(int,0x12df80,void*)(SHIP(dice()%100));}))
    ON("船首像_7f820",R/8,(u64)CALL(int,0x7f820,unsigned)(dice()%16))
    ON("星座_17b520",R/8,({const char*const*q=CALL(const char*const*,0x17b520,unsigned)(dice()%14);q?str(q[0]):0;}))
    ON("换日历_1781c0",R*4,({int64_t d[8]={0};CALL(void,0x1781c0,void*,uint64_t)(d,dice()%2000000);u64 h=1;for(int i=0;i<8;i++)h=mix(h,d[i]);h;}))
    ON("船队的船_4d7a0",R,({EACH;int s[128]={0};int m=CALL(int,0x4d7a0,void*,int*,int,int)(FLEET(dice()%69),s,0,1);u64 h=m;for(int i=0;i<m&&i<100;i++)h=mix(h,s[i]);h;}))
    ON("船队在哪_503d0",R,({EACH;(u64)CALL(uint8_t,0x503d0,void*)(FLEET(dice()%69));}))
    ON("两处多远_8be70",R*4,({int64_t a[2]={(i64)(dice()%50000),(i64)(dice()%20000)},b[2]={(i64)(dice()%50000),(i64)(dice()%20000)};(u64)CALL(int,0x8be70,void*,void*,void*)(a,b,0);}))
    ON("船型_虚表",R,({EACH;u8 *o=SHIP(dice()%100);mix(VT(int,o,4,void*)(o),VT(int,o,18,void*)(o));}))
    ON("城在哪_虚表_返回两个数",R,({EACH;u8 *o=TOWN(dice()%97);Spot s=VT(Spot,o,8,void*)(o);mix(s.x,s.y);}))
    ON("帆改装_12d6c0",R,({EACH;(u64)CALL(uint8_t*,0x12d6c0,void*)(SHIP(dice()%100))-(u64)lbBase;}))
    // ---------- 浮点，原程序用的那一份数学库 ----------
    #define F1(nm) {float(*f)(float)=(void*)symbol(nm);ON("数学_" nm,R*8,fl(f(anyf())))}
    #define D1(nm) {double(*f)(double)=(void*)symbol(nm);ON("数学_" nm,R*8,db_(f(anyd())))}
    F1("sinf")F1("cosf")F1("sqrtf")F1("expf")F1("exp2f")F1("logf")F1("log10f")D1("sin")D1("cos")D1("sqrt")D1("exp")D1("log")
    {float(*f)(float,float)=(void*)symbol("atan2f");ON("数学_atan2f",R*8,({float a=anyf(),b=anyf();fl(f(a,b));}))}
    {float(*f)(float,float)=(void*)symbol("powf");ON("数学_powf",R*8,({float a=anyf(),b=anyf()/1000;fl(f(a<0?-a:a,b));}))}
    {double(*f)(double,double)=(void*)symbol("pow");ON("数学_pow",R*8,({double a=anyd(),b=anyd()/1e5;db_(f(a<0?-a:a,b));}))}
    // ---------- 回调、九个参数、浮点夹整数 ----------
    {void(*qs)(void*,size_t,size_t,int(*)(const void*,const void*))=(void*)symbol("qsort");ON("排序_我们给比较函数",R/8,({int a[40];for(int i=0;i<40;i++)a[i]=dice()%100000;sent=1;qs(a,40,4,cmpHost);u64 h=sent;for(int i=0;i<40;i++)h=mix(h,a[i]);h;}))}
    {int(PORT_CC *sn)(char*,size_t,const char*,int,const char*,double,int64_t,unsigned,double,int)=(void*)(symbol("snprintf")+PORT_DOOR(int));ON("写字_snprintf_十个参数",R*2,({char b[300];int a=(int)dice();double d=anyd(),e=anyf();int64_t q=dice();unsigned x=(unsigned)dice();int m=sn(b,sizeof b,"%d|%s|%.6f|%lld|%x|%e|%c",a,"lisbon",d,q,x,e,65+(int)(dice()%26));mix(str(b),m);}))}
    {double(*sd)(const char*,char**)=(void*)symbol("strtod");ON("读数_strtod",R*2,({char b[80];snprintf(b,sizeof b,"%.*g",(int)(dice()%17)+1,anyd());db_(sd(b,0));}))}
    printf("%d\n",R);return 0;
}
