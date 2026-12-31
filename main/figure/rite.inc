// 换船首像那一幕，实时画。编进 town.m；着色在 rite.metal，时刻表就是 riteTime 和下面各段里的秒数。
#import <AVFoundation/AVFoundation.h>
#include <limits.h>
#include <simd/simd.h>
#include "carved.h"
#include "rite.h"
#include "../pack/pack.h"
#define RITE_MAIN "../../towns/.."                                  // main 目录，从城镇运行的地方算
enum { RITE_SEAT=36, RITE_FREE=58 };                                // 十分之几秒：落位、松开吊索
typedef struct { simd_float4x4 view,sun,move; simd_float4 eye,light,box,warm,cool,low; simd_float2 size; float time,glint; } RiteStage;
typedef struct { simd_float4 foot,right,frame; float tone; } RiteMan;
typedef struct { simd_float4 at,rgb; } RitePuff;
@interface RiteClip : NSObject { @public AVAssetReader *read; AVAssetReaderTrackOutput *out; id<MTLTexture> page; int at; }
@end
@implementation RiteClip
@end
static struct {
    _Atomic int on,ready;_Atomic uint64_t begun;int ship,kind,serial;CarvedMount m;simd_float3 tie[2];float man,wide;           // man：一人多高（船身坐标）；wide：干活那一段船壳往外鼓出多少
    __strong id<MTLRenderPipelineState> wood,cast,back,men,puff;__strong id<MTLComputePipelineState> out;__strong id<MTLDepthStencilState> write,test;
    __strong id<MTLBuffer> hullV,hullI,figV,figI;__strong id<MTLTexture> shade,sky,castMap,colour,depth,plain,done[3];__strong RiteClip *clip[2][2];__strong AVAudioPlayer *voice;
} rite;
// 先解成真路径：NSURL 会把 towns/.. 按字面约掉，而 towns 可能是个链接
static NSURL *riteArt(const char *name){char at[1024],real[PATH_MAX];snprintf(at,sizeof at,RITE_MAIN"/figure/art/%s",name);return [NSURL fileURLWithPath:@(realpath(at,real)?real:at)];}
static id<MTLTexture> riteSky(const char *name){char at[1024];snprintf(at,sizeof at,RITE_MAIN"/figure/art/%s",name);return pack_texture(g_dev,at);}
static const char *const riteClips[2][2]={{"hands.mov","handsrest.mov"},{"mallet.mov","malletrest.mov"}};      // 干活、歇手
static const char *const riteLand[10]={[2]="me_",[3]="af_",[4]="in_",[5]="sea_",[6]="cn_",[7]="kr_",[8]="jp_"};      // 哪一地用哪一对船匠，片名的前缀；空着的、片子不在的用欧洲那一对。两记木槌各套都对在同一格（界面/船首像/工匠/收.py）
static const double riteCue[2][2]={{.75,.75+72/24.},{3.45,3.45+106/24.}};      // 从第几秒起演
static float ramp3(double t,double a,double b){double x=MAX(0,MIN(1,(t-a)/(b-a)));return x*x*(3-2*x);}
static simd_float3 riteOn(float x,float y,float z){const float a=rite.m.lean*.0174533f,c=cosf(a),s=sinf(a),k=rite.m.size;return simd_make_float3(rite.m.x+k*(x*c+y*s),rite.m.y+k*(y*c-x*s),k*z);}      // 雕像自己的坐标 → 船身坐标（落好位以后）
// 船头那一截静止的木作：帆、桁、炮、舱里的东西都不要
static int riteHull(int ship){
    Pack box;char at[1024];snprintf(at,sizeof at,RITE_MAIN"/model/%s.pack",carvedHulls[ship].mesh);if(!pack_open(&box,at))return 0;
    size_t nv=0,ni=0,nj=0;uint32_t *v=pack_take(&box,1,&nv),*ix=pack_take(&box,2,&ni);void *j=pack_take(&box,3,&nj);pack_close(&box);int ok=0;
    if(v&&ix&&j){
        const simd_float3 seat=riteOn(-.47f,.16f,0);const float M=1/carvedHulls[ship].metre;rite.wide=0;
        NSArray *rows=[NSJSONSerialization JSONObjectWithData:pack_data(j,nj) options:0 error:nil];uint32_t *to=malloc(ni),n=0;
        for(NSArray *r in rows){
            NSString *g=r[0];if([g hasPrefix:@"Armor "]||[g hasPrefix:@"Battery "]||[g hasPrefix:@"Ports "]||[g hasPrefix:@"HoldC "]||[g hasPrefix:@"Trade deck "]||[g hasPrefix:@"11 Watch"]||[g hasPrefix:@"Caravel Figure "]||(ship>37&&[g hasPrefix:@"Caravel Legend figure 0"])||[g hasPrefix:@"Caravel Clad "]||[g hasPrefix:@"Caravel Cargo "]||[g hasPrefix:@"Caravel Rebates "]||[g hasPrefix:@"Caravel Course "]||[g hasPrefix:@"Caravel Upper "]||[g hasPrefix:@"Caravel Haul "])continue;
            if([r[4] intValue]>=0||!([r[1] intValue]&1))continue;const uint32_t a=[r[2] unsignedIntValue],b=a+[r[3] unsignedIntValue];const int gear=[g hasPrefix:@"Caravel Standing gear "];
            for(uint32_t t=a;t+2<b&&(t+3)*4ul<=ni;t+=3){
                const uint32_t *p=v+6*ix[t];const uint32_t mat=p[3]>>24&15,joint=p[3]>>28;float x;memcpy(&x,p,4);if(x<3||(mat>=4&&mat<=8)||(joint&&!gear)||bow_stay(ship,(const float*)(v+6*ix[t]),(const float*)(v+6*ix[t+1]),(const float*)(v+6*ix[t+2])))continue;
                memcpy(to+n,ix+t,12);n+=3;
                for(int c=0;c<3;c++){const float *q=(const float*)(v+6*ix[t+c]);if(q[0]>seat.x-1.7f*M&&q[0]<seat.x+.2f*M&&q[1]>seat.y-.7f*M&&q[1]<seat.y+1.1f*M)rite.wide=MAX(rite.wide,-q[2]);}
            }
        }
        if(n){rite.hullV=[g_dev newBufferWithBytes:v length:nv options:MTLResourceStorageModeShared];rite.hullI=[g_dev newBufferWithBytes:to length:n*4ul options:MTLResourceStorageModeShared];ok=1;}
        free(to);
    }else pack_drop(j);
    pack_drop(v);pack_drop(ix);
    if(carvedHulls[ship].shade>=100)snprintf(at,sizeof at,RITE_MAIN"/model/%s_ao.pack",carvedHulls[ship].mesh);else snprintf(at,sizeof at,RITE_MAIN"/model/ao%d.pack",carvedHulls[ship].shade);rite.shade=nil;
    if(pack_open(&box,at)){size_t n=0;void *a=pack_take(&box,1,&n);pack_close(&box);if(a&&n==256*128*96){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:256 height:128 mipmapped:NO];d.textureType=MTLTextureType3D;d.depth=96;d.usage=MTLTextureUsageShaderRead;rite.shade=[g_dev newTextureWithDescriptor:d];[rite.shade replaceRegion:MTLRegionMake3D(0,0,0,256,128,96) mipmapLevel:0 slice:0 withBytes:a bytesPerRow:256 bytesPerImage:256*128];}pack_drop(a);}
    return ok;
}
static id<MTLTexture> riteTex(int w,int h,MTLPixelFormat f,int many,int mips,MTLTextureUsage use){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:w height:h mipmapped:mips];d.storageMode=MTLStorageModePrivate;d.usage=use;if(many>1){d.textureType=MTLTextureType2DMultisample;d.sampleCount=many;d.storageMode=MTLStorageModeMemoryless;}return [g_dev newTextureWithDescriptor:d];}
// 吊索勒在哪：上下各一道，挑那个高度上身子最鼓的地方；太靠前的不要，免得勒在喙上、手上
static void riteTies(int kind){
    CarvedWood w;static const float at[2]={.70f,.32f};rite.tie[0]=simd_make_float3(.02f,.70f,.085f);rite.tie[1]=simd_make_float3(-.27f,.30f,.13f);if(!carved_stand(&w,RITE_MAIN,kind,1,(CarvedMount){0,0,0,1}))return;
    float top=0,back=9;for(uint32_t i=0;i<w.nv;i++)top=MAX(top,w.v[i].y),back=MIN(back,w.v[i].x);
    for(int k=0;k<2;k++){float best=0;for(uint32_t i=0;i<w.nv;i++){const CarvedSkin *v=w.v+i;if(fabsf(v->y-at[k]*top)<.05f*top&&v->x<back+.62f&&fabsf(v->z)>best){best=fabsf(v->z);rite.tie[k]=simd_make_float3(v->x,v->y,best);}}rite.tie[k].z=best+.004f;}
    carved_free(&w);
}
static int ritePipes(void){
    if(rite.wood)return 1;NSError *e=nil;id<MTLLibrary> l=town_lib("rite",&e);if(!l){LOG("[船首像] 着色器 %s",e.localizedDescription.UTF8String);return 0;}
    id<MTLRenderPipelineState> (^pipe)(NSString*,NSString*,int)=^id<MTLRenderPipelineState>(NSString *v,NSString *f,int over){
        MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[l newFunctionWithName:v];if(f)d.fragmentFunction=[l newFunctionWithName:f];d.depthAttachmentPixelFormat=f?MTLPixelFormatDepth32Float:MTLPixelFormatDepth16Unorm;      // 影子图 16 位：32 位的 A12 到 A16 的显卡不会平滑着比，还省一半
        if(f){d.rasterSampleCount=4;MTLRenderPipelineColorAttachmentDescriptor *c=d.colorAttachments[0];c.pixelFormat=MTLPixelFormatRGBA16Float;if(over){c.blendingEnabled=YES;c.sourceRGBBlendFactor=MTLBlendFactorOne;c.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;c.sourceAlphaBlendFactor=MTLBlendFactorOne;c.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;}}
        NSError *x=nil;id p=[g_dev newRenderPipelineStateWithDescriptor:d error:&x];if(!p)LOG("[船首像] %s",x.localizedDescription.UTF8String);return p;};
    rite.cast=pipe(@"riteCastV",nil,0);rite.back=pipe(@"ritePaneV",@"riteBackF",0);rite.men=pipe(@"riteManV",@"riteManF",1);rite.puff=pipe(@"ritePuffV",@"ritePuffF",1);rite.out=town_pipe(l,@"riteOut",&e);
    MTLDepthStencilDescriptor *z=[MTLDepthStencilDescriptor new];z.depthCompareFunction=MTLCompareFunctionLess;z.depthWriteEnabled=YES;rite.write=[g_dev newDepthStencilStateWithDescriptor:z];z.depthWriteEnabled=NO;rite.test=[g_dev newDepthStencilStateWithDescriptor:z];
    rite.wood=pipe(@"riteV",@"riteF",0);return rite.wood&&rite.cast&&rite.back&&rite.men&&rite.puff&&rite.out;
}
static RiteClip *riteFilm(const char *name){
    AVURLAsset *a=[AVURLAsset URLAssetWithURL:riteArt(name) options:nil];
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    AVAssetTrack *t=[a tracksWithMediaType:AVMediaTypeVideo].firstObject;
#pragma clang diagnostic pop
    if(!t)return nil;RiteClip *c=[RiteClip new];c->at=-1;c->read=[AVAssetReader assetReaderWithAsset:a error:nil];c->out=[AVAssetReaderTrackOutput assetReaderTrackOutputWithTrack:t outputSettings:@{(id)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA)}];c->out.alwaysCopiesSampleData=NO;[c->read addOutput:c->out];
    return [c->read startReading]?c:nil;
}
static void riteTurn(RiteClip *c,int want){                          // 往后读到第 want 格；到头就停在最后一格
    CMSampleBufferRef last=NULL;while(c&&c->at<want){CMSampleBufferRef s=[c->out copyNextSampleBuffer];if(!s)break;if(last)CFRelease(last);last=s;c->at++;}
    if(!last)return;CVPixelBufferRef p=CMSampleBufferGetImageBuffer(last);if(p){
        CVPixelBufferLockBaseAddress(p,kCVPixelBufferLock_ReadOnly);const size_t w=CVPixelBufferGetWidth(p),h=CVPixelBufferGetHeight(p);
        MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:NO];d.usage=MTLTextureUsageShaderRead;c->page=[g_dev newTextureWithDescriptor:d];      // 上一格可能还在画，每格一张新的
        [c->page replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:CVPixelBufferGetBaseAddress(p) bytesPerRow:CVPixelBufferGetBytesPerRow(p)];CVPixelBufferUnlockBaseAddress(p,kCVPixelBufferLock_ReadOnly);}
    CFRelease(last);
}
static dispatch_queue_t riteDesk(void){static dispatch_queue_t q;static dispatch_once_t o;dispatch_once(&o,^{q=dispatch_queue_create("船首像",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INITIATED,0));});return q;}
static dispatch_semaphore_t riteGate(void){static dispatch_semaphore_t s;static dispatch_once_t o;dispatch_once(&o,^{s=dispatch_semaphore_create(1);});return s;}      // 收场放东西，和正在画的那一帧错开。两幕共用
int rite_has(int ship,int kind){return ship>=0&&ship<CARVED_SHIPS&&kind>=0&&kind<CARVED_KINDS&&carvedHulls[ship].mesh&&carvedMounts[kind][ship].size>0;}
void rite_open(int ship,int kind,int land){
    if(!rite_has(ship,kind))return;atomic_store(&rite.ready,0);atomic_store(&rite.begun,0);atomic_store(&rite.on,1);
    dispatch_async(riteDesk(),^{@autoreleasepool{
        rite.ship=ship;rite.kind=kind;rite.m=carvedMounts[kind][ship];rite.man=1.72f/carvedHulls[ship].metre;CarvedWood w;const char *bad=!ritePipes()?"着色器":!riteHull(ship)?"船模":!carved_stand(&w,RITE_MAIN,kind,0,rite.m)?"雕像":NULL;int ok=!bad;
        if(ok){riteTies(kind);rite.figV=[g_dev newBufferWithBytes:w.v length:w.nv*sizeof *w.v options:MTLResourceStorageModeShared];rite.figI=[g_dev newBufferWithBytes:w.i length:w.ni*4ul options:MTLResourceStorageModeShared];carved_free(&w);}
        if(ok&&!(rite.sky=riteSky("bay.pack")))ok=0,bad="背景";
        for(int i=0;i<2;i++){                                       // 一个人的两段要么都是当地的，要么都不是
            const char *own=land>=0&&land<10?riteLand[land]:NULL;if(own)for(int k=0;k<2;k++){char f[40];snprintf(f,sizeof f,"%s%s",own,riteClips[i][k]);rite.clip[i][k]=riteFilm(f);}
            const int native=own&&rite.clip[i][0]&&rite.clip[i][1];if(!native)for(int k=0;k<2;k++)rite.clip[i][k]=riteFilm(riteClips[i][k]);
            for(int k=0;k<2;k++)riteTurn(rite.clip[i][k],0);if(!i)LOG("[船首像] 第 %d 地，船匠 %s",land,native?own:"欧洲");
        }
        rite.voice=[[AVAudioPlayer alloc] initWithContentsOfURL:riteArt("rite.m4a") error:nil];[rite.voice prepareToPlay];
        if(!ok)LOG("[船首像] 船型 %d 像 %d：%s读不出来，这一幕不演",ship,kind,bad);atomic_store(&rite.ready,ok?1:-1);
    }});
}
static void riteSound(AVAudioPlayer *p){p.volume=getenv("SILENT")?0:coreAir.loud/1000.f;[p play];}      // 跟着日记页的“音效”；得到宝物那一幕也用
double rite_clock(void){const int r=atomic_load(&rite.ready);const uint64_t b=atomic_load(&rite.begun);return r<0?RITE_END:!r||!b?-1:(now_ns()-b)/1e9;}
void rite_close(void){
    atomic_store(&rite.on,0);atomic_store(&rite.ready,0);
    dispatch_async(riteDesk(),^{if(atomic_load(&rite.on))return;dispatch_semaphore_wait(riteGate(),DISPATCH_TIME_FOREVER);[rite.voice setVolume:0 fadeDuration:.25];rite.voice=nil;for(int k=0;k<4;k++){RiteClip *c=rite.clip[k/2][k%2];if(c)[c->read cancelReading];rite.clip[k/2][k%2]=nil;}rite.hullV=rite.hullI=rite.figV=rite.figI=nil;rite.shade=rite.sky=rite.castMap=rite.colour=rite.depth=rite.plain=nil;rite.done[0]=rite.done[1]=rite.done[2]=nil;dispatch_semaphore_signal(riteGate());});
}
// ---------- 每帧现搭的小东西：脚手架、绳子、滑车 ----------
typedef struct { CarvedSkin *v; uint32_t n; } RiteKit;
enum { RITE_KIT=9000 };
static void kitTri(RiteKit *k,simd_float3 a,simd_float3 b,simd_float3 c,uint32_t s){if(k->n+3>RITE_KIT)return;simd_float3 p[3]={a,b,c};for(int i=0;i<3;i++)k->v[k->n++]=(CarvedSkin){p[i].x,p[i].y,p[i].z,s,0,0};}
static void kitBox(RiteKit *k,simd_float3 c,simd_float3 h,uint32_t s){simd_float3 p[8];for(int i=0;i<8;i++)p[i]=c+h*simd_make_float3(i&1?1:-1,i&2?1:-1,i&4?1:-1);static const uint8_t f[6][4]={{0,1,3,2},{4,5,7,6},{0,1,5,4},{2,3,7,6},{0,2,6,4},{1,3,7,5}};for(int i=0;i<6;i++){kitTri(k,p[f[i][0]],p[f[i][1]],p[f[i][2]],s);kitTri(k,p[f[i][0]],p[f[i][2]],p[f[i][3]],s);}}
static void kitRope(RiteKit *k,simd_float3 a,simd_float3 b,float r,float sag,uint32_t s){      // sag：中间垂下多少
    enum{N=8,M=7};simd_float3 last[M];const simd_float3 d=simd_normalize(b-a),u=simd_normalize(simd_cross(d,fabsf(d.y)>.9f?simd_make_float3(1,0,0):simd_make_float3(0,1,0))),w=simd_cross(d,u);
    for(int i=0;i<=N;i++){const float t=i/(float)N;simd_float3 c=a+(b-a)*t;c.y-=sag*4*t*(1-t);simd_float3 now[M];for(int j=0;j<M;j++){const float q=j*6.2831853f/M;now[j]=c+(u*cosf(q)+w*sinf(q))*r;}if(i)for(int j=0;j<M;j++){const int e=(j+1)%M;kitTri(k,last[j],last[e],now[e],s);kitTri(k,last[j],now[e],now[j],s);}memcpy(last,now,sizeof last);}
}
static void kitTurn(RiteKit *k,simd_float3 at,float z,const float (*p)[2],int n,float flat,uint32_t s){      // 车出来的件：一圈圈的高和半径，flat 压扁
    enum{M=12};for(int i=1;i<n;i++)for(int j=0;j<M;j++){simd_float3 q[4];for(int c=0;c<4;c++){const float *w=p[i-1+c/2],a=((j+(c&1))%M)*6.2831853f/M;q[c]=at+z*simd_make_float3(w[1]*cosf(a),w[0],w[1]*flat*sinf(a));}kitTri(k,q[0],q[1],q[3],s);kitTri(k,q[0],q[3],q[2],s);}
}
static simd_float4x4 riteRows(simd_float4 a,simd_float4 b,simd_float4 c,simd_float4 d){return simd_transpose(simd_matrix(a,b,c,d));}
static float riteRnd(int i,int j){float x=sinf(i*127.1f+j*311.7f)*43758.5453f;return x-floorf(x);}
// 这一刻雕像离落好的位置差多少：从船侧高处放下来，再横着推到斜桅底下
static simd_float3 riteHang(double t,float *swing){
    const float k=rite.m.size,down=ramp3(t,.5,2.75),in=ramp3(t,2.55,RITE_SEAT/10.);*swing=.085f*(1-in)*sinf(t*2.3f+.6f)*(1.15f-down*.7f);const float hit=t>RITE_SEAT/10.?.012f*expf(-(t-RITE_SEAT/10.)*9)*sinf((t-RITE_SEAT/10.)*46):0;
    return simd_make_float3(k*(.42f*(1-in)+.10f*(1-down)+hit),k*(1.75f*(1-down)+.05f*(1-in)),-k*.72f*(1-in));
}
static id<MTLTexture> riteUnder(id<MTLTexture> src,uint64_t ev,uint64_t ticket){
    if(!atomic_load(&rite.on)||atomic_load(&rite.ready)!=1)return src;dispatch_semaphore_wait(riteGate(),DISPATCH_TIME_FOREVER);if(!rite.sky){dispatch_semaphore_signal(riteGate());return src;}
    static id<MTLCommandQueue> queue;if(!queue)queue=[g_dev newCommandQueue];const int W=(int)src.width,H=(int)src.height;
    if(!atomic_load(&rite.begun)){atomic_store(&rite.begun,now_ns());dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{riteSound(rite.voice);});}
    if(!rite.castMap)rite.castMap=riteTex(2048,2048,MTLPixelFormatDepth16Unorm,1,0,MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead);
    if(rite.plain.width!=W||rite.plain.height!=H){rite.plain=riteTex(W,H,MTLPixelFormatRGBA16Float,1,1,MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead);rite.colour=riteTex(W,H,MTLPixelFormatRGBA16Float,4,0,MTLTextureUsageRenderTarget);rite.depth=riteTex(W,H,MTLPixelFormatDepth32Float,4,0,MTLTextureUsageRenderTarget);for(int i=0;i<3;i++)rite.done[i]=riteTex(W,H,MTLPixelFormatRGBA8Unorm,1,0,MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite);}
    const double t=(now_ns()-atomic_load(&rite.begun))/1e9;const float K=rite.m.size,U=rite.man,end=ramp3(t,5.4,8.2),side=-MAX(K*.30f+U*.52f,rite.wide+U*.40f),near_=MAX(0,MIN(1,(-side/K-.5f)/.24f));      // side：脚手架离船中线多远；near_：人站得离镜头近，镜头少转一点，免得挡住像
    RiteStage s={0};
    // 镜头：从侧前方看吊装，收工时转到更前、更低、更近
    const simd_float3 mid=riteOn(.03f,.50f,0);const float az=(17+(23-24*near_)*end+(1-near_)*(float)t/4)*.0174533f,el=(-1.f-7.f*end)*.0174533f,tall=K*(2.75f-.42f*ramp3(t,0,4.5)-(.62f-.50f*near_)*end),tilt=tanf((14-6*near_)*.0174533f),D=tall*.5f/tilt;
    const simd_float3 right=simd_make_float3(-cosf(az),0,-sinf(az));float jolt=0;static const double blow[]={RITE_SEAT/10.,RITE_BLOWS};for(int i=0;i<3;i++)if(t>blow[i])jolt+=(i?.010f:.016f)*expf(-(t-blow[i])*8)*sinf((t-blow[i])*52);
    simd_float3 aim=mid+right*(-K*(.02f+(.36f+.17f*near_)*end))+simd_make_float3(0,K*(.10f-.06f*end)+K*jolt,0),eye=aim+D*simd_make_float3(sinf(az)*cosf(el),sinf(el),-cosf(az)*cosf(el));
    const simd_float3 f=simd_normalize(aim-eye),r=simd_normalize(simd_cross(f,simd_make_float3(0,1,0))),u=simd_cross(r,f);const float fy=1/tilt,fx=fy*H/W,n=D*.12f,z=D*4;
    s.view=riteRows(simd_make_float4(r*fx,-simd_dot(r,eye)*fx),simd_make_float4(u*fy,-simd_dot(u,eye)*fy),simd_make_float4(f*z/(z-n),-(simd_dot(f,eye)+n)*z/(z-n)),simd_make_float4(f,-simd_dot(f,eye)));
    const simd_float3 L=simd_normalize(simd_make_float3(.62f,.62f,-.62f)),lr=simd_normalize(simd_cross(-L,simd_make_float3(0,1,0))),lu=simd_cross(lr,-L);const float span=K*2.9f,far=K*9;
    s.sun=riteRows(simd_make_float4(lr/span,-simd_dot(lr,mid)/span),simd_make_float4(lu/span,-simd_dot(lu,mid)/span),simd_make_float4(-L/(2*far),simd_dot(L,mid)/(2*far)+.5f),simd_make_float4(0,0,0,1));
    float swing;const simd_float3 off=riteHang(t,&swing),hook0=riteOn(rite.tie[0].x-.10f,rite.tie[0].y+.02f,0)+simd_make_float3(0,K*.62f,0);     // 吊着的时候绕吊钩晃
    const float cs=cosf(swing),sn=sinf(swing);s.move=riteRows(simd_make_float4(cs,-sn,0,hook0.x-(cs*hook0.x-sn*hook0.y)+off.x),simd_make_float4(sn,cs,0,hook0.y-(sn*hook0.x+cs*hook0.y)+off.y),simd_make_float4(0,0,1,off.z),simd_make_float4(0,0,0,1));
    s.eye=simd_make_float4(eye,1);s.light=simd_make_float4(L,0);s.box=simd_make_float4(rite.shade?1:0,fy,K,1);s.warm=simd_make_float4(2.15f,1.55f,.95f,0);s.cool=simd_make_float4(.46f,.56f,.74f,0);s.low=simd_make_float4(.56f,.42f,.28f,0);s.size=simd_make_float2(W,H);s.time=t;s.glint=(mid.x*.8f+mid.y*.6f)+K*(1.6f-3.2f*(float)MAX(0,MIN(1,(t-6.1)/1.7)));
    // 脚手架
    const simd_float3 seat=riteOn(-.47f,.16f,0);const float M=1/carvedHulls[rite.ship].metre,top=seat.y-.70f*M,lean=.30f*(-K*.2f-side);      // M：一米；lean：人站在前面一层，按镜头斜着看过去差多少
    const float where[2]={seat.x+K*(.60f+.46f*near_)+.50f*M+lean,seat.x+K*.03f-.97f*M+lean},x0=where[1]-1.0f*M,x1=where[0]+.95f*M;
    id<MTLBuffer> kb=[g_dev newBufferWithLength:RITE_KIT*sizeof(CarvedSkin) options:MTLResourceStorageModeShared];RiteKit k={kb.contents,0};const uint32_t oak=0x00866643,old=0x00664b31,hemp=0x03b99d6c,iron=0x09525049;const float q=U*.030f;
    for(int i=0;i<3;i++)kitBox(&k,simd_make_float3((x0+x1)/2+U*.05f*(i-1),top-q,side+U*.21f*(i-1)),simd_make_float3((x1-x0)/2+U*.06f*(i==1),q,U*.098f),i==1?old:oak);
    for(int i=0;i<3;i++){const float x=x0+(x1-x0)*(.08f+.42f*i);kitBox(&k,simd_make_float3(x,top-q*2-U*.045f,side+U*.08f),simd_make_float3(U*.045f,U*.045f,U*.62f),old);for(int e=-1;e<2;e+=2)kitBox(&k,simd_make_float3(x+U*.06f,top-U*(e>0?2.6f:3.1f),side+e*U*.40f),simd_make_float3(U*.042f,U*(e>0?2.6f:3.25f),U*.042f),oak);}
    kitBox(&k,simd_make_float3((x0+x1)/2,top-U*.95f,side-U*.46f),simd_make_float3((x1-x0)/2,U*.05f,U*.022f),oak);
    // 吊索：落位以后还绷着，打完木钉才松开收走
    const double loose=t-RITE_FREE/10.;const float up=loose>0?K*(.35f*loose+1.1f*loose*loose):0;if(up<K*5){
        const simd_float3 h=hook0+off+simd_make_float3(0,up,-K*.34f);const float rr=MAX(U*.020f,K*.0065f);
        for(int i=0;i<2;i++)for(int e=-1;e<2;e+=2){const simd_float4 a=simd_mul(s.move,simd_make_float4(riteOn(rite.tie[i].x,rite.tie[i].y,e*rite.tie[i].z),1));if(loose<=0)kitRope(&k,h,a.xyz,rr,0,hemp);else kitRope(&k,h,h+simd_make_float3(K*.05f*e+K*.04f*i,-K*(.42f+.1f*i),K*.03f*e),rr,0,hemp);}
        if(loose<=0)for(int i=0;i<2;i++){simd_float3 a=simd_mul(s.move,simd_make_float4(riteOn(rite.tie[i].x,rite.tie[i].y,-rite.tie[i].z),1)).xyz,b=simd_mul(s.move,simd_make_float4(riteOn(rite.tie[i].x,rite.tie[i].y,rite.tie[i].z),1)).xyz;kitRope(&k,a,b,rr*1.15f,-K*.05f,hemp);}
        static const float hk[][2]={{0,.004f},{.012f,.014f},{.05f,.010f},{.075f,.016f},{.09f,.006f}},bk[][2]={{.085f,.012f},{.10f,.034f},{.135f,.046f},{.185f,.046f},{.22f,.034f},{.235f,.012f}};kitTurn(&k,h,K,hk,5,1,iron);kitTurn(&k,h,K,bk,6,.62f,old);kitTurn(&k,h+simd_make_float3(0,K*.156f,0),K,(const float[][2]){{0,.049f},{.010f,.049f}},2,.68f,iron);
        for(int e=-1;e<2;e+=2)kitRope(&k,h+simd_make_float3(e*K*.035f,K*.22f,0),h+simd_make_float3(e*K*.03f,K*6,0),rr,0,hemp);
    }
    // 尘土、木屑
    RitePuff puff[96];int np=0;const simd_float3 peg=seat+simd_make_float3(K*.02f,0,-K*.15f);
    for(int b=0;b<3;b++){const float a=t-blow[b];if(a<=0||a>1.5f)continue;for(int i=0;i<30;i++){const float g=6.2831853f*riteRnd(i,b),v=.25f+.75f*riteRnd(i,b+7);const int chip=b&&i%2;const simd_float3 d=simd_make_float3(cosf(g)*v,sinf(g)*v*.7f+.35f,-.5f*riteRnd(i,b+13));const float go=chip?a:(1-expf(-a*3))/3*1.4f;
        const simd_float3 p=peg+d*K*(chip?.42f:.30f)*go+simd_make_float3(0,chip?-K*.75f*a*a:0,0);const float fade=chip?MAX(0,1-a/.9f):.30f*powf(1-a/1.5f,1.6f);puff[np++]=(RitePuff){simd_make_float4(p,K*(chip?.006f+.006f*riteRnd(i,3):.03f+.10f*a)),simd_make_float4(chip?simd_make_float3(.86f,.62f,.34f):simd_make_float3(.80f,.70f,.55f),fade)};}}
    // 工匠
    RiteMan men[2];RiteClip *who[2];const float px=M/357.7f;
    for(int i=0;i<2;i++){const int rest=t>=riteCue[i][1]&&rite.clip[i][1];who[i]=rite.clip[i][rest];riteTurn(who[i],MAX(0,(int)((t-riteCue[i][rest])*24)));const float z=who[i]&&who[i]->page?788.f/who[i]->page.height:1,wide=who[i]&&who[i]->page?who[i]->page.width*z:640;men[i]=(RiteMan){simd_make_float4(where[i],top,side+U*(i?.02f:-.06f),1),simd_make_float4(right*px*z,px*z),simd_make_float4(wide,788,753.8f,418.5f)/z,1};}
    id<MTLCommandBuffer> cb=[queue commandBuffer];if(ev&&g_ext_ev)[cb encodeWaitForEvent:g_ext_ev value:ev];int zero=0,one=1;
    MTLRenderPassDescriptor *p=[MTLRenderPassDescriptor new];p.depthAttachment.texture=rite.castMap;p.depthAttachment.loadAction=MTLLoadActionClear;p.depthAttachment.clearDepth=1;p.depthAttachment.storeAction=MTLStoreActionStore;
    for(int pass=0;pass<2;pass++){
        id<MTLRenderCommandEncoder> e;
        if(!pass){e=[cb renderCommandEncoderWithDescriptor:p];[e setRenderPipelineState:rite.cast];}
        else{
            p=[MTLRenderPassDescriptor new];MTLRenderPassColorAttachmentDescriptor *c=p.colorAttachments[0];c.texture=rite.colour;c.resolveTexture=rite.plain;c.loadAction=MTLLoadActionDontCare;c.storeAction=MTLStoreActionMultisampleResolve;p.depthAttachment.texture=rite.depth;p.depthAttachment.loadAction=MTLLoadActionClear;p.depthAttachment.clearDepth=1;p.depthAttachment.storeAction=MTLStoreActionDontCare;
            e=[cb renderCommandEncoderWithDescriptor:p];const float back[4]={-.06f+.05f*end+.004f*(float)t,.035f+.05f*end,1.24f+.05f*end,(float)W/H};[e setRenderPipelineState:rite.back];[e setFragmentBytes:back length:16 atIndex:0];[e setFragmentTexture:rite.sky atIndex:0];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            [e setRenderPipelineState:rite.wood];[e setFragmentBytes:&s length:sizeof s atIndex:1];[e setFragmentTexture:rite.castMap atIndex:0];[e setFragmentTexture:rite.shade atIndex:1];
        }
        [e setDepthStencilState:rite.write];[e setVertexBytes:&s length:sizeof s atIndex:1];
        [e setVertexBytes:&zero length:4 atIndex:2];[e setVertexBuffer:rite.hullV offset:0 atIndex:0];[e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:rite.hullI.length/4 indexType:MTLIndexTypeUInt32 indexBuffer:rite.hullI indexBufferOffset:0];
        if(pass){RiteStage flat=s;flat.box.x=0;[e setFragmentBytes:&flat length:sizeof flat atIndex:1];}[e setVertexBuffer:kb offset:0 atIndex:0];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:k.n];
        [e setVertexBytes:&one length:4 atIndex:2];[e setVertexBuffer:rite.figV offset:0 atIndex:0];[e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:rite.figI.length/4 indexType:MTLIndexTypeUInt32 indexBuffer:rite.figI indexBufferOffset:0];
        if(pass){
            [e setDepthStencilState:rite.test];[e setRenderPipelineState:rite.men];[e setFragmentTexture:rite.castMap atIndex:1];
            for(int i=0;i<2;i++)if(who[i]&&who[i]->page){[e setVertexBytes:&men[i] length:sizeof men[i] atIndex:2];[e setFragmentBytes:&men[i] length:sizeof men[i] atIndex:2];[e setFragmentTexture:who[i]->page atIndex:0];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];}
            if(np){[e setRenderPipelineState:rite.puff];[e setVertexBytes:puff length:np*sizeof *puff atIndex:2];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:np];}
        }
        [e endEncoding];
    }
    id<MTLBlitCommandEncoder> m=[cb blitCommandEncoder];[m generateMipmapsForTexture:rite.plain];[m endEncoding];
    id<MTLTexture> o=rite.done[ticket%3];const float last[4]={ramp3(t,0,.7)*(1-ramp3(t,RITE_END-.45,RITE_END)),ramp3(t,RITE_NAME-1.1,RITE_NAME),0,0};id<MTLComputeCommandEncoder> c=[cb computeCommandEncoder];[c setComputePipelineState:rite.out];[c setTexture:rite.plain atIndex:0];[c setTexture:o atIndex:1];[c setBytes:last length:16 atIndex:0];[c dispatchThreads:MTLSizeMake(W,H,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[c endEncoding];
    [cb commit];dispatch_semaphore_signal(riteGate());[cb waitUntilCompleted];if(cb.status!=MTLCommandBufferStatusCompleted){LOG("[船首像] %s",cb.error.localizedDescription.UTF8String);return src;}
    return o;
}
