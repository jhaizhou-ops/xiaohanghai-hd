#include "../../app/screen.h"
#include "tracks.h"
#include "sto/routes.h"
#include "eng/routes.h"
#include "coast/routes.h"
#include "cities/routes.h"
// One continuous parameter per visible waterfront. A short interrupted
// visit reverses at the current position. The clock of the dock never resets.
static void frameShipyard(StreetCue *cue,unsigned city,uint64_t frame,BOOL active){
    static uint64_t last;
    static unsigned pack;
    static float amount;
    static BOOL targeting;
    if(!last||pack!=city||(frame-last>5&&!active)){amount=0;targeting=NO;}
    if(targeting!=active){
        targeting=active;
        MLOG("[lens] %s %s %llu",portSpec[city].name,active?"enter":"leave",(unsigned long long)frame);
    }
    pack=city;
    if(last!=frame){
        float old=amount;
        amount=fminf(1.f,fmaxf(0.f,amount+(active?1.f/86.f:-1.f/56.f)));
        if((amount==1.f||amount==0.f)&&old!=amount)
            MLOG("[lens] %s %s %llu",portSpec[city].name,amount?"near":"wide",(unsigned long long)frame);
        last=frame;
    }
    const float *focus=shipyardFocus[city];
    float blend=amount*amount*amount*(10.f+amount*(-15.f+6.f*amount));
    cue->lens[0]=focus[0];cue->lens[1]=focus[1];
    cue->lens[2]=blend*(1.f-1.f/focus[2]);cue->lens[3]=blend;
}
// 说话时纸横在下面，站得近的路人会只露半个脑袋在纸边上：这样的人淡掉，纸收了再淡回来。站得远、大半身都露着的不动
extern const Screen *shell_screen(void);extern _Atomic float lbSayTop;                             // 纸的上边在屏幕的几分之几，没有纸是 0（say.h）
static void clearPaper(StreetCue *cue,uint64_t frame){
    static uint64_t last;static float up,edge;const float top=atomic_load(&lbSayTop);if(top>0)edge=top;
    if(last!=frame){const float d=frame-last>30?1:(frame-last)/24.f;up=top>0?fminf(1,up+d):fmaxf(0,up-d);last=frame;}if(up<=0)return;
    const Screen *s=shell_screen();const ScreenCover c=screen_cover(s,1920,1080,.5f,.5f);const float line=(edge*s->h-c.y)/c.k*941/1080,z=1-cue->lens[2];   // 纸边折回底图上的哪一行
    for(unsigned i=0;i<cue->count;i++){Pedestrian *a=&cue->actor[i];const float k=1/z,feet=(a->y-cue->lens[1]*(1-z))*k,tall=165*a->scale*k,seen=(line-(feet-tall))/tall;
        a->away=up*(3-2*up)*up*(1-fminf(1,fmaxf(0,(seen-.6f)/.12f)));}
}
// 每个人够得着画面上哪几条。宁可多算：图格四边、鞋底影子、跟着船晃的那点位移都放在里面。和着色器的 Scene 一个布局
typedef struct{StreetCue cue;uint64_t row[64],col[64];}StreetNear;_Static_assert(sizeof(StreetCue)==1952&&sizeof(StreetNear)<=4096,"north.metal 的 Scene，setBytes 最多 4 KB");
static void whoNear(StreetNear *s,Town *town){
    memset(s->row,0,sizeof s->row);memset(s->col,0,sizeof s->col);
    const void *sheet=(__bridge const void*)town->crowd;if(town->reachOf!=sheet){town->reachOf=sheet;for(int r=0;r<256;r++){float *q=town->reach[r];q[0]=q[1]=q[2]=0;if(r*8+8>(int)town->crowd.height)continue;uint8_t m[4],e[3][4];pack_cell(town->crowd,0,r,m);if(m[0]!=82||m[1]!=73||m[2]!=71)continue;for(int i=0;i<3;i++)pack_cell(town->crowd,4+i,r,e[i]);
        const float ppu=(e[0][0]*256+e[0][1])*.01f,ox=(e[1][0]*256+e[1][1])/16.f,oy=(e[1][2]*256+e[1][3])/16.f,w=e[2][0]*256+e[2][1],h=e[2][2]*256+e[2][3];if(ppu<=0)continue;q[0]=fmaxf(ox,w-ox)/ppu;q[1]=oy/ppu;q[2]=(h-oy)/ppu;}}      // 左右（人会翻面，取大的）、脚以上、脚以下，骨架单位
    for(unsigned j=0;j<s->cue.count;j++){
        const Pedestrian *a=s->cue.actor+j;const float *q=town->reach[(unsigned)a->role&255],k=a->scale,wide=(fmaxf(q[0],104)+8)*k+40,up=(q[1]+32)*k+40,down=(fmaxf(q[2],18)+32)*k+40;
        const int x0=(a->x-wide)*64/1672,x1=(a->x+wide)*64/1672,y0=(a->y-up)*64/941,y1=(a->y+down)*64/941;
        for(int i=MAX(0,x0);i<=MIN(63,x1);i++)s->col[i]|=1ull<<j;for(int i=MAX(0,y0);i<=MIN(63,y1);i++)s->row[i]|=1ull<<j;}
}
static id<MTLTexture> north_scene(void){
    if(!open_weather()||!market_open(town)||!north_open()||!passOpen(town))return nil;
    static unsigned clocks[PORT_COUNT][3];
    unsigned *counter=clocks[townPack];
    uint64_t frame=atomic_load(&g_cur_frame);
    unsigned index=harborPlate-11,slot=frame%AIR_SLOTS;
    counter[index]+=sceneLag;unsigned time=counter[index]++%ROUTE_FRAMES;
    startWind(slot,time,~0ull);
    if(!town->breezeRing[sceneLayer][slot])town->breezeRing[sceneLayer][slot]=air_texture(town,1920,1080,MTLPixelFormatRGBA8Unorm,NULL);
    if(!town->breezeRing[sceneLayer][slot])return nil;
    town->ringUsed[sceneLayer]=frame;
    @autoreleasepool {
        float seconds=counter[index]/60.f;
        // Use the host's existing voyage variation for staggered departures.
        // The local clock survives both plaza visits and a return to this coast.
        StreetCue cue;
        unsigned source=portSpec[townPack].raw[2];
        if(source>=45&&source<=51)seconds+=2.09f*routeIndex;
        if(centerPort(townPack))cue=city_cast(counterGroup[townPack]-100,harborPlate,seconds);
        else if(source>=52)cue=outpost_cast(source,seconds);
        else if(source>=46)cue=coast_cast(source,seconds);
        else switch(townPack){
            case PORT_STO:cue=sto_cast(harborPlate,seconds);break;
            case PORT_COAST:
            case PORT_ENG:cue=eng_cast(harborPlate,seconds);break;
            default:cue=north_cast(harborPlate,seconds);break;
        }
        if(centerPort(townPack)&&harborPlate==11)
            frameShipyard(&cue,townPack,frame,ls_on_yard);
        if(source==45)cue.pad=45;
        clearPaper(&cue,frame);
        BOOL launch=(source>=45&&source<=49)||(cue.pad==31&&harborPlate==11);
        if(launch&&!town->launch){
            town->launch=town_pack(town, "../../towns/ports/coast/boats.pack");
            if(!town->launch)return nil;
        }
        if(source==50&&!town->skiffs){
            town->skiffs=town_pack(town, "../../towns/assets/skiff.pack");
            if(!town->skiffs)return nil;
        }
        id<MTLCommandBuffer> cmd=[weatherQueue commandBuffer];
        id<MTLComputeCommandEncoder> e=[cmd computeCommandEncoder];
        [e setComputePipelineState:own_pipe(@"north",@"north",(float[]){cue.pad,cue.place},2)?:northStage];
        [e setTexture:town->plate[index] atIndex:0];
        [e setTexture:town->breezeRing[sceneLayer][slot] atIndex:1];
        [e setTexture:town->cover[index] atIndex:6];
        [e setTexture:town->crowd atIndex:2];
        [e setTexture:town->seabirds atIndex:3];
        [e setTexture:launch?town->launch:town->seabirds atIndex:4];
        [e setTexture:source==50?town->skiffs:town->seabirds atIndex:5];
        StreetNear near={.cue=cue};whoNear(&near,town);[e setBytes:&near length:sizeof near atIndex:0];
        [e dispatchThreads:MTLSizeMake(1920,1080,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
        [e endEncoding];air_commit(cmd,"town");
    }
    windFrame=frame;
    return town->breezeRing[sceneLayer][slot];
}
