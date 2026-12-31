// 小游戏的画面：上屏线程上每帧画一遍。底图一张 2560×1440，正中那块就是普通屏幕看到的，长屏、方屏往四周多露，不缩放。由 town.m 包含一次。
#include "den.h"
#include "cells.h"
#include <simd/simd.h>
typedef struct{simd_float4 size,eye,lens,lamp,mix;}DenLook;
typedef struct{simd_float4 at,q,more;}DenBody;
typedef struct{unsigned stamp;int on,rang;double t0;simd_float3 from,at,was;simd_quatf q,qFrom;float alpha;}DenPose;
enum{DN_BACK,DN_SHADE,DN_COIN,DN_CARD,DN_CUP,DN_JET,DN_OVER,DN_FADE,DN_PIPES,DN_RING=96,DN_RINGS=9};
static id<MTLRenderPipelineState> dnPipe[DN_PIPES];static id<MTLDepthStencilState> dnSolid,dnLoose;static id<MTLCommandQueue> dnQueue;
static id<MTLBuffer> dnMesh,dnIndex;static id<MTLTexture> dnBack[3],dnFace,dnSheet,dnLife,dnHeld,dnOut[3],dnFat,dnFar,dnBefore;
static DenPose dnPose[DEN_PIECES];static float dnIn,dnMix,dnTalk,dnPush;static int dnMoodA,dnMoodB,dnCount,dnGame,dnSaid;static unsigned dnMoods,dnVisit;static double dnClock;
static id<MTLTexture> dnPage;static int dnPageVer;static float dnPageK;
static const float DN_R=.47f,DN_REST=.47f*.075f;           // 硬币半径、平放时币心多高，一格一个单位
static id<MTLTexture> dnTarget(NSUInteger w,NSUInteger h,MTLPixelFormat f,int fat){
    MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:w height:h mipmapped:NO];d.usage=MTLTextureUsageRenderTarget|(fat?0:MTLTextureUsageShaderRead);
    d.storageMode=fat?MTLStorageModeMemoryless:MTLStorageModePrivate;if(fat){d.textureType=MTLTextureType2DMultisample;d.sampleCount=4;}return [g_dev newTextureWithDescriptor:d];
}
static BOOL dnPipes(void){
    static int tried;if(tried)return tried>0;tried=-1;NSError *e=nil;id<MTLLibrary> l=town_lib("games",&e);if(!l){MLOG("[小游戏] 着色器 %s",e.description.UTF8String);return NO;}
    static NSString *const V[]={@"backV",@"shadeV",@"coinV",@"cardV",@"cupV",@"jetV",@"overV",@"backV"},*const F[]={@"backF",@"shadeF",@"coinF",@"cardF",@"cupF",@"jetF",@"overF",@"fadeF"};
    for(int i=0;i<DN_PIPES;i++){MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[l newFunctionWithName:V[i]];d.fragmentFunction=[l newFunctionWithName:F[i]];d.rasterSampleCount=4;d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
        MTLRenderPipelineColorAttachmentDescriptor *c=d.colorAttachments[0];c.pixelFormat=MTLPixelFormatRGBA8Unorm;c.blendingEnabled=i!=DN_BACK;c.sourceRGBBlendFactor=c.sourceAlphaBlendFactor=MTLBlendFactorOne;c.destinationRGBBlendFactor=c.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
        dnPipe[i]=[g_dev newRenderPipelineStateWithDescriptor:d error:&e];if(!dnPipe[i]){MLOG("[小游戏] %s",e.description.UTF8String);return NO;}}
    MTLDepthStencilDescriptor *z=[MTLDepthStencilDescriptor new];z.depthCompareFunction=MTLCompareFunctionAlways;dnLoose=[g_dev newDepthStencilStateWithDescriptor:z];z.depthCompareFunction=MTLCompareFunctionLess;z.depthWriteEnabled=YES;dnSolid=[g_dev newDepthStencilStateWithDescriptor:z];
    dnQueue=g_queue;                                       // 和上屏同一条队列：先交的先画，交完不用停下来等
    // 硬币：半径 1 的车削体。面、面沿、凸起的边、侧壁，上下对称；每一段两圈点，棱才硬
    static const float P[DN_RINGS][5]={{0,.058f,0,1,1},{.93f,.058f,0,1,1},{.93f,.058f,-.35f,.94f,1},{.965f,.075f,0,1,1},{.985f,.074f,.5f,.87f,0},{1,.058f,1,0,0},{1,-.058f,1,0,0},{.985f,-.074f,.5f,-.87f,0},{0,0,0,0,0}};
    float (*v)[7]=malloc(sizeof(float)*7*DN_RING*2*DN_RINGS);uint16_t *ix=malloc(2*6*DN_RING*24);int nv=0,ni=0;
    #define RINGOF(r,y,nr,ny,part) for(int a=0;a<DN_RING;a++){const float t=a*2*M_PI/DN_RING,c=cosf(t),s=sinf(t),m=sqrtf((nr)*(nr)+(ny)*(ny));memcpy(v[nv++],(float[7]){(r)*c,(y),(r)*s,(nr)*c/m,(ny)/m,(nr)*s/m,(part)},28);}
    #define JOIN(p,q) for(int a=0;a<DN_RING;a++){const int b=(a+1)%DN_RING;const uint16_t k[6]={(p)*DN_RING+a,(p)*DN_RING+b,(q)*DN_RING+a,(p)*DN_RING+b,(q)*DN_RING+b,(q)*DN_RING+a};memcpy(ix+ni,k,12);ni+=6;}
    for(int side=0;side<2;side++){const float g=side?-1:1,at=side?2:1;for(int i=0;i<4;i++)RINGOF(P[i][0],g*P[i][1],P[i][2],g*P[i][3],at)}
    for(int i=4;i<8;i++)RINGOF(P[i][0],P[i][1],P[i][2],P[i][3],0)
    for(int s=0;s<2;s++){JOIN(s*4,s*4+1)JOIN(s*4+2,s*4+3)}JOIN(3,8)JOIN(8,9)JOIN(9,10)JOIN(10,11)JOIN(11,7)
    dnMesh=[g_dev newBufferWithBytes:v length:28*nv options:0];dnIndex=[g_dev newBufferWithBytes:ix length:2*ni options:0];free(v);free(ix);tried=1;return YES;
}
static id<MTLTexture> dnPicture(const char *n){char p[96];snprintf(p,sizeof p,"../../towns/../ui/logbook/games/art/%s.pack",n);id<MTLTexture> t=pack_texture(g_dev,p);if(!t)MLOG("[小游戏] 缺图 %s",p);return t;}
static BOOL dnArt(int game){                               // 进场时装，散场全放掉
    if(dnGame==game)return dnBack[0]!=nil;dnGame=game;
    static const struct{const char *back[3],*sheet,*life;}ART[]={[DEN_COINS]={{"table","table_pour","table_smug"}},[DEN_NIM]={{"table","table_toast","table_drink"}},[DEN_CLOCK]={{"clock","clock_open"},"clock_dolls","clock_life"},[DEN_JUGS]={{"statue","statue_lift"},"cup","statue_life"},[DEN_FERRY]={{"river"},"ferry","river_life"},[DEN_CHURCH]={{"church"},"church_marks","church_life"},[DEN_WALL]={{"wall","wall_open"},"wall_marks"}};
    char set[24];snprintf(set,sizeof set,"ferry_%d",den.set);if(ART[game].sheet)dnSheet=dnPicture(game==DEN_FERRY?set:ART[game].sheet);if(ART[game].life)dnLife=dnPicture(ART[game].life);
    id<MTLTexture> flat=game<=DEN_NIM?dnPicture("coin"):nil;if(flat){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:flat.pixelFormat width:flat.width height:flat.height mipmapped:YES];d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageShaderRead;dnFace=[g_dev newTextureWithDescriptor:d];
    id<MTLCommandBuffer> cb=[dnQueue commandBuffer];id<MTLBlitCommandEncoder> b=[cb blitCommandEncoder];[b copyFromTexture:flat sourceSlice:0 sourceLevel:0 toTexture:dnFace destinationSlice:0 destinationLevel:0 sliceCount:1 levelCount:1];[b generateMipmapsForTexture:dnFace];[b endEncoding];[cb commit];}
    dnBack[0]=dnPicture(ART[game].back[0]);const char *const *more=ART[game].back+1;const unsigned mine=++dnVisit;dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{id<MTLTexture> p=more[0]?dnPicture(more[0]):nil,q=more[1]?dnPicture(more[1]):nil;DEN_EDIT if(mine==dnVisit){dnBack[1]=p;dnBack[2]=q;}});   // 另两张神情在后台装，用到之前早好了
    return dnBack[0]!=nil;
}
static void dnDrop(void){DEN_EDIT dnVisit++;for(int i=0;i<3;i++)dnBack[i]=dnOut[i]=nil;dnFace=dnSheet=dnLife=dnHeld=dnFat=dnFar=dnPage=nil;dnPageK=0;dnGame=dnSaid=0;memset(dnPose,0,sizeof dnPose);dnIn=dnMix=dnTalk=dnPush=0;dnMoodA=dnMoodB=dnCount=0;}
// ---- 声音：真录音，照用处变一点快慢 ----
enum{DN_KINDS=SND_KINDS,DN_VOICES=16,DN_EVENTS=64};
static int16_t *dnPcm[DN_KINDS];static unsigned dnLong[DN_KINDS];
static struct{uint8_t kind,loud;int8_t pan;uint8_t rate;}dnEvent[DN_EVENTS];static _Atomic unsigned dnEvents;
typedef struct{unsigned next;struct{const int16_t *s;unsigned n;float at,step,l,r;}v[DN_VOICES];}DenVoices;static DenVoices dnLive,dnDump;
static void dnSounds(void){
    static int tried;if(tried++)return;size_t n;char *b=pack_bytes("../../towns/../ui/logbook/games/art/sounds.pack",&n);if(!b)return;const uint32_t *h=(const uint32_t*)b;int16_t *p=(int16_t*)(h+DN_KINDS);for(int i=0;i<DN_KINDS;i++){dnPcm[i]=p;dnLong[i]=h[i];p+=h[i];}
}
void den_sound(int kind,float loud,float pan){
    const unsigned n=atomic_load(&dnEvents);dnEvent[n%DN_EVENTS].kind=kind;dnEvent[n%DN_EVENTS].loud=fminf(255,loud*200);dnEvent[n%DN_EVENTS].pan=fmaxf(-100,fminf(100,pan*100));dnEvent[n%DN_EVENTS].rate=108+(n*37+n/3*11)%41;atomic_store(&dnEvents,n+1);
}
static void den_mix(int live,int16_t *to,unsigned n,unsigned ch){
    DenVoices *q=live?&dnLive:&dnDump;const unsigned end=atomic_load(&dnEvents);if(end-q->next>DN_EVENTS)q->next=end-DN_EVENTS/2;
    for(;q->next!=end;q->next++){const typeof(dnEvent[0]) e=dnEvent[q->next%DN_EVENTS];if(e.kind>=DN_KINDS||!dnPcm[e.kind])continue;int k=0;for(int i=0;i<DN_VOICES;i++)if(!q->v[i].s){k=i;break;}
        const float g=e.loud/200.f*coreAir.loud/1000.f,a=e.pan/100.f*.6f;q->v[k]=(typeof(q->v[0])){dnPcm[e.kind],dnLong[e.kind],0,e.rate/128.f,g*(1-a),g*(1+a)};}
    for(int k=0;k<DN_VOICES;k++)if(q->v[k].s){typeof(q->v[0]) *v=q->v+k;for(unsigned i=0;i<n;i++){const unsigned j=v->at;if(j+1>=v->n){v->s=NULL;break;}const float f=v->at-j,s=v->s[j]*(1-f)+v->s[j+1]*f;v->at+=v->step;
        for(int c=0;c<2;c++){const float x=to[i*ch+c]+s*(c?v->r:v->l);to[i*ch+c]=x>32767?32767:x<-32768?-32768:x;}}}
}
// ---- 每一枚此刻在哪 ----
static float dnEase(float t){return den_ease(t);}
static simd_quatf dnTilt(float way,float a){return simd_quaternion(a,simd_make_float3(cosf(way),0,sinf(way)));}
static float dnWobble(float t,float big,float *lift,float *way){const float a=big*expf(-t*7.5f);*way=t*(20+34*t);*lift=DN_R*sinf(a);return a;}   // 落定前边沿打转：越转越快，越压越平
static void dnMove(DenPose *o,const DenPiece *p,int id,double now,float dt){
    if(p->stamp!=o->stamp){if(p->how==GO_STAY||!o->on){o->at=simd_make_float3(p->x,p->y+DN_REST,p->z);if(!o->on)o->q=simd_quaternion(p->turn+id*1.9f,simd_make_float3(0,1,0));}o->on=1;o->stamp=p->stamp;o->from=o->at;o->qFrom=o->q;o->t0=now+p->wait;o->rang=0;}
    const simd_float3 to=simd_make_float3(p->x,p->y+DN_REST,p->z);const simd_quatf yaw=simd_quaternion((id*37%11-5)*.05f,simd_make_float3(0,1,0));const float t=now-o->t0,k=p->last>0?t/p->last:1;float want=p->alpha;simd_float3 at=o->at;
    if(p->how==GO_STAY){at=to;o->q=yaw;}
    else if(p->how==GO_HELD){
        const float g=1-expf(-dt*20);at+=(to-at)*g;const float v=dt>0?(at.x-o->at.x)/dt:0,a=fmaxf(-.42f,fminf(.42f,-v*.05f))+(p->y>.4f?.05f*sinf(now*2.1+id):0);
        o->q=simd_slerp(o->q,simd_mul(dnTilt(M_PI/2,a),simd_mul(dnTilt(0,p->y>.4f?-.16f:0),yaw)),1-expf(-dt*14));
    }else if(p->how==GO_SLIDE){
        const float e=dnEase(k);if(t>=0){at=o->from+(to-o->from)*e;o->q=simd_slerp(o->qFrom,yaw,e);if(!o->rang&&fabsf(to.x-o->from.x)>.5f){o->rang=1;den_sound(1,.30f,to.x/9);}}
    }else if(p->how==GO_HOP){
        const float air=p->last*.62f,s=fminf(1,t/air),far=fabsf(to.x-o->from.x),e=dnEase(s);
        if(t>=0&&s<1){at=o->from+(to-o->from)*e;at.y=to.y+(o->from.y-to.y)*(1-s*s*s)+(far>.3f?.16f+.10f*far:0)*4*s*(1-s)*(1-.4f*s);o->q=simd_slerp(o->qFrom,simd_mul(dnTilt(.6f+id,.13f),yaw),e);}
        else if(t>=0){if(!o->rang){o->rang=1;den_sound(0,.34f+.05f*fminf(far,5),to.x/9);}float up,w;const float a=dnWobble(t-air,.13f,&up,&w);at=to;at.y+=up;o->q=simd_mul(dnTilt(.6f+id+w,a),yaw);}
    }else if(p->how==GO_FALL){                              // 推到桌沿，翻过去
        const float s=t-p->last,sg=to.x<0?-1:1;if(t>=0&&s<0)at=o->from+(to-o->from)*dnEase(k)*1;else if(s>=0){const float a=fminf(7,s*(2.2f+s*13));at=to;at.x+=sg*(s*1.5f+.1f);at.y-=s>.10f?9.5f*(s-.10f)*(s-.10f):0;o->q=simd_mul(dnTilt(M_PI/2,-sg*a),yaw);if(!o->rang){o->rang=1;den_sound(1,.4f,sg);}if(s>.62f&&o->rang==1){o->rang=2;den_sound(0,.45f,sg);}if(s>1)want=0;}
    }else if(p->how==GO_TOSS){                              // 抛起来翻着，落下弹一下，转两圈躺平
        const float air=p->last*.72f,s=t/air,end=p->turn*M_PI;
        if(s<1){at=to;at.y+=5.2f*s*(1-s);at.z=to.z+.8f*s;const float a=s*(14*M_PI+end);o->q=simd_mul(simd_quaternion(a,simd_normalize(simd_make_float3(1,0,.25f))),yaw);}
        else{if(!o->rang){o->rang=1;den_sound(0,.6f,0);}float up,w;const float a=dnWobble(t-air,.42f,&up,&w);at=to;at.z+=.8f;at.y+=up+.22f*fabsf(sinf((t-air)*9))*expf(-(t-air)*6);o->q=simd_mul(dnTilt(w,a),simd_mul(simd_quaternion(end,simd_normalize(simd_make_float3(1,0,.25f))),yaw));}
    }else if(p->how==GO_POUR){                              // 从袋口落下来，弹一下，滚到自己的地方
        const simd_float3 mouth=simd_make_float3(DEN_MOUTH[0]+.10f*sinf(id*2.4f),DEN_MOUTH[1],DEN_MOUTH[2]);const float air=p->last*.36f,hop=p->last*.30f;simd_float3 hit=mouth+(to-mouth)*.42f;hit.y=to.y;const float way=atan2f(to.x-mouth.x,to.z-mouth.z)+M_PI/2;
        if(t<0){want=0;at=mouth;}else if(t<air){const float s=t/air;at=mouth+(hit-mouth)*s;at.y=mouth.y+(hit.y+DN_R*.4f-mouth.y)*s*s;o->q=simd_mul(dnTilt(way+id,s*(3+id%4)*2.1f),yaw);}
        else if(t<air+hop){if(!o->rang){o->rang=1;den_sound(id%3?2:0,.26f+.12f*(id%4)/3,to.x/9);}const float s=(t-air)/hop;at=hit+(to-hit)*(s*(2-s));at.y=to.y+DN_R*.4f*(1-s)+.34f*4*s*(1-s);o->q=simd_mul(dnTilt(way+id*(1-s),(3+id%4)*2.1f*(1-s)+.34f*s),yaw);}
        else{if(o->rang==1){o->rang=2;den_sound(0,.20f,to.x/9);}float up,w;const float a=dnWobble(t-air-hop,.34f,&up,&w);at=to;at.y+=up;o->q=simd_mul(dnTilt(way+w,a),yaw);}
    }
    o->at=at;o->alpha+=(want-o->alpha)*(want>.5f||p->how==GO_POUR?1:1-expf(-dt*16));
}
static void dnCanvas(NSUInteger w,NSUInteger h){if(dnFat.width==w&&dnFat.height==h)return;dnFat=dnTarget(w,h,MTLPixelFormatRGBA8Unorm,1);dnFar=dnTarget(w,h,MTLPixelFormatDepth32Float,1);for(int i=0;i<3;i++)dnOut[i]=dnTarget(w,h,MTLPixelFormatRGBA8Unorm,0);}
static id<MTLTexture> dnKeep(id<MTLTexture> t,id<MTLCommandBuffer> cb){id<MTLTexture> k=dnTarget(t.width,t.height,t.pixelFormat,0);id<MTLBlitCommandEncoder> b=[cb blitCommandEncoder];[b copyFromTexture:t toTexture:k];[b endEncoding];return k;}
static double dnNow(float *dt){const double now=now_ns()*1e-9;*dt=dnClock?fminf(.05f,now-dnClock):.016f;dnClock=now;return now;}
// 整页（标题、按键、量水的小牌）有变才取一次
static void dnSheetOf(float dt){
    extern _Atomic int lbOpen,lbPage;extern int lb_lend(void (^)(const void*,int,int));const int ver=atomic_load(&lbPage);dnPageK=fmaxf(0,fminf(1,dnPageK+(atomic_load(&lbOpen)?dt/.18f:-dt/.14f)));if(ver==dnPageVer&&dnPage)return;
    if(lb_lend(^(const void *px,int w,int h){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];d.storageMode=MTLStorageModeShared;dnPage=[g_dev newTextureWithDescriptor:d];[dnPage replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:px bytesPerRow:w*4];}))dnPageVer=ver;
}
// 在演：原程序那一层只剩说话框，摆在正中，叠在场景上
static id<MTLTexture> den_present(id<MTLTexture> src,uint64_t ev,uint64_t ticket){
    if(atomic_load(&denOn)!=1)return src;if(!dnPipes())return src;dnSounds();
    float dt;const double now=dnNow(&dt);static Den g;DEN_EDIT{den_frame(now,dt);g=den;}if(!dnArt(g.game))return src;dnSheetOf(dt);dnSaid=g.talk?dnSaid+1:0;   // 说话框要连着露两帧才算，免得闪一下底下那层的旧按钮
    // 海上值班时（探险走到石壁、神像、河边）成品叠在海面上，底下没有旧画面可化，从黑里亮起来
    const Screen *s=shell_screen();const float k=density(s);dnCanvas(lroundf(s->w*k),lroundf(s->h*k));
    if(g.moods!=dnMoods){dnMoods=g.moods;if(dnBack[g.mood]&&g.mood!=dnMoodB){dnMoodA=dnMoodB;dnMoodB=g.mood;dnMix=0;}}dnMix=fminf(1,dnMix+dt/.28f);
    for(int i=0;i<DEN_PIECES;i++){if(i<g.n)dnMove(dnPose+i,g.p+i,i,now,dt);else dnPose[i].on=0;}
    const DenView *v=&DEN_TABLE;const Den3 e=den_eye(v);const float beat=1+.035f*sinf(now*5.1)*sinf(now*2.3+.7)+.02f*sinf(now*9.7);
    // 讲玩法：镜头往下探，把桌上那一排抬到对话纸上头；高屏上本来就在上头，不动。往右让开说话的人像
    dnTalk+=(g.lesson-dnTalk)*(dnIn<=0?1:1-expf(-dt*6));const float paper=s->h/2-(s->ui>1.25f?360:275),zoom=1+.07f*dnEase(dnPush),rise=fmaxf(0,v->row-(paper-95))*dnTalk;dnPush=g.mood==1||g.solo?fminf(1,dnPush+dt/4.5f):0;   // 赢了以后慢慢推近
    float fit,fx,fy;den_fit(g.game,s->w,s->h,&fit,&fx,&fy);const float jolt=g.shake*(sinf(now*71)+.6f*sinf(now*113+1))*9,jolu=g.shake*(sinf(now*83+2)+.6f*sinf(now*127))*8;
    DenLook L={{s->w,s->h,(float)fmod(now,1000),1},{e.x,e.y,e.z,zoom*fit},{cosf(v->lean),sinf(v->lean),v->f,rise-fy+jolu},{-6.2f,8.6f,3.2f,beat},{dnEase(dnMix),105*dnTalk+fx+jolt,atomic_load(&lbGlass)?fmaxf(g.gloom,1-dnEase(dnIn)):g.gloom,g.game}};
    DenBody B[DEN_PIECES];int n=0,solid=0;for(int pass=0;pass<2;pass++){for(int i=0;i<g.n;i++){const DenPose *o=dnPose+i;if(o->alpha<.01f||(o->alpha>.98f)!=!pass)continue;const simd_float4 q=o->q.vector;B[n++]=(DenBody){simd_make_float4(o->at,DN_R),q,{g.p[i].skin,o->alpha,o->at.y,0}};}if(!pass)solid=n;}
    id<MTLCommandBuffer> cb=[dnQueue commandBuffer];if(ev&&g_ext_ev)[cb encodeWaitForEvent:g_ext_ev value:ev];
    if(dnIn==0&&dnBefore)dnHeld=dnKeep(dnBefore,cb);dnIn=fminf(1,dnIn+dt/.45f);if(dnIn>=1)dnHeld=nil;
    MTLRenderPassDescriptor *d=[MTLRenderPassDescriptor renderPassDescriptor];id<MTLTexture> out=dnOut[ticket%3];d.colorAttachments[0].texture=dnFat;d.colorAttachments[0].resolveTexture=out;d.colorAttachments[0].loadAction=MTLLoadActionDontCare;d.colorAttachments[0].storeAction=MTLStoreActionMultisampleResolve;
    d.depthAttachment.texture=dnFar;d.depthAttachment.loadAction=MTLLoadActionClear;d.depthAttachment.clearDepth=1;d.depthAttachment.storeAction=MTLStoreActionDontCare;
    id<MTLRenderCommandEncoder> c=[cb renderCommandEncoderWithDescriptor:d];[c setVertexBytes:&L length:sizeof L atIndex:0];[c setFragmentBytes:&L length:sizeof L atIndex:0];if(n){[c setVertexBytes:B length:sizeof(DenBody)*n atIndex:1];[c setFragmentBytes:B length:sizeof(DenBody)*n atIndex:1];}
    [c setDepthStencilState:dnLoose];[c setRenderPipelineState:dnPipe[DN_BACK]];[c setFragmentTexture:dnBack[dnMoodA]?:dnBack[0] atIndex:0];[c setFragmentTexture:dnBack[dnMoodB]?:dnBack[0] atIndex:1];[c setFragmentTexture:dnLife atIndex:2];[c drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    if(g.cards){id<MTLBuffer> cards=[g_dev newBufferWithBytes:g.card length:sizeof(DenCard)*g.cards options:0];[c setRenderPipelineState:dnPipe[DN_CARD]];[c setVertexBuffer:cards offset:0 atIndex:1];[c setFragmentBuffer:cards offset:0 atIndex:1];[c setFragmentTexture:dnSheet atIndex:0];[c setFragmentTexture:dnBack[dnMoodB]?:dnBack[0] atIndex:1];[c drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:g.cards];}
    if(g.cups){typedef struct{simd_float4 at,water,more;float marks[10];float pad[2];}Cup;Cup q[3];int m=0;for(int pass=0;pass<2;pass++)for(int i=0;i<g.cups;i++){const DenCup *u=g.cup+i;if((i==g.top)==!pass||u->alpha<.01f)continue;q[m++]=(Cup){{u->x,u->y,u->size,u->lean},{u->level,u->full,u->wave,u->marks},{u->alpha,u->glow,0,0}};memcpy(q[m-1].marks,u->mark,sizeof u->mark);}   // 拿着的那只画在最上面
        const int last=m&&g.top>=0;[c setFragmentTexture:dnSheet atIndex:0];[c setFragmentBytes:CUP_R length:sizeof CUP_R atIndex:2];[c setFragmentTexture:dnBack[dnMoodB]?:dnBack[0] atIndex:1];
        void(^jet)(float)=^(float low){if(g.stream[0]<=0)return;float J[6];memcpy(J,g.stream,sizeof J);J[5]=low;[c setRenderPipelineState:dnPipe[DN_JET]];[c setVertexBytes:J length:sizeof J atIndex:1];[c setFragmentBytes:J length:sizeof J atIndex:1];[c drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];};jet(1e6);   // 水柱先画一遍（杯壁、金口前沿在它前头），口沿以上再补一遍
        for(int half=0;half<2;half++){const int from=half?m-last:0,many=half?last:m-last;if(many>0){[c setRenderPipelineState:dnPipe[DN_CUP]];[c setVertexBytes:q+from length:sizeof(Cup)*many atIndex:1];[c setFragmentBytes:q+from length:sizeof(Cup)*many atIndex:1];[c drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:many];}
            if(!half)jet(g.stream[5]);}}
    if(n&&dnFace){[c setRenderPipelineState:dnPipe[DN_SHADE]];[c drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:n];
        [c setDepthStencilState:dnSolid];[c setRenderPipelineState:dnPipe[DN_COIN]];[c setVertexBuffer:dnMesh offset:0 atIndex:2];[c setFragmentTexture:dnFace atIndex:0];(void)solid;[c drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:dnIndex.length/2 indexType:MTLIndexTypeUInt16 indexBuffer:dnIndex indexBufferOffset:0 instanceCount:n];}
    [c setDepthStencilState:dnLoose];[c setRenderPipelineState:dnPipe[DN_OVER]];[c setFragmentTexture:src atIndex:0];if(!g.solo&&dnSaid>1)[c drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
    if(dnPageK>0&&dnPage){L.size.w=dnEase(dnPageK);[c setFragmentBytes:&L length:sizeof L atIndex:0];[c setRenderPipelineState:dnPipe[DN_FADE]];[c setFragmentTexture:dnPage atIndex:0];[c drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];}   // 标题、按键、小牌：和场景同一趟画，不另叠一遍
    if(dnHeld){L.size.w=1-dnEase(dnIn);[c setFragmentBytes:&L length:sizeof L atIndex:0];[c setRenderPipelineState:dnPipe[DN_FADE]];[c setFragmentTexture:dnHeld atIndex:0];[c drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];}
    [c endEncoding];static _Atomic int spent;[cb addCompletedHandler:^(id<MTLCommandBuffer> b){if(b.error)MLOG("[小游戏] 画错 %s",b.error.description.UTF8String);atomic_fetch_add(&spent,(int)((b.GPUEndTime-b.GPUStartTime)*1e6));}];[cb commit];
    static float cpu;static int frames;cpu+=(now_ns()*1e-9-now)*1e3;if(++frames==300){MLOG("[小游戏] 每帧 显卡 %.2f 毫秒，处理器 %.2f 毫秒",atomic_exchange(&spent,0)/3e5,cpu/300);frames=0;cpu=0;}
    dnBefore=out;return out;
}
// 散场：最后一帧留着，在新画面上慢慢淡掉。平时只记住刚上屏的是哪一张，进场时从它化过来
static id<MTLTexture> den_leave(id<MTLTexture> src,uint64_t ticket){
    const int on=atomic_load(&denOn);if(on==1)return src;const int late=now_ns()*1e-9-dnClock>.5;if(on==2&&(!dnGame||!dnBefore||dnIn<=0||late)){dnDrop();atomic_compare_exchange_strong(&denOn,&(int){2},0);}
    if(atomic_load(&denOn)!=2){dnBefore=src;return src;}
    float dt;dnNow(&dt);id<MTLCommandBuffer> cb=[dnQueue commandBuffer];if(!dnHeld||dnIn>=1)dnHeld=dnKeep(dnBefore,cb),dnIn=.999f;dnIn-=dt/.5f;if(dnIn<=0){[cb commit];dnDrop();dnBefore=src;atomic_compare_exchange_strong(&denOn,&(int){2},0);return src;}
    dnCanvas(src.width,src.height);DenLook L={{src.width,src.height,0,1}};MTLRenderPassDescriptor *d=[MTLRenderPassDescriptor renderPassDescriptor];id<MTLTexture> out=dnOut[ticket%3];d.colorAttachments[0].texture=dnFat;d.colorAttachments[0].resolveTexture=out;d.colorAttachments[0].loadAction=MTLLoadActionClear;d.colorAttachments[0].storeAction=MTLStoreActionMultisampleResolve;d.depthAttachment.texture=dnFar;d.depthAttachment.storeAction=MTLStoreActionDontCare;
    id<MTLRenderCommandEncoder> c=[cb renderCommandEncoderWithDescriptor:d];[c setRenderPipelineState:dnPipe[DN_FADE]];[c setDepthStencilState:dnLoose];for(int i=0;i<2;i++){L.size.w=i?dnEase(dnIn):1;[c setVertexBytes:&L length:sizeof L atIndex:0];[c setFragmentBytes:&L length:sizeof L atIndex:0];[c setFragmentTexture:i?dnHeld:src atIndex:0];[c drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];}
    [c endEncoding];[cb commit];[cb waitUntilCompleted];return out;
}
