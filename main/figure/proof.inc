// 霸者之证的两处立体场面。编进 town.m，排在 gain.inc 后面；读模型、线程、锁都用 rite.inc 那一套。着色在 proof.metal。
#include "proof.h"
#include <os/lock.h>
#define PROOF_PIX MTLPixelFormatRG11B10Float                       // 不要透明度，比十六位的省一半
typedef struct { simd_float4x4 view,sun; simd_float4 eye,lamp,day,warm,cool,low,patch,spot; simd_float2 size; float time,finish; } ProofStage;
typedef struct { simd_float4x4 move; simd_float4 matter,tint,more,mouth; } ProofThing;
typedef struct { simd_float2 shift; float zoom,wide,glow,soft; } ProofBack;
typedef struct { simd_float4 map,sea,wash,more,mid; } ProofDesk;
// 每件是什么料、摆桌上什么姿势。matter：金属、粗糙、水晶、金子只认颜色（镶了石头、涂了彩的）；lie turn：在桌上往后躺几度、转几度；big：桌上多大；nod：拿在手里时往前倾几分，字在顶上的要多倾些
static const struct { int item; float matter[4],tint[4],lie,turn,big,nod; } PROOF[]={
    {148,{.80f,.50f,0,1},{1,1,1,0},84,0,1.15f},{149,{1,.30f,0,0},{1,1,1,0},22,0,.92f},{150,{1,.27f,0,0},{1,1,1,0},0,0,.86f,.55f},{151,{0,.78f,0,0},{1,1,1,0},0,0,.90f,.38f},{152,{0,.50f,0,0},{.66f,.60f,.56f,1},68,0,.98f},{153,{.95f,.36f,0,0},{1,1,1,0},0,0,1.06f},{154,{0,.10f,1,0},{1,1,1,0},0,0,.86f},
    {181,{0,.85f,0,0},{.60f,.46f,.44f,1},0,0,.36f},{184,{0,.30f,0,0},{1,1,1,0},90,0,1.04f},{185,{0,.45f,0,0},{1,1,1,0},0,0,.42f},{180,{.95f,.26f,0,1},{1,1,1,0},90,0,.56f},{187,{1,.28f,0,1},{1,1,1,0},90,0,.62f},   // 合图用的小物
    {192,{.40f,.64f,0,0},{1,1,1,0},0,0,1.05f},{193,{1,.27f,0,0},{1,1,1,0},52,0,.90f},{194,{1,.30f,0,1},{1.12f,1.02f,.86f,.6f},0,0,1.0f},{195,{.80f,.42f,0,0},{1,1,1,0},0,0,.95f},{196,{1,.26f,0,1},{1,1,1,0},0,0,.92f},{197,{.42f,.60f,0,0},{.58f,.56f,.50f,1},0,0,.95f},{198,{1,.30f,0,1},{1,1,1,0},70,0,1.05f}};
typedef struct { simd_float4x4 move; simd_float4 size,state,part,tool,line,land; } ProofLeaf;
typedef struct { simd_float4 at,hit; } ProofPool;
typedef struct { simd_float4 foot,more; } ProofCard;
enum{ WORK_W=128, WORK_H=160 };                                     // 抹、烤、浇到哪儿的底片
static int proofKind(int item){for(int i=0;i<(int)(sizeof PROOF/sizeof *PROOF);i++)if(PROOF[i].item==item)return i;return 0;}
typedef struct { __strong id<MTLBuffer> v,i,clean; float tall,wide,deep; int item; float x,y; } ProofPiece;
static struct {
    _Atomic int on,ready;_Atomic uint64_t begun;int scene,n,steps;ProofPiece piece[8];__strong id<MTLTexture> room,map,castMap,colour,depth,plain,done[3];
    __strong id<MTLRenderPipelineState> thing,cast,back,desk,puff;__strong id<MTLComputePipelineState> out;
    os_unfair_lock lock;float rub[64][5];int nRub;float yaw,pitch,aside,hold[4],dawn;double shineAt,flashAt;int64_t sum;float bare,step;float job[64][3];int nJob;ProofSheet lay;      // 前半由写字那边递进来，锁着拿
    float yawNow,pitchNow,asideNow,holdNow[4];double last;struct{simd_float3 at,v;float age,life,big;int lump;}bit[260];int nBit;simd_float3 eye,f,r,u;float fx,fy;
    __strong id<MTLRenderPipelineState> sheet,sheetCast,pool,card;__strong id<MTLTexture> noise,lamp;__strong id<MTLTexture> plain_,was,zone,shore,work;simd_float4x4 castWas[12];int castSeen;uint8_t wet[WORK_H][WORK_W],zoneAt[WORK_H][WORK_W];float stepNow,hitAt;
} proof={.lock=OS_UNFAIR_LOCK_INIT};
#define PROOF_HOLD(...) do{os_unfair_lock_lock(&proof.lock);__VA_ARGS__;os_unfair_lock_unlock(&proof.lock);}while(0)
static int proofPipes(void){
    if(proof.desk)return 1;if(!ritePipes())return 0;NSError *e=nil;id<MTLLibrary> l=town_lib("proof",&e);if(!l){LOG("[证] 着色器 %s",e.localizedDescription.UTF8String);return 0;}
    id<MTLRenderPipelineState> (^pipe)(NSString*,NSString*,int)=^id<MTLRenderPipelineState>(NSString *v,NSString *f,int over){
        MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[l newFunctionWithName:v];if(f)d.fragmentFunction=[l newFunctionWithName:f];d.depthAttachmentPixelFormat=f&&over<2?MTLPixelFormatDepth32Float:MTLPixelFormatDepth16Unorm;
        if(f&&over<2){d.rasterSampleCount=4;MTLRenderPipelineColorAttachmentDescriptor *c=d.colorAttachments[0];c.pixelFormat=PROOF_PIX;if(over){c.blendingEnabled=YES;c.sourceRGBBlendFactor=MTLBlendFactorOne;c.sourceAlphaBlendFactor=MTLBlendFactorOne;c.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;c.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;}}
        NSError *x=nil;id p=[g_dev newRenderPipelineStateWithDescriptor:d error:&x];if(!p)LOG("[证] %s",x.localizedDescription.UTF8String);return p;};
    proof.thing=pipe(@"proofV",@"proofF",0);proof.cast=pipe(@"proofCastV",nil,0);proof.back=pipe(@"proofPaneV",@"proofBackF",0);proof.puff=pipe(@"proofPuffV",@"proofPuffF",1);proof.out=town_pipe(l,@"proofOut",&e);
    proof.sheet=pipe(@"proofSheetV",@"proofSheetF",0);proof.sheetCast=pipe(@"proofSheetV",@"proofSheetCastF",2);proof.pool=pipe(@"proofPoolV",@"proofPoolF",1);proof.card=pipe(@"proofCardV",@"proofCardF",1);if(proof.thing&&proof.cast&&proof.back&&proof.puff&&proof.out&&proof.sheet&&proof.sheetCast&&proof.pool&&proof.card)proof.desk=pipe(@"proofDeskV",@"proofDeskF",0);return proof.desk!=nil;
}
static float proofDie(int x,int y,int k){uint32_t h=(uint32_t)(x&1023)*374761393u+(uint32_t)(y&1023)*668265263u+k*2246822519u;h=(h^h>>13)*1274126177u;h^=h>>16;return (h&0xffff)/65535.f;}
static float proofLattice(float x,float y,int turn,int k){const int i=(int)floorf(x),j=(int)floorf(y);float a=x-i,b=y-j;a=a*a*(3-2*a);b=b*b*(3-2*b);
    #define D(u,v) proofDie(((i+u)%turn+turn)%turn,((j+v)%turn+turn)%turn,k)
    return (D(0,0)*(1-a)+D(1,0)*a)*(1-b)+(D(0,1)*(1-a)+D(1,1)*a)*b;
    #undef D
}
static id<MTLTexture> proofNoise(void){                             // 着色器里的杂色、龟裂：512 见方，32 格一循环。头一回用时算一次
    enum{N=512,T=32};uint8_t *b=malloc(N*N*4);dispatch_apply(N,DISPATCH_APPLY_AUTO,^(size_t y){for(int x=0;x<N;x++){const float u=x*T/(float)N,v=y*T/(float)N;const float a=proofLattice(u,v,T,1),c=.5f*proofLattice(u,v,T,2)+.3f*proofLattice(u*2,v*2,T*2,3)+.2f*proofLattice(u*4,v*4,T*4,4);
        float p=9,q=9;const int i=(int)u,j=(int)v;for(int m=-1;m<2;m++)for(int n=-1;n<2;n++){const int g=(i+n+T)%T,h=(j+m+T)%T;const float dx=i+n+proofDie(g,h,5)*.86f-u,dy=j+m+proofDie(g,h,6)*.86f-v,d=sqrtf(dx*dx+dy*dy);if(d<p){q=p;p=d;}else if(d<q)q=d;}
        uint8_t *o=b+(y*N+x)*4;o[0]=a*255;o[1]=c*255;o[2]=MIN(1,q-p)*255;o[3]=255;}});
    MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:N height:N mipmapped:YES];id<MTLTexture> t=[g_dev newTextureWithDescriptor:d];[t replaceRegion:MTLRegionMake2D(0,0,N,N) mipmapLevel:0 withBytes:b bytesPerRow:N*4];free(b);
    id<MTLCommandBuffer> m=[[g_dev newCommandQueue] commandBuffer];id<MTLBlitCommandEncoder> q=[m blitCommandEncoder];[q generateMipmapsForTexture:t];[q endEncoding];[m commit];return t;
}
static id<MTLTexture> proofPic(const char *at,int most){             // 一张现成的画，带缩小档；太大的先缩
    char p[1024],real[PATH_MAX];snprintf(p,sizeof p,RITE_MAIN"/%s",at);if(!realpath(p,real))return nil;CGImageSourceRef s=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:@(real)],NULL);CGImageRef i=s?CGImageSourceCreateImageAtIndex(s,0,NULL):NULL;if(s)CFRelease(s);if(!i)return nil;
    size_t W=CGImageGetWidth(i),H=CGImageGetHeight(i);if((int)W>most){H=H*most/W;W=most;}uint8_t *b=calloc(W*H,4);CGColorSpaceRef k=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(b,W,H,8,W*4,k,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGContextSetInterpolationQuality(c,kCGInterpolationHigh);CGContextDrawImage(c,CGRectMake(0,0,W,H),i);CGContextRelease(c);CGColorSpaceRelease(k);CGImageRelease(i);
    MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:W height:H mipmapped:YES];id<MTLTexture> t=[g_dev newTextureWithDescriptor:d];[t replaceRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0 withBytes:b bytesPerRow:W*4];free(b);
    id<MTLCommandBuffer> m=[[g_dev newCommandQueue] commandBuffer];id<MTLBlitCommandEncoder> q=[m blitCommandEncoder];[q generateMipmapsForTexture:t];[q endEncoding];[m commit];return t;
}
// 图纸要的几张：底板、合之前、可刻的地方、这一带离岸远近（128 是岸线）
void proof_lay(const ProofSheet *s){PROOF_HOLD(proof.lay=*s);}
static const char *proofSheets(const ProofSheet *s){
    char at[128];snprintf(at,sizeof at,"figure/art/relic/%d.webp",s->map);if(!(proof.plain_=proofPic(at,1024)))return "底板";snprintf(at,sizeof at,"figure/art/relic/%db.webp",s->map);if(!(proof.was=proofPic(at,1024)))proof.was=proof.plain_;snprintf(at,sizeof at,"figure/art/relic/%dm.webp",s->map);if(!(proof.zone=proofPic(at,1024)))return "可刻处";
    char p[1024],real[PATH_MAX];snprintf(p,sizeof p,RITE_MAIN"/ui/logbook/art/hunt/shore.webp");if(!realpath(p,real))return "海岸";CGImageSourceRef src=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:@(real)],NULL);CGImageRef i=src?CGImageSourceCreateImageAtIndex(src,0,NULL):NULL;if(src)CFRelease(src);if(!i)return "海岸";
    enum{W=384,H=480};const float u=s->unit*512/W;const int iw=(int)CGImageGetWidth(i),ih=(int)CGImageGetHeight(i),cw=(int)(W*u/5)+8,ch=(int)(H*u/5)+8,x0=(int)floor((s->x-W/2*u-5600)/5)-3,y0=(int)floor((s->y-H/2*u-1600)/5)-3;uint8_t *b=calloc(cw*ch,1),*o=malloc(W*H);memset(b,227,cw*ch);
    CGColorSpaceRef g=CGColorSpaceCreateDeviceGray();CGImageRef j=CGImageCreateCopyWithColorSpace(i,g);CGContextRef c=CGBitmapContextCreate(b,cw,ch,8,cw,g,(CGBitmapInfo)kCGImageAlphaNone);CGContextSetInterpolationQuality(c,kCGInterpolationNone);CGContextDrawImage(c,CGRectMake(-x0,y0+ch-ih,iw,ih),j?j:i);CGContextRelease(c);if(j)CGImageRelease(j);CGImageRelease(i);CGColorSpaceRelease(g);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){const float fx=(s->x+(x+.5f-W/2)*u-5600)/5-.5f-x0,fy=(s->y+(y+.5f-H/2)*u-1600)/5-.5f-y0;const int a=MAX(0,MIN(cw-2,(int)fx)),d=MAX(0,MIN(ch-2,(int)fy));const float q=fx-a,w=fy-d,v=(b[d*cw+a]*(1-q)+b[d*cw+a+1]*q)*(1-w)+(b[(d+1)*cw+a]*(1-q)+b[(d+1)*cw+a+1]*q)*w;o[y*W+x]=(uint8_t)MAX(0,MIN(255,((v-128)/s->unit/200+.5f)*255+.5f));}
    MTLTextureDescriptor *t=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:W height:H mipmapped:NO];proof.shore=[g_dev newTextureWithDescriptor:t];[proof.shore replaceRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0 withBytes:o bytesPerRow:W];free(b);free(o);
    t.width=WORK_W;t.height=WORK_H;proof.work=[g_dev newTextureWithDescriptor:t];memset(proof.wet,0,sizeof proof.wet);
    snprintf(p,sizeof p,RITE_MAIN"/figure/art/relic/%dm.webp",s->map);memset(proof.zoneAt,255,sizeof proof.zoneAt);if(realpath(p,real)){CGImageSourceRef q=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:@(real)],NULL);CGImageRef m=q?CGImageSourceCreateImageAtIndex(q,0,NULL):NULL;if(q)CFRelease(q);if(m){CGColorSpaceRef k=CGColorSpaceCreateDeviceGray();CGContextRef z=CGBitmapContextCreate(proof.zoneAt,WORK_W,WORK_H,8,WORK_W,k,(CGBitmapInfo)kCGImageAlphaNone);CGContextDrawImage(z,CGRectMake(0,0,WORK_W,WORK_H),m);CGContextRelease(z);CGColorSpaceRelease(k);CGImageRelease(m);}}
    return NULL;
}
void proof_work(float x,float y,float amount){PROOF_HOLD(if(proof.nJob<64){float *j=proof.job[proof.nJob++];j[0]=x;j[1]=y;j[2]=amount;});}
void proof_step(float k){PROOF_HOLD(proof.step=k);}
void proof_flash(void){PROOF_HOLD(proof.flashAt=now_ns()/1e9);}
// 底片上记一笔：抹（155）、浇（159）立刻见效，烤（156）慢慢来。返回可刻处已经够了的几成
static float proofWork(int kind,const float (*job)[3],int n,float dt){
    const float R=kind==156?.150f:kind==155?.085f:.105f;for(int k=0;k<n;k++){const float u=job[k][0]/.8f+.5f,v=job[k][1]+.5f;for(int j=MAX(0,(int)((v-R)*WORK_H));j<MIN(WORK_H,(v+R)*WORK_H+1);j++)for(int i=MAX(0,(int)((u-R/.8f)*WORK_W));i<MIN(WORK_W,(u+R/.8f)*WORK_W+1);i++){const float x=((i+.5f)/WORK_W-u)*.8f,y=(j+.5f)/WORK_H-v,d=(x*x+y*y)/(R*R);if(d<1)proof.wet[j][i]=MIN(255,proof.wet[j][i]+(int)(job[k][2]*(1-d)*(1-d)*255+.5f));}}
    int all=0,ok=0;for(int j=0;j<WORK_H;j+=2)for(int i=0;i<WORK_W;i+=2)if(proof.zoneAt[j][i]>150){all++;ok+=proof.wet[j][i]>148;}(void)dt;[proof.work replaceRegion:MTLRegionMake2D(0,0,WORK_W,WORK_H) mipmapLevel:0 withBytes:proof.wet bytesPerRow:WORK_W];return all?ok/(float)all:0;
}
void proof_open(int scene,const char *room,const ProofSeat *seat,int many){
    atomic_store(&proof.ready,0);atomic_store(&proof.begun,0);atomic_store(&proof.on,1);ProofSeat *q=calloc(8,sizeof *q);__block int n=MIN(many,8);ProofSheet *lay=malloc(sizeof *lay);PROOF_HOLD(*lay=proof.lay);memcpy(q,seat,n*sizeof *q);char *at=strdup(room);
    dispatch_async(riteDesk(),^{@autoreleasepool{
        const char *bad=proofPipes()?NULL:"着色器";if(!proof.noise)proof.noise=proofNoise();dispatch_semaphore_wait(riteGate(),DISPATCH_TIME_FOREVER);
        PROOF_HOLD(proof.nRub=0;proof.yaw=proof.pitch=proof.aside=proof.shineAt=0;proof.dawn=-1;proof.sum=0;proof.bare=0;proof.hold[0]=.5f;proof.hold[1]=1.02f;proof.hold[2]=1;proof.hold[3]=0;proof.step=0;proof.flashAt=0;proof.nJob=0;if(scene==PROOF_DESK)proof.hold[0]=proof.hold[1]=0);proof.stepNow=proof.hitAt=0;proof.castSeen=0;memcpy(proof.holdNow,proof.hold,sizeof proof.hold);proof.yawNow=proof.pitchNow=proof.asideNow=0;proof.last=0;proof.nBit=0;memset(proof.bit,0,sizeof proof.bit);proof.scene=scene;proof.n=n;
        for(int k=0;k<n&&!bad;k++){char p[1024];CarvedWood w;ProofPiece *o=proof.piece+k;snprintf(p,sizeof p,RITE_MAIN"/model/proof/%d.pack",q[k].item);if(!carved_read(&w,p,scene==PROOF_TABLE&&k<n-1,(CarvedMount){0,0,0,1})){if(k<n-1||scene==PROOF_DESK){LOG("[证] 缺 %d 号的模型，少摆一件",q[k].item);memmove(q+k,q+k+1,(n-k-1)*sizeof *q);proof.n=--n;k--;continue;}bad="模型";break;}
            simd_float3 a=1e9f,b=-1e9f;for(uint32_t i=0;i<w.nv;i++){const simd_float3 c=simd_make_float3(w.v[i].x,w.v[i].y,w.v[i].z);a=simd_min(a,c);b=simd_max(b,c);}
            o->v=[g_dev newBufferWithBytes:w.v length:w.nv*sizeof *w.v options:MTLResourceStorageModeShared];o->i=[g_dev newBufferWithBytes:w.i length:w.ni*4ul options:MTLResourceStorageModeShared];o->clean=[g_dev newBufferWithLength:w.nv options:MTLResourceStorageModeShared];if(scene!=PROOF_HAND)memset(o->clean.contents,255,w.nv);
            o->wide=b.x-a.x;o->tall=b.y;o->deep=b.z-a.z;o->item=q[k].item;o->x=q[k].x;o->y=q[k].y;carved_free(&w);}
        if(!bad&&!(proof.room=proofPic(at,scene==PROOF_HAND?1280:640)))bad="背景";if(!bad&&scene==PROOF_TABLE&&!(proof.map=proofPic("ui/logbook/art/chart/7.jpg",2720)))bad="海图";
        if(!bad&&scene==PROOF_DESK)bad=proofSheets(lay);if(!bad&&(scene==PROOF_TABLE||(scene==PROOF_DESK&&lay->map==156))&&!(proof.lamp=proofPic(scene==PROOF_TABLE?"figure/art/relic/lamp_desk.webp":"figure/art/relic/lamp_oil.webp",900)))bad="灯";
        dispatch_semaphore_signal(riteGate());free(q);free(at);free(lay);if(bad)LOG("[证] %s读不出来，这一场不演",bad);atomic_store(&proof.ready,bad?-1:1);
    }});
}
double proof_clock(void){const int r=atomic_load(&proof.ready);const uint64_t b=atomic_load(&proof.begun);return r<0?-2:!r||!b?-1:(now_ns()-b)/1e9;}
void proof_close(void){
    atomic_store(&proof.on,0);atomic_store(&proof.ready,0);
    dispatch_async(riteDesk(),^{if(atomic_load(&proof.on))return;dispatch_semaphore_wait(riteGate(),DISPATCH_TIME_FOREVER);for(int i=0;i<8;i++)proof.piece[i].v=proof.piece[i].i=proof.piece[i].clean=nil;proof.room=proof.map=proof.castMap=proof.colour=proof.depth=proof.plain=nil;proof.done[0]=proof.done[1]=proof.done[2]=nil;proof.plain_=proof.was=proof.zone=proof.shore=proof.work=proof.lamp=nil;proof.n=0;proof.scene=0;dispatch_semaphore_signal(riteGate());});
}
void proof_rub(float x0,float y0,float x1,float y1,float wide){PROOF_HOLD(if(proof.nRub<64){float *r=proof.rub[proof.nRub++];r[0]=x0;r[1]=y0;r[2]=x1;r[3]=y1;r[4]=wide;});}
void proof_turn(float yaw,float pitch){PROOF_HOLD(proof.yaw=yaw;proof.pitch=pitch);}
float proof_bare(void){float v;PROOF_HOLD(v=proof.bare);return v;}
void proof_shine(void){PROOF_HOLD(if(!proof.shineAt)proof.shineAt=now_ns()/1e9);}
void proof_aside(float k){PROOF_HOLD(proof.aside=k);}
void proof_hold(float x,float y,float up,float near){PROOF_HOLD(proof.hold[0]=x;proof.hold[1]=y;proof.hold[2]=up;proof.hold[3]=near);}
void proof_dawn(float k){PROOF_HOLD(proof.dawn=k);}
static const float proofHalf[2]={1.72f,1.72f*PROOF_RATIO},proofMid[2]={.425f,.462f};               // 海图在桌上的半宽、半深；镜头对着图上哪里：七片海都在中间那一带
int proof_spot(float sx,float sy,float *x,float *y){int ok=0;PROOF_HOLD(if(proof.fx){const simd_float3 d=proof.f+proof.r*((sx*2-1)/proof.fx)+proof.u*((1-sy*2)/proof.fy);if(d.y<-1e-4f){const simd_float3 p=proof.eye+d*(-proof.eye.y/d.y);if(proof.scene==PROOF_DESK)*x=p.x,*y=p.z,ok=1;else{*x=p.x/proofHalf[0]*.5f+proofMid[0];*y=p.z/proofHalf[1]*.5f+proofMid[1];ok=1;}}});return ok;}
static simd_float4x4 proofPose(simd_float3 at,float big,simd_float3 pivot,float yaw,float pitch){       // 绕 pivot 先左右转、再前后仰，放到 at，放大 big
    const float a=cosf(yaw),b=sinf(yaw),c=cosf(pitch),d=sinf(pitch);const simd_float3 X=simd_make_float3(a,b*d,-b*c),Y=simd_make_float3(0,c,d),Z=simd_make_float3(b,-a*d,a*c);
    simd_float4x4 m;m.columns[0]=simd_make_float4(X*big,0);m.columns[1]=simd_make_float4(Y*big,0);m.columns[2]=simd_make_float4(Z*big,0);const simd_float3 p=(X*pivot.x+Y*pivot.y+Z*pivot.z)*big;m.columns[3]=simd_make_float4(at-p,1);return m;
}
static simd_float4x4 proofTip(simd_float3 at,float big,simd_float3 pivot,float roll){const float c=cosf(roll),d=sinf(roll);simd_float4x4 m;const simd_float3 X=simd_make_float3(c,d,0),Y=simd_make_float3(-d,c,0),Z=simd_make_float3(0,0,1),p=(X*pivot.x+Y*pivot.y+Z*pivot.z)*big;m.columns[0]=simd_make_float4(X*big,0);m.columns[1]=simd_make_float4(Y*big,0);m.columns[2]=simd_make_float4(Z*big,0);m.columns[3]=simd_make_float4(at-p,1);return m;}      // 往左倒
static void proofBit(simd_float3 at,simd_float3 v,float life,float big,int lump){__typeof__(proof.bit[0]) *b=proof.bit+proof.nBit++%260;b->at=at;b->v=v;b->age=0;b->life=life;b->big=big;b->lump=lump;}
// 手指划过的地方：看得见、朝着人的点都抹干净一层，土渣往下掉
static void proofWipe(ProofPiece *o,simd_float4x4 all,simd_float4x4 move,simd_float3 eye,float wide,const float (*rub)[5],int n,double t){
    enum{GW=128,GH=72};static float deep[GH][GW];const CarvedSkin *v=o->v.contents;uint8_t *c=o->clean.contents;const int nv=(int)(o->v.length/sizeof *v);static float (*at)[3];static int cap;if(cap<nv)at=realloc(at,(cap=nv)*sizeof *at);
    for(int j=0;j<GH;j++)for(int i=0;i<GW;i++)deep[j][i]=1e9f;
    for(int i=0;i<nv;i++){const simd_float4 p=simd_mul(all,simd_make_float4(v[i].x,v[i].y,v[i].z,1));const float x=p.x/p.w*.5f+.5f,y=.5f-p.y/p.w*.5f;at[i][0]=x;at[i][1]=y;at[i][2]=p.w;const int a=x*GW,b=y*GH;if(a>=0&&b>=0&&a<GW&&b<GH)deep[b][a]=MIN(deep[b][a],p.w);}
    int64_t up=0;int seen=0;for(int k=0;k<n;k++){const float *r=rub[k],dx=(r[2]-r[0])*wide,dy=r[3]-r[1],l=dx*dx+dy*dy;for(int i=0;i<nv;i++){const float x=(at[i][0]-r[0])*wide,y=at[i][1]-r[1],q=l>1e-9f?MAX(0,MIN(1,(x*dx+y*dy)/l)):0,ex=x-q*dx,ey=y-q*dy,d=(ex*ex+ey*ey)/(r[4]*r[4]);if(d>=1||c[i]==255)continue;
        const int a=MAX(0,MIN(GW-1,(int)(at[i][0]*GW))),b=MAX(0,MIN(GH-1,(int)(at[i][1]*GH)));if(at[i][2]>deep[b][a]+.10f)continue;const int was=c[i],add=(int)(118*(1-d)*(1-d)+8);c[i]=MIN(255,was+add);up+=c[i]-was;
        if(was<130&&!((i*7+k)%97)&&seen<9){seen++;const simd_float4 w=simd_mul(move,simd_make_float4(v[i].x,v[i].y,v[i].z,1));const simd_float3 p=simd_make_float3(w.x,w.y,w.z),go=simd_normalize(eye-p);const int s=(int)(t*997)+i;const float g=dx/MAX(.002f,sqrtf(l))*.22f;
            proofBit(p+go*.01f,go*(.10f+.18f*riteRnd(s,1))+simd_make_float3(g+(riteRnd(s,2)-.5f)*.28f,.10f+.22f*riteRnd(s,3),0),.8f,.0022f+.0052f*riteRnd(s,4)*riteRnd(s,5),1);if(seen%2)proofBit(p+go*.02f,go*.06f+simd_make_float3(g*.4f,.03f,0),1.3f,.035f+.04f*riteRnd(s,6),0);}
    }}
    PROOF_HOLD(proof.sum+=up;proof.bare=proof.sum/(255.f*nv));
}
static id<MTLTexture> proofUnder(id<MTLTexture> src,uint64_t ev,uint64_t ticket){
    if(!atomic_load(&proof.on)||atomic_load(&proof.ready)!=1)return src;dispatch_semaphore_wait(riteGate(),DISPATCH_TIME_FOREVER);if(!proof.scene||(proof.scene!=PROOF_DESK&&!proof.n)){dispatch_semaphore_signal(riteGate());return src;}
    static id<MTLCommandQueue> queue;if(!queue)queue=[g_dev newCommandQueue];const int W=(int)src.width,H=(int)src.height,hand=proof.scene==PROOF_HAND,merge=proof.scene==PROOF_DESK,map=proof.lay.map;if(!atomic_load(&proof.begun)){atomic_store(&proof.begun,now_ns());LOG("[证] 开场 %d，%d 件，画布 %dx%d，显存 %.0f MB",proof.scene,proof.n,(int)src.width,(int)src.height,g_dev.currentAllocatedSize/1e6);}
    if(!proof.castMap)proof.castMap=riteTex(2048,2048,MTLPixelFormatDepth16Unorm,1,0,MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead);
    if(proof.plain.width!=W||proof.plain.height!=H){proof.plain=riteTex(W,H,PROOF_PIX,1,1,MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead);proof.colour=riteTex(W,H,PROOF_PIX,4,0,MTLTextureUsageRenderTarget);proof.depth=riteTex(W,H,MTLPixelFormatDepth32Float,4,0,MTLTextureUsageRenderTarget);for(int i=0;i<3;i++)proof.done[i]=riteTex(W,H,MTLPixelFormatRGBA8Unorm,1,0,MTLTextureUsageShaderWrite|MTLTextureUsageShaderRead);}
    const double now=now_ns()/1e9,t=now-atomic_load(&proof.begun)/1e9;const float dt=proof.last?MIN(.05,now-proof.last):1/60.f,wide=(float)W/H;proof.last=now;
    float rub[64][5],yaw,pitch,aside,hold[4],dawn;int nRub;double shine;PROOF_HOLD(nRub=proof.nRub;memcpy(rub,proof.rub,sizeof rub);proof.nRub=0;yaw=proof.yaw;pitch=proof.pitch;aside=proof.aside;memcpy(hold,proof.hold,sizeof hold);dawn=proof.dawn;shine=proof.shineAt);float job[64][3],step;int nJob;double flash;PROOF_HOLD(nJob=proof.nJob;memcpy(job,proof.job,sizeof job);proof.nJob=0;step=proof.step;flash=proof.flashAt);
    const float ease=1-expf(-dt*14),slow=1-expf(-dt*4.2f);proof.yawNow+=(yaw-proof.yawNow)*ease;proof.pitchNow+=(pitch-proof.pitchNow)*ease;proof.asideNow+=(aside-proof.asideNow)*slow;for(int i=0;i<4;i++)proof.holdNow[i]+=(hold[i]-proof.holdNow[i])*(1-expf(-dt*(i==2&&hold[2]<=0?26:20)));
    const float flick=1+.035f*sinf(t*9.1)+.025f*sinf(t*23.3+1)+.02f*sinf(t*5.3+2),after=shine?(float)(now-shine):-1,burst=after<0?0:ramp3(after,0,.5)*expf(-MAX(0,after-.5f)*1.1f);
    ProofStage s={0};s.size=simd_make_float2(W,H);s.time=t;s.finish=after<0?9:1.45f-1.9f*ramp3(after,.25,1.9);
    simd_float3 aim,eye;float tilt;ProofThing thing[8];simd_float4 foot[8];float lit[8];const int n=proof.n;ProofPiece *last=proof.piece+MAX(0,n-1);ProofLeaf leaf[2];int leaves=0,showTool[8]={1,1,1,1,1,1,1,1};ProofPool pool={0};float white=0;ProofCard card={0};
    if(hand){
        tilt=tanf(11*.0174533f);const float fit=MAX(last->tall,MAX(last->wide,last->deep)*(wide>1.5f?.92f:1.05f))/.70f,tall=MAX(fit,last->wide/.80f/wide)*(1.10f-.10f*ramp3(t,0,1.6)-.02f*burst),D=tall*.5f/tilt;aim=simd_make_float3(-.215f*wide*tall*proof.asideNow,last->tall*.5f-.02f*tall,0);eye=aim+simd_make_float3(0,D*.10f,D);
        const __typeof__(PROOF[0]) *q=PROOF+proofKind(last->item);thing[0]=(ProofThing){proofPose(simd_make_float3(0,last->tall*.5f+.006f*sinf(t*.9),0),1,simd_make_float3(0,last->tall*.5f,0),proof.yawNow+.05f*sinf(t*.33),proof.pitchNow+.10f+q->nod),simd_make_float4(q->matter[0],q->matter[1],q->matter[2],q->matter[3]),simd_make_float4(q->tint[0],q->tint[1],q->tint[2],q->tint[3]),simd_make_float4(1,1,1,1)};lit[0]=1;
        s.lamp=simd_make_float4(simd_normalize(simd_make_float3(-.62f+.05f*sinf(t*.7),.52f,.60f)),.20f);s.day=simd_make_float4(simd_normalize(simd_make_float3(.86f,.36f,-.22f)),.24f);const float on=ramp3(t,.1,1.3);
        s.warm=simd_make_float4(simd_make_float3(1.95f,1.22f,.60f)*flick*on*(.80f+.26f*ramp3(after,0,1)+.14f*burst),0);s.cool=simd_make_float4(simd_make_float3(.52f,.60f,.66f)*(.5f+.5f*on),.85f);s.low=simd_make_float4(simd_make_float3(.145f,.085f,.045f)*on,0);
    }else if(merge){
        const float on=ramp3(t,.1,1.1),x=proof.holdNow[0],z=proof.holdNow[1],up=MAX(0,proof.holdNow[2]),close=proof.holdNow[3];proof.stepNow+=(step-proof.stepNow)*(1-expf(-dt*20));const float k=proof.stepNow,bang=flash?(float)(now-flash):-1,pop=bang<0?0:ramp3(bang,0,.10)*expf(-MAX(0,bang-.10f)*2.6f);
        const float center=map==158?.46f*k:map==155||map==156||map==159?.17f*(1-k):0,tall=MAX(1.30f,1.78f/wide)*(1+(map==161?.23f*(1-close)*(1-k):0)-.05f*ramp3(t,0,3)-(map==158?.18f:.07f)*k),el=(map==156?47:map==159||map==155?60:66)*.0174533f;tilt=tanf(13*.0174533f);const float D=tall*.5f/tilt;aim=simd_make_float3(center-(map==160?.17f*(1-x):map==161?.10f*close*(1-k):0),0,.01f+.055f*k-(map==161?.10f*close*(1-k):0));eye=aim+simd_make_float3(.012f*sinf(t*.21),sinf(el),cosf(el))*D;
        s.lamp=simd_make_float4(simd_normalize(simd_make_float3(-.62f,.66f,.40f)),.18f);s.day=simd_make_float4(simd_normalize(simd_make_float3(.62f,.55f,-.50f)),.24f);const float dim=map==156?.78f:1.12f;
        s.warm=simd_make_float4(simd_make_float3(1.95f,1.24f,.62f)*flick*on*dim,0);s.low=simd_make_float4(simd_make_float3(.10f,.066f,.042f)*on,0);s.cool=simd_make_float4(simd_make_float3(.12f,.15f,.20f)*on,.45f);s.patch=simd_make_float4(9,0,0,0);
        // 图纸
        const __typeof__(proof.lay) *q=&proof.lay;const float thick=map==157?.055f:map==159?.034f:map==161?.016f:map==160?.010f:.0045f;ProofLeaf w={0};w.move=matrix_identity_float4x4;w.size=simd_make_float4(.8f,1,thick,map==157?9:map==159?7:map==161||map==160?4:2);w.state=simd_make_float4(map,k,close,map==160?x:1);w.part=simd_make_float4(0,0,pop,0);w.line=simd_make_float4(q->line[0],q->line[1],q->line[2],q->tint);w.land=simd_make_float4(q->land[0],q->land[1],q->land[2],q->cut);w.tool=simd_make_float4(x/.8f+.5f,z+.5f,.12f,up<.2f?1:0);
        if(map==160){const float rest=.8f*(1-x);w.part.y=.030f+.036f*sqrtf(MAX(0,rest));w.part.w=x<.995f;w.move.columns[3]=simd_make_float4(-.02f,0,0,1);}
        if(map==158){const float big=.80f+.02f*k;w.move=proofPose(simd_make_float3(x,.045f+.060f*MAX(0,1-fabsf(x-.46f)*2.2f)+.16f*up+.004f*k*sinf(t*1.3),z),big,simd_make_float3(0,0,0),-.35f*(1-k)*MIN(1,up+.2f),.05f*up*sinf(t*1.7));}
        leaf[leaves++]=w;if(map==157){leaf[0].part.x=2;leaf[1]=w;leaf[1].part.x=1;leaf[1].move=proofPose(simd_make_float3(x,.10f*up,z),1,simd_make_float3(0,0,0),.30f*MIN(1,up*1.2f),0);leaves=2;}
        if(map==161)leaves=bang>.10f;
        if(k>.001f&&map==155&&k<.96f)for(int i=0;i<3;i++){const int m=(int)(t*777)+i*31;proofBit(simd_make_float3((riteRnd(m,1)-.5f)*.7f,.01f,(riteRnd(m,2)-.5f)*.8f),simd_make_float3(.5f+.5f*riteRnd(m,3),.10f*riteRnd(m,4),-.12f),.9f,.02f+.03f*riteRnd(m,5),3);}
        // 小物
        for(int i=0;i<n;i++){ProofPiece *o=proof.piece+i;const __typeof__(PROOF[0]) *p=PROOF+proofKind(o->item);const float big=p->big,lie=p->lie*.0174533f,gone=map==158?0:k*1.4f;simd_float3 at=simd_make_float3(.66f+gone,0,.06f);float yaw=0,lean=-lie,tip=0;int mine=0;
            if(o->item==184)at=simd_make_float3(.46f,0,0);
           
            if(o->item==185)mine=1,at=simd_make_float3(x+.15f+gone,.20f+.03f*up,z-.10f),at.x+=.17f,at.y-=.04f,at.z+=.07f,tip=1.15f*(1-MIN(1,up*2.6f));      // 倒：壶口歪向左边，正对着手指
           
            if(o->item==187)at=simd_make_float3(-.206f,.078f,-.218f);if(o->item==180)mine=1,at=simd_make_float3(x,.078f+.05f*MAX(0,MIN(1,((x+.024f)*.681f+(z+.040f)*.733f-.485f)/.05f)),z);      // 刀尖没到鞘口以前抬着一点，到了就平着进
            if(map==161)showTool[i]=bang<.10f;float low=1e9f;for(int c=0;c<8;c++)low=MIN(low,(c&1?o->tall:0)*cosf(lie)+(c&2?.5f:-.5f)*o->deep*sinf(lie));if(!mine&&map!=161)at.y-=low*big;
            const simd_float3 pivot=lie>.6f?simd_make_float3(0,o->tall*.5f,0):simd_make_float3(0,0,0);if(o->item==184)at.y=.072f;
            thing[i]=(ProofThing){tip?proofTip(at,big,pivot,tip):proofPose(at,big,pivot,yaw,lean),simd_make_float4(p->matter[0],p->matter[1],p->matter[2],p->matter[3]),simd_make_float4(p->tint[0],p->tint[1],p->tint[2],p->tint[3]),simd_make_float4(0,1,big,big),o->item==180?simd_make_float4(-.681f,-.733f,-.0105f,1):(simd_float4){}};lit[i]=1;foot[i]=simd_make_float4(at.x,at.z,big*.36f,mine?.35f:.9f);}
        if(map==156){s.spot=simd_make_float4(x+.12f+k*1.4f,.20f+.05f*up,z-.04f,4.6f*flick*on);card=(ProofCard){simd_make_float4(x+.17f+k*1.4f,.02f+.05f*up,z-.09f,.497f),simd_make_float4(.412f,0,flick*on,.765f)};}      // 灯在手指右后方，不挡着烤的那块if(map==157)s.spot=simd_make_float4(0,.07f,0,.55f*close*close*(1-k)+2.4f*pop);if(map==161){s.spot=simd_make_float4(-.10f,.16f,-.10f,.35f*close*close+7*pop);white=.92f*pop;}if(map==158){if(up<.05f&&!proof.hitAt)proof.hitAt=t;pool=(ProofPool){simd_make_float4(.46f,.098f,0,.425f),simd_make_float4(.46f,0,proof.hitAt?(float)t-proof.hitAt:0,0)};}
        if(map==156&&nJob&&!((int)(t*60)%7)){const int m=(int)(t*911);proofBit(simd_make_float3(x+(riteRnd(m,1)-.5f)*.12f,.03f,z+(riteRnd(m,2)-.5f)*.10f),simd_make_float3((riteRnd(m,3)-.5f)*.05f,.16f,-.02f),1.6f,.030f+.03f*riteRnd(m,4),0);}
        if(map==159&&nJob)for(int i=0;i<2;i++){const int m=(int)(t*911)+i*57;proofBit(simd_make_float3(x+.012f*(riteRnd(m,1)-.5f),.20f*riteRnd(m,5)+.04f,z),simd_make_float3((riteRnd(m,3)-.5f)*.02f,-.4f,0),.12f,.010f+.004f*riteRnd(m,4),4);}
        if(map==158&&k>.001f){const float grow=k;for(int j=0;j<WORK_H;j++)for(int i=0;i<WORK_W;i++){const float dx=((i+.5f)/WORK_W-.5f)*.8f,dy=(j+.5f)/WORK_H-.93f,d=hypotf(dx*1.25f,dy),v=(grow*1.55f-d)/.34f;proof.wet[j][i]=MAX(proof.wet[j][i],(uint8_t)(255*MAX(0,MIN(1,v))));}}
        const float got=proofWork(map,job,nJob,dt);PROOF_HOLD(proof.bare=got);
    }else{
        tilt=tanf(15*.0174533f);const float tall=MAX(1.30f,2.20f/wide)*(1-.05f*ramp3(t,0,3)+.10f*ramp3(dawn,0,1)),D=tall*.5f/tilt,el=(47+5*ramp3(dawn,0,2))*.0174533f;aim=simd_make_float3(0,.02f,.02f+.05f*ramp3(dawn,0,1));eye=aim+simd_make_float3(.03f*sinf(t*.13),sinf(el),cosf(el))*D;
        s.lamp=simd_make_float4(simd_normalize(simd_make_float3(-.60f,.70f,.42f)),.16f);s.day=simd_make_float4(simd_normalize(simd_make_float3(.72f,.46f,-.34f)),.22f);const float on=ramp3(t,.1,1.2),up=dawn<0?0:ramp3(dawn,0,n+1);
        s.warm=simd_make_float4(simd_make_float3(1.85f,1.18f,.58f)*flick*on*(.30f+.04f*up),0);s.low=simd_make_float4(simd_make_float3(.10f,.065f,.04f)*on*(1+1.6f*up),0);s.cool=simd_make_float4(dawn<0?simd_make_float3(.10f,.13f,.19f)*on:simd_mix(simd_make_float3(.10f,.13f,.19f),simd_make_float3(1.62f,1.26f,.90f),simd_make_float3(1,1,1)*ramp3(dawn,0,.6)),.45f+.3f*up);
        s.patch=simd_make_float4(dawn<0?9:1.45f-2.55f*MIN(1,dawn/n),.0f,dawn<0?0:.46f+3.2f*ramp3(dawn,n,n+1.2),.35f);      // 日光从东头进来，往西走；走完整张图都亮
        for(int i=0;i<n;i++){
            ProofPiece *o=proof.piece+i;const __typeof__(PROOF[0]) *q=PROOF+proofKind(o->item);const int mine=i==n-1;const float u=mine?proof.holdNow[0]:o->x,v=mine?proof.holdNow[1]:o->y,h=mine?MAX(0,proof.holdNow[2]):0,big=.285f*q->big*(1+.30f*h),lie=q->lie*.0174533f;
            const simd_float3 on_=simd_make_float3((u-proofMid[0])*2*proofHalf[0],0,(v-proofMid[1])*2*proofHalf[1]);float low=1e9f;for(int k=0;k<8;k++){const float y=k&1?o->tall:0,z=(k&2?.5f:-.5f)*o->deep;low=MIN(low,y*cosf(lie)+z*sinf(lie));}      // 往后躺，着地的那一角刚好碰到桌面
            thing[i]=(ProofThing){proofPose(on_+simd_make_float3(0,-low*big+.20f*h,0),big,simd_make_float3(0,0,0),q->turn*.0174533f+(mine?.5f*h*sinf(t*.8):0),-lie),simd_make_float4(q->matter[0],q->matter[1],q->matter[2],q->matter[3]),simd_make_float4(q->tint[0],q->tint[1],q->tint[2],q->tint[3]),simd_make_float4(0,1,big,big)};
            foot[i]=simd_make_float4(on_.x,on_.z,big*MAX(o->wide,lie>.6f?o->tall:o->deep)*.62f,1-MIN(1,h));const float d=fabsf(on_.x-s.patch.x+(on_.z-s.patch.y)*s.patch.w);lit[i]=s.patch.z>0?1-ramp3(d,s.patch.z*.55,s.patch.z):0;}
        {const simd_float3 l=simd_make_float3(-.76f,0,.34f);s.spot=simd_make_float4(l.x+.05f,.30f,l.z+.02f,2.1f*flick*on*(1-.72f*up));card=(ProofCard){simd_make_float4(l,.70f),simd_make_float4(.392f,up,flick*on,.592f)};foot[n]=simd_make_float4(l.x-.03f,l.z,.17f,1);}      // 桌上那盏灯：是画
    }
    const simd_float3 f=simd_normalize(aim-eye),r=simd_normalize(simd_cross(f,simd_make_float3(0,1,0))),u=simd_cross(r,f);const float fy=1/tilt,fx=fy*H/W,dist=simd_length(aim-eye),nz=dist*.12f,fz=dist*4;
    s.view=riteRows(simd_make_float4(r*fx,-simd_dot(r,eye)*fx),simd_make_float4(u*fy,-simd_dot(u,eye)*fy),simd_make_float4(f*fz/(fz-nz),-(simd_dot(f,eye)+nz)*fz/(fz-nz)),simd_make_float4(f,-simd_dot(f,eye)));s.eye=simd_make_float4(eye,merge?26:2.6f);s.low.w=fy;PROOF_HOLD(proof.eye=eye;proof.f=f;proof.r=r;proof.u=u;proof.fx=fx;proof.fy=fy);
    const int sunny=!hand&&dawn>0;const simd_float3 L=simd_make_float3(sunny?s.day.x:s.lamp.x,sunny?s.day.y:s.lamp.y,sunny?s.day.z:s.lamp.z),mid=hand?simd_make_float3(0,last->tall*.5f,0):simd_make_float3(0,0,0),lr=simd_normalize(simd_cross(-L,simd_make_float3(0,1,0))),lu=simd_cross(lr,-L);const float span=hand?.92f:merge?1.05f:1.5f,far=6;
    s.sun=riteRows(simd_make_float4(lr/span,-simd_dot(lr,mid)/span),simd_make_float4(lu/span,-simd_dot(lu,mid)/span),simd_make_float4(-L/(2*far),simd_dot(L,mid)/(2*far)+.5f),simd_make_float4(0,0,0,1));
    if(hand&&nRub&&!shine)proofWipe(last,simd_mul(s.view,thing[0].move),thing[0].move,eye,wide,rub,nRub,t);
    if(hand&&after>=0&&after<1.3f){                              // 剩下的土从上往下落尽
        const CarvedSkin *v=last->v.contents;uint8_t *c=last->clean.contents;const int nv=(int)last->clean.length;const float line=last->tall*(1.08f-1.25f*after/1.1f);for(int i=0;i<nv;i++)if(c[i]<255&&v[i].y+.05f*sinf(v[i].x*21+v[i].z*17)>line){if(c[i]<120&&!(i%61)){const simd_float4 w=simd_mul(thing[0].move,simd_make_float4(v[i].x,v[i].y,v[i].z,1));const int k=i+(int)(t*613);proofBit(simd_make_float3(w.x,w.y,w.z),simd_make_float3((riteRnd(k,1)-.5f)*.35f,.05f*riteRnd(k,2),.25f*riteRnd(k,3)),.9f,k%4?.002f+.005f*riteRnd(k,4):.05f,k%4!=0);}c[i]=MIN(255,c[i]+40);}
    }
    RitePuff puff[260+48];int np=0;for(int i=0;i<260;i++){__typeof__(proof.bit[0]) *b=proof.bit+i;if(b->life<=0)continue;b->age+=dt;if(b->age>b->life){b->life=0;continue;}const int heavy=b->lump==1||b->lump==4;b->v.y-=(heavy?1.9f:.02f)*dt;b->v*=heavy?1:expf(-2.2f*dt);b->at+=b->v*dt;const float k=b->age/b->life;if(b->lump==3){puff[np++]=(RitePuff){simd_make_float4(b->at,b->big*(1+2*k)),simd_make_float4(.50f,.07f,.04f,.22f*(1-k)*MIN(1,k*8))};continue;}if(b->lump==4){puff[np++]=(RitePuff){simd_make_float4(b->at,b->big),simd_make_float4(1.25f,1.16f,1.0f,2)};continue;}puff[np++]=b->lump?(RitePuff){simd_make_float4(b->at,b->big),simd_make_float4(.26f*flick,.155f*flick,.075f*flick,2)}:(RitePuff){simd_make_float4(b->at,b->big*(1+1.6f*k)),simd_make_float4(.42f,.28f,.15f,.16f*(1-k)*MIN(1,k*8))};}
    {const float air=merge?.14f:hand?.30f+.5f*burst:dawn<0?.12f:.55f*ramp3(dawn,0,2);const int many=hand?26:48;for(int i=0;i<many;i++){const float q=t*(.015f+.025f*riteRnd(i,3))+riteRnd(i,4),k=q-floorf(q);const simd_float3 at=hand?simd_make_float3((riteRnd(i,1)-.5f)*1.7f,-.15f+1.3f*k,(riteRnd(i,2)-.3f)*.8f):simd_make_float3((riteRnd(i,1)-.5f)*2.4f,.05f+.55f*k,(riteRnd(i,2)-.5f)*1.2f);const float g=air*sinf(k*3.14159f)*(.3f+.7f*fabsf(sinf(t*.7f+i)));puff[np++]=(RitePuff){simd_make_float4(at,.0022f+.003f*riteRnd(i,5)),simd_make_float4(1.f,.78f,.46f,g*.6f)};}}
    const ProofBack back={simd_make_float2(-.02f*proof.asideNow,0),1.12f+.03f*ramp3(t,0,9),wide,.62f+.25f*burst,3.4f};float near=proof.holdNow[3];const simd_float2 sea=n<1?simd_make_float2(0,0):simd_make_float2((last->x-proofMid[0])*2*proofHalf[0],(last->y-proofMid[1])*2*proofHalf[1]);
    const ProofDesk desk={simd_make_float4(proofHalf[0],proofHalf[1],3.2f,2.4f),simd_make_float4(sea,.30f,.21f),simd_make_float4(1.15f,.82f,.44f,hand||merge?0:near),simd_make_float4(-.18f,.12f,merge?1.1f:.55f,0),simd_make_float4(merge?99:(.5f-proofMid[0])*2*proofHalf[0],(.5f-proofMid[1])*2*proofHalf[1],0,0)};const int count=card.foot.w>0&&!merge?n+1:n;
    id<MTLCommandBuffer> cb=[queue commandBuffer];if(ev&&g_ext_ev)[cb encodeWaitForEvent:g_ext_ev value:ev];
    simd_float4x4 pose[12]={s.sun};int poses=1;for(int i=0;i<n;i++)pose[poses++]=showTool[i]?thing[i].move:(simd_float4x4){};for(int i=0;i<leaves;i++)pose[poses++]=leaf[i].move;pose[0].columns[3].w=leaves?leaf[0].state.w+leaf[0].part.w*2:1;const int kept=proof.castSeen==poses&&!memcmp(proof.castWas,pose,poses*sizeof *pose);proof.castSeen=poses;memcpy(proof.castWas,pose,poses*sizeof *pose);
    for(int pass=kept;pass<2;pass++){       // 摆着没动、光没换方向：影子用上一张
        MTLRenderPassDescriptor *p=[MTLRenderPassDescriptor new];p.depthAttachment.loadAction=MTLLoadActionClear;p.depthAttachment.clearDepth=1;p.depthAttachment.texture=pass?proof.depth:proof.castMap;p.depthAttachment.storeAction=pass?MTLStoreActionDontCare:MTLStoreActionStore;
        if(pass){MTLRenderPassColorAttachmentDescriptor *c=p.colorAttachments[0];c.texture=proof.colour;c.resolveTexture=proof.plain;c.loadAction=MTLLoadActionDontCare;c.storeAction=MTLStoreActionMultisampleResolve;}
        id<MTLRenderCommandEncoder> e=[cb renderCommandEncoderWithDescriptor:p];[e setVertexBytes:&s length:sizeof s atIndex:1];
        if(pass){[e setFragmentBytes:&s length:sizeof s atIndex:1];
            if(hand){[e setRenderPipelineState:proof.back];[e setFragmentBytes:&back length:sizeof back atIndex:0];[e setFragmentTexture:proof.room atIndex:0];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];}
            else{[e setRenderPipelineState:proof.desk];[e setDepthStencilState:rite.write];[e setVertexBytes:&desk length:sizeof desk atIndex:2];[e setFragmentBytes:&desk length:sizeof desk atIndex:2];[e setFragmentBytes:foot length:sizeof foot atIndex:3];[e setFragmentBytes:&count length:4 atIndex:4];[e setFragmentTexture:proof.map?proof.map:proof.room atIndex:0];[e setFragmentTexture:proof.castMap atIndex:1];[e setFragmentTexture:proof.room atIndex:2];[e setFragmentTexture:proof.noise atIndex:3];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];}
            [e setFragmentTexture:proof.room atIndex:0];[e setFragmentTexture:proof.castMap atIndex:1];[e setFragmentTexture:proof.noise atIndex:2];}
        [e setDepthStencilState:rite.write];[e setRenderPipelineState:pass?proof.thing:proof.cast];
        for(int i=0;i<n;i++){ProofPiece *o=proof.piece+i;if(!showTool[i])continue;if(pass&&!hand){ProofStage one=s;const float d=.16f+.84f*lit[i];one.cool=simd_make_float4(simd_make_float3(s.cool.x,s.cool.y,s.cool.z)*(dawn<0?1:.35f+d*2.0f),s.cool.w);[e setFragmentBytes:&one length:sizeof one atIndex:1];}
            [e setVertexBuffer:o->v offset:0 atIndex:0];[e setVertexBytes:thing+i length:sizeof *thing atIndex:2];if(pass){[e setVertexBuffer:o->clean offset:0 atIndex:3];[e setFragmentBytes:thing+i length:sizeof *thing atIndex:2];}[e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:o->i.length/4 indexType:MTLIndexTypeUInt32 indexBuffer:o->i indexBufferOffset:0];}
        if(merge&&leaves){const int shadow=!pass;[e setRenderPipelineState:pass?proof.sheet:proof.sheetCast];[e setVertexBytes:&shadow length:4 atIndex:3];if(pass)[e setFragmentBytes:&s length:sizeof s atIndex:1];
            id<MTLTexture> all[7]={proof.plain_,proof.was,proof.zone,proof.shore,proof.work,proof.castMap,proof.room};for(int j=0;j<(pass?7:1);j++)[e setFragmentTexture:all[j] atIndex:j];[e setFragmentTexture:proof.noise atIndex:7];
            for(int j=0;j<leaves;j++){[e setVertexBytes:leaf+j length:sizeof *leaf atIndex:2];[e setFragmentBytes:leaf+j length:sizeof *leaf atIndex:2];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:194 instanceCount:(int)leaf[j].size.w];}}
        if(pass&&pool.at.w>0){[e setDepthStencilState:rite.test];[e setRenderPipelineState:proof.pool];[e setVertexBytes:&pool length:sizeof pool atIndex:2];[e setFragmentBytes:&pool length:sizeof pool atIndex:2];[e setFragmentTexture:proof.room atIndex:0];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];}
        if(pass&&card.foot.w>0){[e setDepthStencilState:rite.test];[e setRenderPipelineState:proof.card];[e setVertexBytes:&s length:sizeof s atIndex:1];[e setVertexBytes:&card length:sizeof card atIndex:2];[e setFragmentBytes:&card length:sizeof card atIndex:2];[e setFragmentTexture:proof.lamp atIndex:0];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];}
        if(pass&&np){[e setDepthStencilState:rite.test];[e setRenderPipelineState:proof.puff];id<MTLBuffer> pb=[g_dev newBufferWithBytes:puff length:np*sizeof *puff options:MTLResourceStorageModeShared];[e setVertexBuffer:pb offset:0 atIndex:2];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:np];}
        [e endEncoding];
    }
    id<MTLBlitCommandEncoder> m=[cb blitCommandEncoder];[m generateMipmapsForTexture:proof.plain];[m endEncoding];
    id<MTLTexture> o=proof.done[ticket%3];const float end[4]={ramp3(t,0,.5),proof.asideNow,hand?0:1,white};id<MTLComputeCommandEncoder> c=[cb computeCommandEncoder];[c setComputePipelineState:proof.out];[c setTexture:proof.plain atIndex:0];[c setTexture:o atIndex:1];[c setBytes:end length:16 atIndex:0];[c dispatchThreads:MTLSizeMake(W,H,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[c endEncoding];
    [cb commit];dispatch_semaphore_signal(riteGate());[cb waitUntilCompleted];if(cb.status!=MTLCommandBufferStatusCompleted){LOG("[证] %s",cb.error.localizedDescription.UTF8String);return src;}
    if(getenv("PROOF_TIME"))LOG("[证] 显卡 %.2f 毫秒",(cb.GPUEndTime-cb.GPUStartTime)*1000);return o;
}
