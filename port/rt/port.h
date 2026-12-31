// 译文和运行时共用：一条线程的寄存器、读写内存、和 ARM 结果一字不差的算术。
// 译文（gen/c/*.c，由 xlate/xlate.py 生成）每个原函数是一个 void f(C*)。
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#if defined(_WIN32)                                        // Windows 自带的 longjmp 要照异常表一层层退，译文没有那张表：用自己的一对（entry.S）
typedef unsigned long long PortJmp[30];
#ifdef __cplusplus
extern "C"
#endif
int port_set(void *j) __attribute__((returns_twice));
#ifdef __cplusplus
extern "C"
#endif
__attribute__((noreturn)) void port_jump(void *j,int v);
#define PORT_SETJMP(j) port_set(j)
#define PORT_JUMP(j) port_jump(j,1)
#define SYSV __attribute__((sysv_abi))
#else
#include <setjmp.h>
typedef jmp_buf PortJmp;
#define PORT_SETJMP(j) _setjmp(j)
#define PORT_JUMP(j) _longjmp(j,1)
#define SYSV
#endif
#if defined(__x86_64__)
#include <immintrin.h>
#endif
#ifdef __cplusplus
extern "C" {
#endif
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;
typedef int8_t i8;typedef int16_t i16;typedef int32_t i32;typedef int64_t i64;
typedef unsigned __int128 u128;typedef __int128 i128;
typedef union{u8 b[16];u16 h[8];u32 s[4];u64 d[2];i8 B[16];i16 H[8];i32 S[4];i64 D[2];float f[4];double g[2];}V;
typedef struct C{                                          // 前面这些的位置汇编里写死了（entry.S），别挪
    u64 x[31],sp;V v[32];                                  // 0、248、256
    u64 lr_host;                                           // 768 宿主函数问“谁调的我”
    u32 nzcv,fpcr,fpsr,pad;
    u64 exAddr,exVal[2];                                   // 独占读记下的地址和旧值
    u64 to;                                                // 尾调用去哪
    void *user;u8 *stack;u64 stackSize;int depth;
}C;
typedef void (*Fn)(C*);
#ifdef BREAK
#define UNLIKELY(x) ((void)(x),0)
#else
#define UNLIKELY(x) __builtin_expect(!!(x),0)
#endif
#define INL static inline __attribute__((always_inline,unused))
#define COLD __attribute__((noinline,cold,unused))
#define TAIL __attribute__((musttail)) return

// ---------- 运行时给译文的 ----------
extern u64 port_base[16];                                  // 各模块装在哪
void port_icall(C *c,u64 to);                              // 照地址调：原程序的走表，其余当宿主函数
void port_jcall(C *c);                                     // 同上，尾调用用，去哪在 c->to
_Noreturn void port_trap(C *c,int mod,u32 at,const char *why);
void port_gate(C *c,u64 to);                               // 系统调用等，改写器留下的关口
u64 port_tsd(void);                                        // 线程槽数组的起点，替 tpidrro_el0
u64 port_ticks(void);                                      // cntpct
void port_pause(void);
void port_fpcr(C *c,u32 v);
u32 port_fpsr(C *c);void port_fpsr_put(C *c,u32 v);        // 浮点异常标志：和 x86 的 mxcsr 换算
PortJmp *port_setjmp(C *c);                                // 原程序的 setjmp：给这个 jmp_buf 配一个宿主的
_Noreturn void port_longjmp(C *c,u64 jb);
#ifdef RETCHK                                              // 查错用：每次调用回来，看原程序是不是真从那里回来的
_Noreturn void port_badret(C *c,u64 want);
#define RET_(a) if(UNLIKELY(c->x[30]!=B+(a)))port_badret(c,B+(a));
#else
#define RET_(a)
#endif

// ---------- 内存 ----------
// 栈上的当普通变量；别处的可能有别的线程在看，每次都真读真写
#define MEMT(T,n) typedef T __attribute__((aligned(1),may_alias)) n
MEMT(u8,m8);MEMT(u16,m16);MEMT(u32,m32);MEMT(u64,m64);MEMT(V,m128v);
#define LD8(a) (*(volatile m8*)(a))
#define LD16(a) (*(volatile m16*)(a))
#define LD32(a) (*(volatile m32*)(a))
#define LD64(a) (*(volatile m64*)(a))
#define SL8(a) (*(m8*)(a))
#define SL16(a) (*(m16*)(a))
#define SL32(a) (*(m32*)(a))
#define SL64(a) (*(m64*)(a))
INL V LD128(u64 a){V r;memcpy(&r,(void*)a,16);return r;}
INL void ST128(u64 a,V v){memcpy((void*)a,&v,16);}
#define ALD(T,a) __atomic_load_n((T*)(a),__ATOMIC_SEQ_CST)
#define AST(T,a,v) __atomic_store_n((T*)(a),(T)(v),__ATOMIC_SEQ_CST)
INL u32 port_stx8(C *c,u64 a,u64 v){u8 o=(u8)c->exVal[0];if(c->exAddr!=a)return 1;c->exAddr=~0ull;return !__atomic_compare_exchange_n((u8*)a,&o,(u8)v,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);}
INL u32 port_stx16(C *c,u64 a,u64 v){u16 o=(u16)c->exVal[0];if(c->exAddr!=a)return 1;c->exAddr=~0ull;return !__atomic_compare_exchange_n((u16*)a,&o,(u16)v,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);}
INL u32 port_stx32(C *c,u64 a,u64 v){u32 o=(u32)c->exVal[0];if(c->exAddr!=a)return 1;c->exAddr=~0ull;return !__atomic_compare_exchange_n((u32*)a,&o,(u32)v,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);}
INL u32 port_stx64(C *c,u64 a,u64 v){u64 o=c->exVal[0];if(c->exAddr!=a)return 1;c->exAddr=~0ull;return !__atomic_compare_exchange_n((u64*)a,&o,v,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);}
#define LDX(T,a) ({u64 a_=(a);T v_=ALD(T,a_);c->exAddr=a_;c->exVal[0]=v_;v_;})

// ---------- 整数 ----------
INL u32 ror32(u32 v,u32 n){n&=31;return n?v>>n|v<<(32-n):v;}
INL u64 ror64(u64 v,u32 n){n&=63;return n?v>>n|v<<(64-n):v;}
INL u32 udiv32(u32 a,u32 b){return b?a/b:0;}
INL u64 udiv64(u64 a,u64 b){return b?a/b:0;}
INL u32 sdiv32(i32 a,i32 b){return !b?0:b==-1?0u-(u32)a:(u32)(a/b);}          // x86 上最小数除以 -1 会报错，ARM 得原数
INL u64 sdiv64(i64 a,i64 b){return !b?0:b==-1?0ull-(u64)a:(u64)(a/b);}
INL u64 umulh(u64 a,u64 b){return (u64)((u128)a*b>>64);}
INL u64 smulh(i64 a,i64 b){return (u64)((i128)a*b>>64);}
INL u32 clz32(u32 a){return a?(u32)__builtin_clz(a):32;}
INL u64 clz64(u64 a){return a?(u64)__builtin_clzll(a):64;}
INL u32 rbit32(u32 a){return __builtin_bitreverse32(a);}
INL u64 rbit64(u64 a){return __builtin_bitreverse64(a);}
INL u32 bs32(u32 a){return __builtin_bswap32(a);}
INL u64 bs64(u64 a){return __builtin_bswap64(a);}
INL u32 rev16_32(u32 a){return (a&0xff00ff00u)>>8|(a&0x00ff00ffu)<<8;}
INL u64 rev16_64(u64 a){return (a&0xff00ff00ff00ff00ull)>>8|(a&0x00ff00ff00ff00ffull)<<8;}
INL u64 rev32_64(u64 a){a=bs64(a);return a>>32|a<<32;}
INL u32 crc_(u32 c,u64 v,int n,u32 poly){for(int i=0;i<n;i++){c^=(u8)(v>>8*i);for(int k=0;k<8;k++)c=c>>1^(poly&-(c&1));}return c;}

// ---------- 浮点：结果不是数时，两家硬件给的那个“不是数”不一样，照 ARM 的来 ----------
INL u32 bf(float a){u32 r;memcpy(&r,&a,4);return r;}
INL u64 bd(double a){u64 r;memcpy(&r,&a,8);return r;}
INL float fb(u32 a){float r;memcpy(&r,&a,4);return r;}
INL double db(u64 a){double r;memcpy(&r,&a,8);return r;}
INL bool nan32(u32 a){return (a&0x7fffffff)>0x7f800000;}
INL bool nan64(u64 a){return (a&0x7fffffffffffffffull)>0x7ff0000000000000ull;}
#define Q32 0x400000u
#define Q64 0x8000000000000ull
static COLD float nanf2(u32 a,u32 b){
    if(nan32(a)&&!(a&Q32))return fb(a|Q32);if(nan32(b)&&!(b&Q32))return fb(b|Q32);
    if(nan32(a))return fb(a);if(nan32(b))return fb(b);return fb(0x7fc00000);
}
static COLD double nand2(u64 a,u64 b){
    if(nan64(a)&&!(a&Q64))return db(a|Q64);if(nan64(b)&&!(b&Q64))return db(b|Q64);
    if(nan64(a))return db(a);if(nan64(b))return db(b);return db(0x7ff8000000000000ull);
}
static COLD float nanf3(u32 n,u32 a,u32 b){                // 三个数的：先看加数
    u32 k[3]={n,a,b};for(int i=0;i<3;i++)if(nan32(k[i])&&!(k[i]&Q32))return fb(k[i]|Q32);
    if((a&0x7fffffff)==0x7f800000&&!(b&0x7fffffff))return fb(0x7fc00000);if((b&0x7fffffff)==0x7f800000&&!(a&0x7fffffff))return fb(0x7fc00000);   // 无穷乘零
    for(int i=0;i<3;i++)if(nan32(k[i]))return fb(k[i]);return fb(0x7fc00000);
}
static COLD double nand3(u64 n,u64 a,u64 b){
    u64 k[3]={n,a,b},M=0x7fffffffffffffffull,I=0x7ff0000000000000ull;for(int i=0;i<3;i++)if(nan64(k[i])&&!(k[i]&Q64))return db(k[i]|Q64);
    if((a&M)==I&&!(b&M))return db(0x7ff8000000000000ull);if((b&M)==I&&!(a&M))return db(0x7ff8000000000000ull);
    for(int i=0;i<3;i++)if(nan64(k[i]))return db(k[i]);return db(0x7ff8000000000000ull);
}
#define FOP(n,e) INL float n##f(float a,float b){float r=e;return UNLIKELY(r!=r)?nanf2(bf(a),bf(b)):r;}INL double n##d(double a,double b){double r=e;return UNLIKELY(r!=r)?nand2(bd(a),bd(b)):r;}
FOP(add,a+b)FOP(sub,a-b)FOP(mul,a*b)FOP(div,a/b)
INL float negf(float a){return fb(bf(a)^0x80000000u);}INL double negd(double a){return db(bd(a)^1ull<<63);}
INL float absf(float a){return fb(bf(a)&0x7fffffffu);}INL double absd(double a){return db(bd(a)&~(1ull<<63));}
INL float nmulf(float a,float b){return negf(mulf(a,b));}INL double nmuld(double a,double b){return negd(muld(a,b));}
INL float sqrf(float a){float r=__builtin_sqrtf(a);return UNLIKELY(r!=r)?nanf2(bf(a),bf(a)):r;}
INL double sqrd(double a){double r=__builtin_sqrt(a);return UNLIKELY(r!=r)?nand2(bd(a),bd(a)):r;}
INL float maf(float n,float a,float b){float r=__builtin_fmaf(a,b,n);return UNLIKELY(r!=r)?nanf3(bf(n),bf(a),bf(b)):r;}       // n+a*b，一次舍入
INL double mad(double n,double a,double b){double r=__builtin_fma(a,b,n);return UNLIKELY(r!=r)?nand3(bd(n),bd(a),bd(b)):r;}
INL float maxf(float a,float b){if(UNLIKELY(a!=a||b!=b))return nanf2(bf(a),bf(b));return a>b?a:b>a?b:fb(bf(a)&bf(b));}         // 正零大于负零
INL double maxd(double a,double b){if(UNLIKELY(a!=a||b!=b))return nand2(bd(a),bd(b));return a>b?a:b>a?b:db(bd(a)&bd(b));}
INL float minf(float a,float b){if(UNLIKELY(a!=a||b!=b))return nanf2(bf(a),bf(b));return a<b?a:b<a?b:fb(bf(a)|bf(b));}
INL double mind(double a,double b){if(UNLIKELY(a!=a||b!=b))return nand2(bd(a),bd(b));return a<b?a:b<a?b:db(bd(a)|bd(b));}
#define QN32(x) (nan32(x)&&((x)&Q32))
#define QN64(x) (nan64(x)&&((x)&Q64))
INL float maxnmf(float a,float b){u32 p=bf(a),q=bf(b);if(QN32(p)&&!nan32(q))return b;if(QN32(q)&&!nan32(p))return a;return maxf(a,b);}
INL double maxnmd(double a,double b){u64 p=bd(a),q=bd(b);if(QN64(p)&&!nan64(q))return b;if(QN64(q)&&!nan64(p))return a;return maxd(a,b);}
INL float minnmf(float a,float b){u32 p=bf(a),q=bf(b);if(QN32(p)&&!nan32(q))return b;if(QN32(q)&&!nan32(p))return a;return minf(a,b);}
INL double minnmd(double a,double b){u64 p=bd(a),q=bd(b);if(QN64(p)&&!nan64(q))return b;if(QN64(q)&&!nan64(p))return a;return mind(a,b);}
INL float abdf(float a,float b){return absf(subf(a,b));}INL double abdd(double a,double b){return absd(subd(a,b));}
INL float rspf(float a,float b){u32 p=bf(a)&0x7fffffff,q=bf(b)&0x7fffffff;if((p==0x7f800000&&!q)||(q==0x7f800000&&!p))return 1.5f;a=negf(a);float r=__builtin_fmaf(a,b,3.0f);if(UNLIKELY(r!=r))return nanf2(bf(a),bf(b));if((bf(a)&0x7fffffff)<(bf(b)&0x7fffffff)){float t=a;a=b;b=t;}return (bf(a)&0x7fffffff)>=0x3f800000?__builtin_fmaf(a*.5f,b,1.5f):r/2;}      // (3-a*b)/2 只许舍入一次：先把大的那个折半，它不小于 1，折半不丢位、也不会提前溢出
double port_rsqrted(double a);float port_rsqrtef(float a);double rspd(double a,double b);
#define FI(n,T,F,lo,hi,min,max) INL T n(F a){return a!=a?0:a>=hi?max:a<lo?min:(T)a;}    // 转整数：超出就贴边，不是数得零
FI(f2i32f,i32,float,-2147483648.0f,2147483648.0f,INT32_MIN,INT32_MAX)
FI(f2i32d,i32,double,-2147483648.0,2147483648.0,INT32_MIN,INT32_MAX)
FI(f2i64f,i64,float,-9223372036854775808.0f,9223372036854775808.0f,INT64_MIN,INT64_MAX)
FI(f2i64d,i64,double,-9223372036854775808.0,9223372036854775808.0,INT64_MIN,INT64_MAX)
INL u32 f2u32f(float a){return !(a>0)?0:a>=4294967296.0f?UINT32_MAX:(u32)a;}
INL u32 f2u32d(double a){return !(a>0)?0:a>=4294967296.0?UINT32_MAX:(u32)a;}
INL u64 f2u64f(float a){return !(a>0)?0:a>=18446744073709551616.0f?UINT64_MAX:(u64)a;}
INL u64 f2u64d(double a){return !(a>0)?0:a>=18446744073709551616.0?UINT64_MAX:(u64)a;}
// 取整。p 朝上 m 朝下 z 朝零 n 就近取偶 a 就近远离零；x、i 照当前舍入方式（原程序只用就近取偶）
#define RQ(n,e) INL float n##f(float a){if(UNLIKELY(a!=a))return nanf2(bf(a),bf(a));return __builtin_##e##f(a);}INL double n##d(double a){if(UNLIKELY(a!=a))return nand2(bd(a),bd(a));return __builtin_##e(a);}
RQ(rp,ceil)RQ(rm,floor)RQ(rz,trunc)RQ(rn,roundeven)RQ(ra,round)
#define rxf rnf
#define rxd rnd
#define rif rnf
#define rid rnd
INL double cvtsd(float a){return UNLIKELY(a!=a)?db((u64)(bf(a)>>31)<<63|0x7ff8000000000000ull|(u64)(bf(a)&0x3fffff)<<29):(double)a;}
INL float cvtds(double a){return UNLIKELY(a!=a)?fb((u32)(bd(a)>>63)<<31|0x7fc00000u|(u32)(bd(a)>>29&0x3fffff)):(float)a;}
u16 port_f2h(float a);float port_h2f(u16 a);

// ---------- 条件 ----------
#define SUBFL(T,S,a,b) ({T a_=(a),b_=(b),r_=(T)(a_-b_);N=(S)r_<0;Z=r_==0;CF=a_>=b_;VF=(S)((a_^b_)&(a_^r_))<0;r_;})
#define ADDFL(T,S,a,b) ({T a_=(a),b_=(b),r_=(T)(a_+b_);N=(S)r_<0;Z=r_==0;CF=r_<a_;VF=(S)(~(a_^b_)&(a_^r_))<0;r_;})
#define ADCFL(T,S,W,a,b,k) ({T a_=(a),b_=(b);W w_=(W)a_+b_+(k);T r_=(T)w_;N=(S)r_<0;Z=r_==0;CF=(u8)(w_>>(8*sizeof(T)))&1;VF=(S)(~(a_^b_)&(a_^r_))<0;r_;})
#define LOGFL(T,S,e) ({T r_=(e);N=(S)r_<0;Z=r_==0;CF=0;VF=0;r_;})
#define FCMPFL(a,b) do{__typeof__(a) a_=(a),b_=(b);bool u_=a_!=a_||b_!=b_;N=a_<b_;Z=a_==b_;CF=!(a_<b_);VF=u_;}while(0)
#define IMMFL(k) do{N=(k)>>3&1;Z=(k)>>2&1;CF=(k)>>1&1;VF=(k)&1;}while(0)

// ---------- 向量里不好一行写完的 ----------
#define VZ ((V){.d={0,0}})
V port_aes(V a,V k,int dec);V port_mc(V a,int inv);
V port_sha256h(V d,V n,V m,int two);V port_sha256su0(V d,V n);V port_sha256su1(V d,V n,V m);
V port_sha1(V d,u32 n,V m,int kind);V port_sha1su0(V d,V n,V m);V port_sha1su1(V d,V n);
V port_pmull(u64 a,u64 b);V port_pmull8(u64 a,u64 b);
INL i64 sat(i128 v,int bits){i64 hi=(i64)(((u64)1<<(bits-1))-1),lo=-hi-1;return v>hi?hi:v<lo?lo:(i64)v;}
INL u64 usat(i128 v,int bits){u64 hi=bits==64?~0ull:((u64)1<<bits)-1;return v<0?0:v>(i128)hi?hi:(u64)v;}
INL u64 sshl_(i64 v,i8 n,int bits){return n>=bits?0:n>=0?(u64)v<<n:n<=-bits?(u64)(v>>63):(u64)(v>>-n);}
INL u64 ushl_(u64 v,i8 n,int bits){return n>=bits||n<=-bits?0:n>=0?v<<n:v>>-n;}
#ifdef __cplusplus
}
#endif
