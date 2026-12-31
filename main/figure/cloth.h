// 一块旧帆布：盖在东西上，看得出里面的轮廓，再被扯走。得到船首像、珍贵物品那一幕用（gain.inc）。
// 东西按一米见方算（底在 y=0，高一格），先化成一张「离表面多远」的格子，布上每个点碰到就被推出来。
#pragma once
#include <math.h>
#include <simd/simd.h>
#include <stdlib.h>
#include <string.h>
enum { CLOTH=64, CLOTH_AT=CLOTH*CLOTH, SOLID=72 };                       // 布一边多少个点；格子一边多少格
#define CLOTH_WIDE 2.35f                                                  // 布多大
#define SOLID_CELL (2.f/SOLID)                                            // 格子盖住 x、z 各 −1…1，y −0.5…1.5
#define CLOTH_THICK .028f
typedef struct { simd_float3 p[CLOTH_AT],o[CLOTH_AT],n[CLOTH_AT]; float far_[SOLID*SOLID*SOLID]; float held; } Cloth;      // o：上一步在哪；far_：离表面多远，里面是负的
static inline int solidAt(int x,int y,int z){return (z*SOLID+y)*SOLID+x;}
static inline simd_float3 solidCell(simd_float3 p){return (p+simd_make_float3(1,.5f,1))/SOLID_CELL-.5f;}
static void solid_mark(uint8_t *in,simd_float3 p){simd_float3 c=solidCell(p)+.5f;int x=c.x,y=c.y,z=c.z;if(x>0&&y>0&&z>0&&x<SOLID-1&&y<SOLID-1&&z<SOLID-1)in[solidAt(x,y,z)]=1;}
// in：表面经过的格子标 1。外面从角上灌进来，灌不到的就是里面
static void solid_done(Cloth *c,uint8_t *in){
    const int N=SOLID,all=N*N*N;int *q=malloc(all*sizeof *q),h=0,t=0;static const int step[6]={1,-1,SOLID,-SOLID,SOLID*SOLID,-SOLID*SOLID};
    q[t++]=0;in[0]=2;while(h<t){int a=q[h++],x=a%N,y=a/N%N,z=a/N/N;const int ok[6]={x<N-1,x>0,y<N-1,y>0,z<N-1,z>0};for(int k=0;k<6;k++)if(ok[k]&&!in[a+step[k]]){in[a+step[k]]=2;q[t++]=a+step[k];}}free(q);
    // 离最近的实格多远：记着是哪一格，来回各扫两遍
    typedef struct{int16_t x,y,z;}At;At *near_=malloc(all*sizeof *near_);for(int side=0;side<2;side++){
        for(int i=0;i<all;i++)near_[i]=(in[i]==2)==side?(At){i%N,i/N%N,i/N/N}:(At){999,999,999};
        for(int pass=0;pass<2;pass++)for(int way=0;way<2;way++)for(int e=0;e<all;e++){
            const int i=way?all-1-e:e,x=i%N,y=i/N%N,z=i/N/N,d=way?1:-1;At *m=near_+i;
            #define TRY(on,to) if(on){const At a=near_[to];const int u=a.x-x,v=a.y-y,w=a.z-z,g=m->x-x,j=m->y-y,l=m->z-z;if(u*u+v*v+w*w<g*g+j*j+l*l)*m=a;}
            TRY(way?x<N-1:x>0,i+d) TRY(way?y<N-1:y>0,i+d*N) TRY(way?z<N-1:z>0,i+d*N*N)
            #undef TRY
        }
        for(int i=0;i<all;i++){const float g=near_[i].x-i%N,j=near_[i].y-i/N%N,l=near_[i].z-i/N/N,d=(sqrtf(g*g+j*j+l*l)-.5f)*SOLID_CELL;if((in[i]==2)!=side)c->far_[i]=side?-d:d;}
    }free(near_);
}
static inline float solid_far(const Cloth *c,simd_float3 p,simd_float3 *up){
    simd_float3 q=solidCell(p);if(q.x<0||q.y<0||q.z<0||q.x>=SOLID-1||q.y>=SOLID-1||q.z>=SOLID-1)return 9;const int x=q.x,y=q.y,z=q.z;const float u=q.x-x,v=q.y-y,w=q.z-z;const float *a=c->far_+solidAt(x,y,z);
    const float a00=a[0]+(a[1]-a[0])*u,a10=a[SOLID]+(a[SOLID+1]-a[SOLID])*u;const float *b=a+SOLID*SOLID;const float b00=b[0]+(b[1]-b[0])*u,b10=b[SOLID]+(b[SOLID+1]-b[SOLID])*u;const float A=a00+(a10-a00)*v,B=b00+(b10-b00)*v;
    if(up){const float dx=((a[1]-a[0])*(1-v)+(a[SOLID+1]-a[SOLID])*v)*(1-w)+((b[1]-b[0])*(1-v)+(b[SOLID+1]-b[SOLID])*v)*w,dy=(a10-a00)*(1-w)+(b10-b00)*w,dz=B-A;const float l=sqrtf(dx*dx+dy*dy+dz*dz)+1e-9f;*up=simd_make_float3(dx,dy,dz)/l;}
    return A+(B-A)*w;
}
static void cloth_hang(Cloth *c,simd_float3 over){                       // 平着悬在东西正上方，中间先兜下来一点
    for(int j=0;j<CLOTH;j++)for(int i=0;i<CLOTH;i++){const float u=(i/(CLOTH-1.f)-.5f)*CLOTH_WIDE,v=(j/(CLOTH-1.f)-.5f)*CLOTH_WIDE,a=.35f;const int k=j*CLOTH+i;
        c->p[k]=c->o[k]=over+simd_make_float3(u*cosf(a)-v*sinf(a),.03f*sinf(u*5+v*3)+.02f*sinf(v*7),u*sinf(a)+v*cosf(a));}
    c->held=0;
}
// 走一步。pull：被人攥着的那一边往哪走（一步的位移）；全零是没人动它
static void cloth_step(Cloth *c,float h,int turns,simd_float3 pull,float floor_){
    const int grab=simd_length_squared(pull)>0;const float rest=CLOTH_WIDE/(CLOTH-1);const simd_float3 g=simd_make_float3(0,-9.8f*h*h,0);if(grab)c->held=1;
    #define HELD(i,j) (c->held>0&&(i)<3&&(j)>CLOTH/2-9&&(j)<CLOTH/2+9)
    for(int j=0;j<CLOTH;j++)for(int i=0;i<CLOTH;i++){const int k=j*CLOTH+i;const simd_float3 was=c->p[k];if(HELD(i,j)){c->p[k]+=pull*(1+.05f*sinf(j*1.7f));c->o[k]=was;continue;}
        c->p[k]+=(was-c->o[k])*(grab?.994f:.985f)+g;c->o[k]=was;}
    for(int t=0;t<turns;t++){
        #define TIE(di,dj,stiff,most) for(int j=0;j<CLOTH;j++)for(int i=0;i<CLOTH;i++){const int a=i+(di),b=j+(dj);if(a<0||a>=CLOTH||b>=CLOTH)continue;const int k=j*CLOTH+i,m=b*CLOTH+a;const simd_float3 d=c->p[m]-c->p[k];\
            const float want=rest*(most),l=simd_length(d)+1e-9f;const int hk=HELD(i,j),hm=HELD(a,b);if(hk&&hm)continue;const float s=(l-want)/l*(stiff)*(hk||hm?1.f:.5f);if(!hk)c->p[k]+=d*s;if(!hm)c->p[m]-=d*s;}
        TIE(1,0,1.f,1.f) TIE(0,1,1.f,1.f) TIE(1,1,.35f,1.41421f) TIE(-1,1,.35f,1.41421f) if(!(t&1)){TIE(2,0,.10f,2.f) TIE(0,2,.10f,2.f)}
        #undef TIE
        for(int k=0;k<CLOTH_AT;k++){simd_float3 up;const float d=solid_far(c,c->p[k],&up);if(d<CLOTH_THICK){c->p[k]+=up*(CLOTH_THICK-d);const simd_float3 v=c->p[k]-c->o[k];c->o[k]+=(v-up*simd_dot(v,up))*(grab?.05f:.30f);}
            if(c->p[k].y<floor_){c->p[k].y=floor_;c->o[k]+=(c->p[k]-c->o[k])*simd_make_float3(.5f,0,.5f);}}
    }
    #undef HELD
}
static void cloth_faces(Cloth *c){                                       // 每个点朝哪
    for(int j=0;j<CLOTH;j++)for(int i=0;i<CLOTH;i++){const int k=j*CLOTH+i,l=i?k-1:k,r=i<CLOTH-1?k+1:k,u=j?k-CLOTH:k,d=j<CLOTH-1?k+CLOTH:k;const simd_float3 n=simd_cross(c->p[d]-c->p[u],c->p[r]-c->p[l]);c->n[k]=n/(simd_length(n)+1e-9f);}
}
