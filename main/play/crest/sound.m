#include "sound.h"
#include "../../pack/pack.h"
#include <math.h>
#include <os/lock.h>
#include <stdatomic.h>
enum{VOICES=12,EVENTS=64};
static void *bank;static const int16_t *pcm[CS_KINDS];static unsigned len[CS_KINDS];static os_unfair_lock lock=OS_UNFAIR_LOCK_INIT;
static struct{int kind;float loud,rate;}event[EVENTS];static _Atomic unsigned events;static _Atomic float rubLoud,seaLoud;static _Atomic int rubKind;
typedef struct{unsigned next;struct{const int16_t *s;unsigned n;float at,step,g;}v[VOICES];float gain,low,z1,z2,sea,at;uint32_t r;}Player;static Player player[2];
void crest_sounds(const char *path){
    size_t n;char *b=pack_bytes(path,&n);if(!b)return;os_unfair_lock_lock(&lock);const uint32_t *h=(const uint32_t*)b;const int16_t *p=(const int16_t*)(h+CS_KINDS);for(int i=0;i<CS_KINDS;i++){pcm[i]=p;len[i]=h[i];p+=h[i];}bank=b;for(int k=0;k<2;k++)player[k]=(Player){.next=atomic_load(&events),.r=7};os_unfair_lock_unlock(&lock);
}
void crest_hush(void){os_unfair_lock_lock(&lock);memset(player,0,sizeof player);void *b=bank;bank=NULL;os_unfair_lock_unlock(&lock);atomic_store(&rubLoud,0);atomic_store(&seaLoud,0);pack_drop(b);}
void crest_sea(double loud){atomic_store(&seaLoud,(float)loud);}
void crest_sound(int k,double loud,double rate){const unsigned n=atomic_load(&events);event[n%EVENTS].kind=k;event[n%EVENTS].loud=loud;event[n%EVENTS].rate=rate?:1;atomic_store(&events,n+1);}
void crest_rub(double loud,int brush){if(loud>0)atomic_store(&rubKind,brush);atomic_store(&rubLoud,(float)loud);}
static void add(int16_t *to,float x){const float y=*to+x;*to=y>32767?32767:y<-32768?-32768:y;}
void crest_mix(int live,int16_t *to,unsigned n,unsigned ch,float gain){
    if(!os_unfair_lock_trylock(&lock))return;if(!bank||ch<2){os_unfair_lock_unlock(&lock);return;}Player *q=player+!live;const unsigned end=atomic_load(&events);if(end-q->next>EVENTS)q->next=end-EVENTS/2;
    for(;q->next!=end;q->next++){const typeof(event[0]) e=event[q->next%EVENTS];int k=0;for(int i=0;i<VOICES;i++)if(!q->v[i].s){k=i;break;}q->v[k]=(typeof(q->v[0])){pcm[e.kind],len[e.kind],0,e.rate,e.loud*gain};}
    for(int k=0;k<VOICES;k++)if(q->v[k].s){typeof(q->v[0]) *v=q->v+k;for(unsigned i=0;i<n;i++){const unsigned j=v->at;if(j+1>=v->n){v->s=NULL;break;}const float f=v->at-j,s=(v->s[j]*(1-f)+v->s[j+1]*f)*v->g;v->at+=v->step;add(to+i*ch,s);add(to+i*ch+1,s);}}
    const float tide=atomic_load(&seaLoud);if(len[CS_SEA]>1&&(tide>0||q->sea>1e-3f)){const int16_t *s=pcm[CS_SEA];const unsigned m=len[CS_SEA];for(unsigned i=0;i<n;i++){q->sea+=(tide-q->sea)*.00005f;const unsigned j=q->at;const float f=q->at-j,x=(s[j]*(1-f)+s[(j+1)%m]*f)*q->sea*gain;q->at+=.5f;if(q->at>=m)q->at-=m;add(to+i*ch,x);add(to+i*ch+1,x);}}   // 存的是 24 kHz，首尾接得上
    // 笔擦布：白噪声先压暗，再过一道带通；宽笔低，细笔高，湿布最闷
    const float want=atomic_load(&rubLoud);if(want>0||q->gain>1e-4f){static const float HZ[4]={1250,1900,2900,900};const float w=2*M_PI*HZ[atomic_load(&rubKind)&3]/48000,al=sinf(w)/1.4f,a0=1+al,b0=al/a0,a1=-2*cosf(w)/a0,a2=(1-al)/a0;
        for(unsigned i=0;i<n;i++){q->gain+=(want-q->gain)*.0007f;q->r=q->r*1664525u+1013904223u;q->low=q->low*.72f+((int32_t)q->r/2147483648.f)*.28f;const float x=q->low,y=b0*x+q->z1;q->z1=-a1*y+q->z2;q->z2=-b0*x-a2*y;const float s=y*q->gain*gain*32767*1.6f;add(to+i*ch,s);add(to+i*ch+1,s);}}
    os_unfair_lock_unlock(&lock);
}
