// 把日志页合到最终画面：开合约 0.18 秒淡入淡出，翻页约 0.1 秒叠化；选主角的推近（lbCam）0.46 秒，两页各自缩放、落点重合；推近时旧页、拉远时新页始终铺满，只羽化缩在里面的那一页，否则边缘会拉出拖影。
// 上屏的保险：来的画和要铺的地方比例差过百分之一，就报红字，还回宽了多少倍（1 以上是要铺的地方更宽）；一样返回 0。谁漏了按屏幕画，会看到两边黑着，不会被拉扁
static float evened(const char *who,double w,double h,double W,double H){
    if(w<9||h<9||W<9||H<9)return 0;const float off=W/H/(w/h);if(fabsf(off-1)<=.01f)return 0;static double told;const double was=told;told=w*7+h*13+W*17+H*19;if(told!=was)MLOG("[RED] %s 是 %.0f×%.0f，要铺 %.0f×%.0f，比例不对",who,w,h,W,H);return off;
}
extern _Atomic int lbOpen,lbStay,lbPage,lbCamAt,lbPainting;extern float lbCam[5];extern int lb_lend(void (^)(const void*,int,int));
static id<MTLTexture> lbPages[2],lbDone[4];static int lbNow,lbW,lbH,lbOne,lbThick[2];_Atomic int lbCovers;static int lbSteady,lbShownVer,lbShownOpen;      // 这一页停住了没有；屏幕上是第几页、开着还是收着
static BOOL lbUnmoved(void){return lbSteady&&!atomic_load(&lbStay)&&lbShownVer==atomic_load(&lbPage)&&lbShownOpen==atomic_load(&lbOpen);}          // 这一页和上一页，四张成品，这一页多大；lbOne：上一页已经还掉，两个都指着这一页；lbThick：这两页各是不是处处不透；lbCovers：眼下整屏都被页盖着，底下的不用画
// 整页停稳了，屏幕自己留着最后一格：成品和上一页都还掉，手机上约 50 MB；再动时照常要回来。和 lbPresent 在同一条线上叫
extern int lb_solid(void);static void pageDrop(int i){if(lbPages[i]==lbPages[i^1])lbPages[i]=nil;else shed(&lbPages[i],1);}      // 两页可能指着同一张：另一页还用着就只松手，不清内容
static void lbSettled(void){shed(lbDone,4);pageDrop(lbNow^1);lbOne=0;}
#include "../../play/lantern/rain.inc"
#include "ground.inc"
// 海上整页要揭开、要换成透的：先叫海面画一张。它本来就没停是当场好；等过十二格还不来（海正好被放掉）就不等了
extern _Atomic uint64_t lbUpAt;                          // bridge.h：海上这一层露面的时刻
static BOOL seaBack(void){static int n;coreAir.hide=0;if(atomic_load(&lbGlass)!=2||!coreAir.rest||++n>12){n=0;return YES;}return NO;}
static int lbSeen;static float lbOut;                       // 正显示的是第几页；翻开了几成
static void lbRest(void){if(lbDone[0]||lbPages[0]||lbPages[1]){shed(lbDone,4);pageDrop(0);pageDrop(1);lbW=lbH=lbSeen=lbOne=0;groundDrop();}lbOut=0;}      // 收着的时候一张不留。和 lbPresent 在同一条线上叫
// src 为空：城里那一帧摆好了还没画（compose.inc 的 laid）。这一页停稳了就只当最上面的一块压上去，正在开合、翻页才要一张整的来合
static id<MTLTexture> lbPresent(id<MTLTexture> src,uint64_t frame,uint64_t ev,uint64_t ticket){
    static id<MTLComputePipelineState> pipe;static id<MTLCommandQueue> queue;static int tried;static float turn=1,cam=1;static uint64_t last;
    int want=atomic_load(&lbOpen);lbSteady=!want&&lbOut<=0;lbShownOpen=want;lbShownVer=atomic_load(&lbPage);uint64_t t=now_ns();float dt=last?MIN(.05f,(t-last)/1e9f):.016f;last=t;
    static float stay;const int hold=atomic_load(&lbStay);         // 内核睡下就不再出图：出港时整页要是照常淡出，会停在淡到一半的那一格。1.5 秒还没睡下就算了，照常收
    if(hold==2||(!want&&atomic_load(&lbGlass)==1)){lbOut=0;atomic_store(&lbStay,0);}
    {static int as;if(hold!=as)as=hold,stay=0;}stay=hold?stay+dt:0;const float most=hold==1?1.5f:.12f;if(hold&&stay>most)atomic_store(&lbStay,0);want|=hold&&lbOut>0&&stay<=most;
    if(atomic_load(&lbPainting)&&lbOut>0)want=1,stay=0;           // 下一页正画着：手上这页留到它来，不露出底下
    const int held=!want&&lbOut>=1&&!seaBack();if(held)want=1;       // 海面还没画出来：手上这页多留一格
    if(!want&&lbOut<=0){atomic_store(&lbCovers,0);           // 收着：四张成品和两页都不留，下回翻开重取
        lbRest();return src;}
    if(!pipe&&!tried){
        tried=1;NSError *e=nil;queue=g_queue;
        id<MTLLibrary> l=town_lib("glass",&e);
        if(l)pipe=town_pipe(l,@"lb",&e);
        if(!pipe)LOG("[日志] 呈现失败 %s",e.localizedDescription.UTF8String);
    }
    if(!pipe)return src;
    int ver=atomic_load(&lbPage);
    const int at=atomic_load(&lbCamAt),zoom=at>lbSeen&&at<=ver&&lbOut>0;                       // 这一页带着推近
    if(want&&ver!=lbSeen&&(turn>=1||lbOut<=0||!zoom)&&(lb_solid()||!atomic_load(&lbCovers)||seaBack())){         // 推近要等上一次叠化走完
        static uint64_t came;const int flow=(turn<1||t-came<120000000ull)&&!zoom&&lbOut>0&&lbPages[0]&&lbPages[1];came=t;gate_page_done(1);      // 一页接一页地来（拖着转船、拨沙）：换进正显示的那张，叠化照走、不重新起头，来几页上几页
        if(!lb_lend(^(const void *px,int w,int h){          // 一页和画布一样大
            if(!flow)lbNow^=1;lbW=w;lbH=h;lbThick[lbNow]=lb_solid()&&(!flow||turn>=1||lbThick[lbNow]);const int g=lbGround.has[0],lone=lbOne&&!flow;if(lone)lbOne=0;if(lone||lbPages[lbNow].width!=w||lbPages[lbNow].height!=h||(g&&!(lbPages[lbNow].usage&MTLTextureUsageShaderWrite))){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];d.usage=MTLTextureUsageShaderRead|(g?MTLTextureUsageShaderWrite:0);d.storageMode=MTLStorageModeShared;lbPages[lbNow]=[g_dev newTextureWithDescriptor:d];if(!lbPages[lbNow^1])lbPages[lbNow^1]=lbPages[lbNow];}
            if(g&&groundInto(lbPages[lbNow],px,w,h))return;if(groundTex[2])groundDrop();
            [lbPages[lbNow] replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:px bytesPerRow:w*4];}))return src;
        lbSeen=ver;if(!flow)cam=zoom?lbCam[0]:1,turn=lbOut<=0?1:0;
    }
    lbOut=want?MIN(1,lbOut+dt/.18f):MAX(0,lbOut-dt/.14f);turn=MIN(1,turn+dt/(cam==1?.09f:.46f));
    if(groundTex[2]&&turn>=1&&lbPages[0]!=lbPages[1])lbPages[lbNow^1]=lbPages[lbNow],lbOne=1;      // 登岸那几幕只管往这一页里换，上一页用不着
    lbSteady=want&&!held&&lbOut>=1&&turn>=1&&lbSeen==lbShownVer&&!lbRaining();
    const int both=lbThick[lbNow]&&(turn>=1||lbThick[lbNow^1]);atomic_store(&lbCovers,want&&lbOut>=1&&both);
    const float e=lbOut*lbOut*(3-2*lbOut),wide=(1-e)*.018f;
    if(!src){static int calm;const Screen *a=&laid.on;      // 和着色器 lb 里算的是一回事：不透的两页，新的按几成叠在旧的上面
        if(!lbRaining()&&cam==1&&(turn>=1||(both&&lbOut>=1))&&lbPages[lbNow]&&lbPages[lbNow^1]&&!evened("页",lbW,lbH,a->w,a->h)){if(calm<40&&++calm==40)shed(lbDone,4);
            if(laidOnly&&turn>=1&&atomic_load(&lbCovers)){if(laid.shown==ver)laid.same=1;laid.shown=ver;}
            if(turn<1)laidOver(lbPages[lbNow^1],0,1);laidOver(lbPages[lbNow],wide,turn<1?turn:e);return nil;}
        calm=0;if(!(src=lbRaining()&&atomic_load(&lbCovers)?lbPages[lbNow]:flat(ticket)))return nil;}      // 下雨的那一页每格都要另合一张；底下全盖着，就不把底下再画一遍
    float k[9]={e,turn,cam,lbCam[1],lbCam[2],lbCam[3],lbCam[4],1,1};{const float off=evened("页",lbW,lbH,src.width,src.height);if(off)*(off>1?k+7:k+8)=off>1?off:1/off;}
    id<MTLCommandBuffer> cb=[queue commandBuffer];if(ev&&g_ext_ev)[cb encodeWaitForEvent:g_ext_ev value:ev];
    const NSUInteger w=src.width,h=src.height;id<MTLTexture> to=lbDone[ticket%4];                // 成品和底下的画面一样大：画布多大就多大
    if(to.width!=w||to.height!=h){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];d.usage=MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;d.storageMode=MTLStorageModePrivate;lbDone[ticket%4]=to=[g_dev newTextureWithDescriptor:d];}
    id<MTLComputeCommandEncoder> c=[cb computeCommandEncoder];
    [c setComputePipelineState:pipe];[c setTexture:src atIndex:0];[c setTexture:lbPages[lbNow] atIndex:1];[c setTexture:lbPages[lbNow^1] atIndex:2];[c setTexture:to atIndex:3];[c setBytes:k length:sizeof k atIndex:0];
    [c dispatchThreads:MTLSizeMake(w,h,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];lbRain(c,to,e);[c endEncoding];[cb commit];[cb waitUntilCompleted];return cb.status==MTLCommandBufferStatusCompleted?to:src;
}
// 海上值班时画出来的东西：连同透明度送到叠在海面上的那一层（front.m），不上城里那一层。睡着的帧只有两次整屏拷贝，不算；翻开着日志就算。返回 1 表示不用再上屏了。
enum{lbIdle=2};
extern _Atomic int lbGlass;extern void logbook_frame(int draws);extern int logbook_dark(void);
__attribute__((weak)) void *front_glass_layer(void){return NULL;}   // 单独在城里试玩时没有这一层
static BOOL lbGlassHeld;                                    // 上一格真送到了那一层
static int lbGlassShow(id<MTLTexture> src,uint64_t frame,uint64_t ev){
    const int mode=atomic_load(&lbGlass),draws=atomic_load(&lbDraws[frame%64]);if(!mode){logbook_frame(draws);return logbook_dark();}
    CAMetalLayer *layer=(__bridge CAMetalLayer*)front_glass_layer();if(mode<2||!layer){lbGlassHeld=NO;return 1;}if(!src)return 1;       // 没变，那一层留着上一张（town.m 的 glassStill）
    lbGlassHeld=NO;
    if(!coreAir.up&&draws<=lbIdle&&!atomic_load(&lbOpen))return 1;
    static id<MTLComputePipelineState> pipe;static id<MTLCommandQueue> queue;
    if(!pipe){queue=g_queue;NSError *e=nil;id<MTLLibrary> l=town_lib("glass",&e);pipe=town_pipe(l,@"k",&e);if(!pipe){LOG("[当值] 画面送不出去 %s",e.localizedDescription.UTF8String);return 0;}}
    if(layer.drawableSize.width!=src.width||layer.drawableSize.height!=src.height)layer.drawableSize=CGSizeMake(src.width,src.height);
    const CGSize z=layer.bounds.size;NSString *how=evened("海上那一层",src.width,src.height,z.width,z.height)?kCAGravityResizeAspect:kCAGravityResize;if(![layer.contentsGravity isEqualToString:how])layer.contentsGravity=how;
    id<CAMetalDrawable> to=[layer nextDrawable];if(!to)return 1;
    id<MTLCommandBuffer> cb=[queue commandBuffer];if(ev&&g_ext_ev)[cb encodeWaitForEvent:g_ext_ev value:ev];id<MTLComputeCommandEncoder> c=[cb computeCommandEncoder];
    [c setComputePipelineState:pipe];[c setTexture:src atIndex:0];[c setTexture:to.texture atIndex:1];[c dispatchThreads:MTLSizeMake(src.width,src.height,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[c endEncoding];
    [cb presentDrawable:to];[cb commit];[cb waitUntilCompleted];if(cb.status==MTLCommandBufferStatusCompleted&&atomic_load(&lbGlass)==2)coreAir.hide=atomic_load(&lbOpen)&&atomic_load(&lbCovers)&&how==kCAGravityResize,(void)(coreAir.up||(atomic_store(&lbUpAt,now_ns()),0)),coreAir.up=1,lbGlassHeld=YES;return 1;
}
// 剧情换画面（bridge.c 的 unfold）：旧的一屏留着，新的从它底下化出来
extern _Atomic int lbTurn,lbTurnKind,lbTurnDir;extern _Atomic float lbTurnSecs;
static id<MTLTexture> turnWas,turnOut[4];static void turnRest(void){if(turnWas)shed(&turnWas,1),shed(turnOut,4);}
static id<MTLTexture> turnPresent(id<MTLTexture> src,uint64_t ev,uint64_t ticket){
    static id<MTLComputePipelineState> pipe;static int held,tried;static float at;static uint64_t last;id<MTLTexture> was=turnWas;id<MTLTexture> __strong *out=turnOut;
    const int go=atomic_load(&lbTurn);if(!go){turnRest();return src;}
    if(!pipe&&!tried){tried=1;NSError *e=nil;id<MTLLibrary> l=town_lib("glass",&e);if(l)pipe=town_pipe(l,@"turn",&e);if(!pipe)LOG("[换画] 变不了 %s",e.localizedDescription.UTF8String);}
    if(!pipe){atomic_store(&lbTurn,0);return src;}
    const NSUInteger w=src.width,h=src.height;id<MTLTexture> (^sheet)(void)=^{MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];d.usage=MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;d.storageMode=MTLStorageModePrivate;return [g_dev newTextureWithDescriptor:d];};
    if(go==2){if(++held>120){int two=2;atomic_compare_exchange_strong(&lbTurn,&two,0);}return was;}   // 新画正在放，先别露；两秒还没放好就算了
    static int was2;if(go==3&&!was2)held=0;was2=go==3;
    if(go==3&&held<3){held++;last=now_ns();return was;}      // 放好的那一帧还没走到这里，再等三帧
    if(go==1){was=turnWas=sheet();held=0;at=0;}
    else{const uint64_t t=now_ns();at=MIN(1,at+MIN(.05f,(t-last)/1e9f)/atomic_load(&lbTurnSecs));last=t;if(was.width!=w||was.height!=h||at>=1){int three=3;atomic_compare_exchange_strong(&lbTurn,&three,0);return src;}}
    id<MTLTexture> to=go==1?was:out[ticket%4];if(to.width!=w||to.height!=h)out[ticket%4]=to=sheet();
    struct{float t;int kind,dir;float pad;}f={go==1?0:at,go==1?2:atomic_load(&lbTurnKind),atomic_load(&lbTurnDir),0};
    id<MTLCommandBuffer> cb=[g_queue commandBuffer];if(ev&&g_ext_ev)[cb encodeWaitForEvent:g_ext_ev value:ev];id<MTLComputeCommandEncoder> c=[cb computeCommandEncoder];
    [c setComputePipelineState:pipe];[c setTexture:go==1?src:was atIndex:0];[c setTexture:src atIndex:1];[c setTexture:to atIndex:2];[c setBytes:&f length:sizeof f atIndex:0];
    [c dispatchThreads:MTLSizeMake(w,h,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[c endEncoding];[cb commit];[cb waitUntilCompleted];if(cb.status!=MTLCommandBufferStatusCompleted){atomic_store(&lbTurn,0);return src;}
    if(go==1){int one=1;atomic_compare_exchange_strong(&lbTurn,&one,2);return src;}return to;
}
