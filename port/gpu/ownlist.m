// 全程序会用到哪些专用着色器：把每座港口街景、每种广场店面过一遍，一行一种，写法同 own.txt。own.py 拿它和名单比，少一种就停。
// 取值照 towns/ports/live.inc 的 north_scene、towns/host/market.inc 的 market_draw、towns/ports/coast/stalls.inc 的 findCounterSet，那三处改了要跟着改。在 main/towns/ports 里编
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
static id<MTLDevice> g_dev;
#define ROUTE_FRAMES 43200
#include "../host/stage.h"
#include "tracks.h"
#include "sto/routes.h"
#include "eng/routes.h"
#include "coast/routes.h"
#include "cities/routes.h"
#include "probes.h"
#include "coast/index.h"
#include "coast/kinds.h"
#include "rows/rows.h"
static void plaza(int a,int b,int c,int d,int e){printf("plaza %d %d %d %d %d\n",a,b,c,d,e);}
static const char *leaf(const char *f){const char *a=strrchr(f,'/');return a?a+1:f;}
int main(void){
    for(int p=1;p<PORT_COUNT;p++)for(int k=0;k<3;k++){
        if(!portSpec[p].raw[k])continue;
        const int plate=11+k;const unsigned from=portSpec[p].raw[2];StreetCue q;
        if(centerPort(p))q=city_cast(counterGroup[p]-100,plate,9);else if(from>=52)q=outpost_cast(from,9);else if(from>=46)q=coast_cast(from,9);
        else if(p==PORT_STO)q=sto_cast(plate,9);else if(p==PORT_ENG||p==PORT_COAST)q=eng_cast(plate,9);else q=north_cast(plate,9);
        if(from==45)q.pad=45;printf("north %g %g\n",(double)q.pad,(double)q.place);}
    plaza(0,0,0,0,0);                                        // 里斯本原画
    for(int p=1;p<PORT_COUNT;p++)if(!mappedPort(p))plaza(p,0,0,portSpec[p].count,portSpec[p].baseline>0);      // 自己有画的北方三城
    static const struct{int at;const char *city;}OWN[]={{13,"lisbon"},{5,"ams"},{4,"sto"},{6,"lon"}};
    for(int k=0;k<COAST_ROWS;k++){
        const CounterSet *o=counterSets+k;plaza(PORT_COAST,o->plate+1,0,o->stalls,o->sign>0);
        for(unsigned i=0;i<sizeof grownRows/sizeof*grownRows;i++){
            const GrownRow *r=grownRows+i;int hit=!strcmp(r->base,leaf(o->facade));for(int j=0;j<4;j++)hit|=atoi(o->key+1)==OWN[j].at&&!strcmp(r->base,OWN[j].city);
            if(hit)plaza(r->tone!=1?PORT_COAST:0,r->tone!=1?o->plate+1:0,r->tone,r->stalls,r->sign>0);}}
}
