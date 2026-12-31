// 平常航行的海声：船头浪、拍岸、风三条循环，船身偶尔吱呀一声，近岸有海鸥。混进原程序送往声卡的那一路（town_mix），不另开声卡、不另起线程。
// 海面每拍把该多响写进 coreMurmur（coasts/sailing/source/murmur.inc），这里只管跟过去、混进去。海面不来写了（进城、停住），半秒后自己淡掉。
// 素材 24 千赫单声道（sounds/sea.py）。每条循环左右耳各念一头，隔开半圈，单声道听着也是宽的。快慢只认声卡的钟，和倍速无关，不会变调。
#include "../../../app/link.h"
#include "../../../pack/pack.h"
#include <math.h>
#include <os/lock.h>
enum{MM_BOW,MM_SURF,MM_WIND,MM_BEDS,MM_CREAK=MM_BEDS,MM_GULL=MM_CREAK+3,MM_KINDS=MM_GULL+4,MM_VOICES=6};
static void *mmBank;static const int16_t *mmPcm[MM_KINDS];static unsigned mmLong[MM_KINDS];static os_unfair_lock mmLock=OS_UNFAIR_LOCK_INIT;static int mmHush;
typedef struct{
    unsigned at[MM_BEDS],beat,idle,odd;int set;uint32_t dice;double clock;
    float gain[MM_BEDS],dull,wet[2],was[2][4];
    struct{const int16_t *s;unsigned n;float at,step,l,r;}v[MM_VOICES];
    float creak,gull,pan,pitch;int cries;                   // 离下一声还有几秒；这一只还要叫几声
}MmEar;static MmEar mmEar[2];
bool core_murmur(const char *path){                         // 不在出声线程上叫
    if(!path){os_unfair_lock_lock(&mmLock);void *b=mmBank;mmBank=NULL;os_unfair_lock_unlock(&mmLock);pack_drop(b);return true;}
    size_t n;char *b=mmBank?NULL:pack_bytes(path,&n);if(!b)return mmBank!=NULL;const uint32_t *h=(const uint32_t*)b;const int16_t *p=(const int16_t*)(h+MM_KINDS);size_t all=MM_KINDS*4;for(int i=0;i<MM_KINDS;i++)all+=2ul*h[i];if(all!=n){pack_drop(b);return 0;}
    os_unfair_lock_lock(&mmLock);for(int i=0;i<MM_KINDS;i++)mmPcm[i]=p,mmLong[i]=h[i],p+=h[i];memset(mmEar,0,sizeof mmEar);mmHush=getenv("SILENT")!=NULL;mmBank=b;os_unfair_lock_unlock(&mmLock);return 1;
}
static float mmDraw(MmEar *q){q->dice=q->dice*1664525u+1013904223u;return (q->dice>>8)/16777216.f;}
static void mmCall(MmEar *q,int k,float g,float pan,float step){for(int i=0;i<MM_VOICES;i++)if(!q->v[i].s){q->v[i]=(typeof(q->v[0])){mmPcm[k],mmLong[k],0,step,g*sqrtf(1-pan),g*sqrtf(1+pan)};return;}}
void murmur_mix(int live,int16_t *to,unsigned n,unsigned ch){
    if(ch!=2||!n||!os_unfair_lock_trylock(&mmLock))return;if(!mmBank){os_unfair_lock_unlock(&mmLock);return;}
    MmEar *q=mmEar+!live;const CoreMurmur *c=&coreMurmur;const float sec=n/48000.f;if(!q->set){q->set=1;q->dice=live?52711u:9001u;q->creak=6;q->gull=2;q->beat=c->beat;q->idle=48000;for(int k=0;k<MM_BEDS;k++)q->at[k]=mmLong[k]/3;}
    if(c->beat!=q->beat)q->beat=c->beat,q->idle=0;else if(q->idle<48000)q->idle+=n;
    const int on=q->idle<24000&&!(live&&mmHush);q->clock+=sec;
    // 浪一涌一涌：两拍长短不成倍数，叠着走。变大变小走一秒上下，听不出是在调
    const float heave=1+.20f*sinf((float)fmod(q->clock*.94,2*M_PI))+.12f*sinf((float)fmod(q->clock*.557,2*M_PI)),k=1-expf(-sec/.8f);
    float to_[MM_BEDS]={on?c->bow*heave:0,on?c->surf:0,on?c->wind:0},step[MM_BEDS];const unsigned half=(n+q->odd)/2;float any=0;
    for(int i=0;i<MM_BEDS;i++){step[i]=(to_[i]-q->gain[i])*k/(half?half:1);any+=q->gain[i]+to_[i];}q->dull+=(c->far-q->dull)*k;
    if(on&&c->creak>0&&(q->creak-=sec)<0){q->creak=(7+17*mmDraw(q))/(.5f+c->creak);mmCall(q,MM_CREAK+(int)(mmDraw(q)*2.999f),(.45f+.55f*mmDraw(q))*c->groan,1.1f*mmDraw(q)-.55f,.78f+.30f*mmDraw(q));}
    if(on&&c->gull>0&&(q->gull-=sec)<0){
        if(q->cries<=0)q->cries=1+(int)(mmDraw(q)*3),q->pan=1.5f*mmDraw(q)-.75f,q->pitch=.90f+.17f*mmDraw(q);
        mmCall(q,MM_GULL+(int)(mmDraw(q)*3.999f),(.6f+.4f*mmDraw(q))*c->gull,q->pan,q->pitch*(.98f+.04f*mmDraw(q)));q->gull=--q->cries?.45f+.5f*mmDraw(q):4+13*mmDraw(q);}
    for(int i=0;i<MM_VOICES;i++)any+=q->v[i].s!=NULL;
    if(any<1e-5f){memset(q->wet,0,sizeof q->wet);memset(q->was,0,sizeof q->was);os_unfair_lock_unlock(&mmLock);return;}
    const float a=1-.86f*q->dull;                           // 镜头升高了，水声发闷
    for(unsigned i=0;i<n;i++){
        if(!q->odd){float s[2]={0,0};
            for(int b=0;b<MM_BEDS;b++){const unsigned m=mmLong[b],l=q->at[b],r=l+m/2<m?l+m/2:l+m/2-m;q->gain[b]+=step[b];const float g=q->gain[b];if(b==MM_WIND)for(int e=0;e<2;e++)q->wet[e]+=(s[e]-q->wet[e])*a,s[e]=q->wet[e];
                s[0]+=mmPcm[b][l]*g;s[1]+=mmPcm[b][r]*g;q->at[b]=l+1<m?l+1:0;}
            for(int e=0;e<MM_VOICES;e++){typeof(q->v[0]) *v=q->v+e;if(!v->s)continue;const unsigned j=(unsigned)v->at;if(j+1>=v->n){v->s=NULL;continue;}const float f=v->at-j,x=v->s[j]*(1-f)+v->s[j+1]*f;v->at+=v->step;s[0]+=x*v->l;s[1]+=x*v->r;}
            for(int e=0;e<2;e++){float *w=q->was[e];w[0]=w[1];w[1]=w[2];w[2]=w[3];w[3]=s[e];}}
        for(int e=0;e<2;e++){const float *w=q->was[e],y=q->odd?(9*(w[1]+w[2])-w[0]-w[3])*.0625f:w[1],z=to[2*i+e]+y;to[2*i+e]=(int16_t)(z>32767?32767:z<-32768?-32768:z);}
        q->odd^=1;
    }
    os_unfair_lock_unlock(&mmLock);
}
