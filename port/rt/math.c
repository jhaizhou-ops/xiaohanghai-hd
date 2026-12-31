// 译文里写不进一行的算术：加密、校验、开方倒数估值、半精度。都照 ARM 手册，由 check/ops.py 和真硬件对拍。
#include "port.h"
// ---------- AES ----------
static u8 sb[256],is[256];
static u8 xt(u8 a){return (u8)(a<<1^(a>>7)*0x1b);}
static u8 gm(u8 a,u8 b){u8 r=0;for(;b;b>>=1,a=xt(a))if(b&1)r^=a;return r;}
__attribute__((constructor)) static void aes_tab(void){
    u8 p=1,q=1;do{p=(u8)(p^p<<1^(p>>7)*0x1b);q^=q<<1;q^=q<<2;q^=q<<4;if(q&0x80)q^=9;u8 x=(u8)(q^(q<<1|q>>7)^(q<<2|q>>6)^(q<<3|q>>5)^(q<<4|q>>4)^0x63);sb[p]=x;is[x]=p;}while(p!=1);sb[0]=0x63;is[0x63]=0;
}
V port_aes(V a,V k,int dec){V r;for(int i=0;i<16;i++)a.b[i]^=k.b[i];for(int i=0;i<16;i++)r.b[i]=dec?is[a.b[(i+16-4*(i&3))&15]]:sb[a.b[(i+4*(i&3))&15]];return r;}
V port_mc(V a,int inv){
    V r;static const u8 F[4]={2,3,1,1},I[4]={14,11,13,9};const u8 *m=inv?I:F;
    for(int c=0;c<4;c++)for(int i=0;i<4;i++){u8 t=0;for(int j=0;j<4;j++)t^=gm(a.b[4*c+j],m[(j-i)&3]);r.b[4*c+i]=t;}return r;
}
// ---------- SHA ----------
static u32 S0(u32 x){return ror32(x,2)^ror32(x,13)^ror32(x,22);}
static u32 S1(u32 x){return ror32(x,6)^ror32(x,11)^ror32(x,25);}
static u32 g0(u32 x){return ror32(x,7)^ror32(x,18)^x>>3;}
static u32 g1(u32 x){return ror32(x,17)^ror32(x,19)^x>>10;}
V port_sha256h(V d,V n,V m,int two){
    V x=two?n:d,y=two?d:n;
    for(int e=0;e<4;e++){
        u32 ch=(y.s[0]&(y.s[1]^y.s[2]))^y.s[2],mj=(x.s[0]&x.s[1])|((x.s[0]|x.s[1])&x.s[2]),t=y.s[3]+S1(y.s[0])+ch+m.s[e];
        x.s[3]+=t;y.s[3]=t+S0(x.s[0])+mj;
        u32 a=y.s[3];y.s[3]=y.s[2];y.s[2]=y.s[1];y.s[1]=y.s[0];y.s[0]=x.s[3];x.s[3]=x.s[2];x.s[2]=x.s[1];x.s[1]=x.s[0];x.s[0]=a;
    }
    return two?y:x;
}
V port_sha256su0(V d,V n){V r;for(int e=0;e<4;e++)r.s[e]=g0(e<3?d.s[e+1]:n.s[0])+d.s[e];return r;}
V port_sha256su1(V d,V n,V m){
    V r;u32 t[4]={n.s[1],n.s[2],n.s[3],m.s[0]};
    for(int e=0;e<2;e++)r.s[e]=g1(m.s[e+2])+d.s[e]+t[e];for(int e=2;e<4;e++)r.s[e]=g1(r.s[e-2])+d.s[e]+t[e];return r;
}
V port_sha1(V x,u32 y,V w,int kind){
    for(int e=0;e<4;e++){
        u32 b=x.s[1],c=x.s[2],d=x.s[3],t=kind==0?((c^d)&b)^d:kind==1?b^c^d:(b&c)|((b|c)&d);y+=ror32(x.s[0],27)+t+w.s[e];x.s[1]=ror32(b,2);
        u32 k=y;y=x.s[3];x.s[3]=x.s[2];x.s[2]=x.s[1];x.s[1]=x.s[0];x.s[0]=k;
    }
    return x;
}
V port_sha1su0(V d,V n,V m){V r;r.d[0]=d.d[1];r.d[1]=n.d[0];for(int i=0;i<2;i++)r.d[i]^=d.d[i]^m.d[i];return r;}
V port_sha1su1(V d,V n){
    V t;for(int i=0;i<4;i++)t.s[i]=d.s[i]^(i<3?n.s[i+1]:0);V r;for(int i=0;i<4;i++)r.s[i]=ror32(t.s[i],31);r.s[3]^=ror32(t.s[0],30);return r;
}
V port_pmull(u64 a,u64 b){u128 r=0;for(int i=0;i<64;i++)if(b>>i&1)r^=(u128)a<<i;V v;v.d[0]=(u64)r;v.d[1]=(u64)(r>>64);return v;}
V port_pmull8(u64 a,u64 b){V v;for(int k=0;k<8;k++){u32 x=a>>8*k&255,y=b>>8*k&255,r=0;for(int i=0;i<8;i++)if(y>>i&1)r^=x<<i;v.h[k]=(u16)r;}return v;}
// ---------- 开方倒数的估值：手册里的 8 位表 ----------
static int est(int a){                                     // a 是 128–511 的定点数
    if(a<256)a=a*2+1;else a=(a>>1<<1)+1,a*=2;
    int b=512;while((i64)a*(b+1)*(b+1)<1ll<<28)b++;return (b+1)/2;
}
double port_rsqrted(double x){
    u64 a=bd(x);if(nan64(a))return nand2(a,a);if(!(a<<1))return db((a&1ull<<63)|0x7ff0000000000000ull);if(a>>63)return db(0x7ff8000000000000ull);if(a==0x7ff0000000000000ull)return 0;
    int e=(int)(a>>52);u64 f=a&0xfffffffffffffull;if(!e){while(!(f>>51&1)){f<<=1;e--;}f=f<<1&0xfffffffffffffull;}
    int s=(e&1)?128|(int)(f>>45):256|(int)(f>>44);return db((u64)((3068-e)/2)<<52|(u64)(est(s)&255)<<44);
}
float port_rsqrtef(float x){
    u32 a=bf(x);if(nan32(a))return nanf2(a,a);if(!(a<<1))return fb((a&1u<<31)|0x7f800000);if(a>>31)return fb(0x7fc00000);if(a==0x7f800000)return 0;
    int e=(int)(a>>23);u64 f=(u64)(a&0x7fffff)<<29;if(!e){while(!(f>>51&1)){f<<=1;e--;}f=f<<1&0xfffffffffffffull;}
    int s=(e&1)?128|(int)(f>>45):256|(int)(f>>44);return fb((u32)((380-e)/2)<<23|(u32)(est(s)&255)<<15);
}
double rspd(double a,double b){                            // (3-ab)/2 一次舍入
    u64 p=bd(a)&~(1ull<<63),q=bd(b)&~(1ull<<63);if((p==0x7ff0000000000000ull&&!q)||(q==0x7ff0000000000000ull&&!p))return 1.5;
    a=negd(a);double r=__builtin_fma(a,b,3.0);if(r!=r)return nand2(bd(a),bd(b));if((bd(a)<<1)<(bd(b)<<1)){double t=a;a=b;b=t;}return bd(a)<<1>=0x3ffull<<53?__builtin_fma(a*.5,b,1.5):r/2;
}
// ---------- 半精度 ----------
u16 port_f2h(float x){
    u32 a=bf(x),s=a>>16&0x8000;int e=(int)(a>>23&255);u32 m=a&0x7fffff;if(e==255)return (u16)(m?s|0x7e00|m>>13:s|0x7c00);
    int k=e-112;u32 f=m|(e?0x800000:0),sh=13;if(k<=0){if(k<-11)return (u16)s;sh=(u32)(14-k);k=0;}
    u32 r=f>>sh,rem=f&((1u<<sh)-1),half=1u<<(sh-1);if(k)r&=0x3ff;u32 h=(u32)k<<10|r;if(rem>half||(rem==half&&(h&1)))h++;return (u16)(h>=0x7c00?s|0x7c00:s|h);
}
float port_h2f(u16 a){
    u32 s=(u32)(a&0x8000)<<16;int e=a>>10&31;u32 m=a&0x3ff;if(e==31)return fb(m?s|0x7fc00000|m<<13:s|0x7f800000);if(!e){float r=(float)m*0x1p-24f;return s?negf(r):r;}return fb(s|(u32)(e+112)<<23|m<<13);
}
