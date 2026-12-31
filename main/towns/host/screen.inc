// 城镇这边的屏幕：多大、安全边距多少，画面怎么铺满，点在哪。规则见 交接/满屏.md，算式在 app/screen.h
#include "../../app/screen.h"
#include "under.h"
_Atomic int underOn;
static Screen screenKept[64]={{1920,1080,0,0,0,0,1,0,1920,1080}};static _Atomic unsigned screenAt;    // 换一次用下一格，正在读上一格的不受影响
const Screen *shell_screen(void){return screenKept+atomic_load(&screenAt)%64;}
static void screenPut(Screen s){if(!memcmp(&s,shell_screen(),sizeof s))return;const unsigned n=atomic_load(&screenAt)+1;screenKept[n%64]=s;atomic_store(&screenAt,n);atomic_store(&underOn,fabsf(s.w/s.h-16/9.f)>.01f);}
static BOOL screenNamed;
void core_screen(Screen s){
    if(memcmp(&s,shell_screen(),sizeof s))fprintf(stderr,"[屏幕] %d×%d 像素，画布 %.0f×%.0f，界面 %.2f 倍，让开左 %.0f 上 %.0f 右 %.0f 下 %.0f\n",s.pxW,s.pxH,s.w,s.h,s.ui,s.left,s.top,s.right,s.bottom);      // 玩家发来的日志里要看得出是什么屏、折过没有
    if(!screenNamed)screenPut(s);
}     // 外壳说现在的屏幕多大（front.m）：开机前先说一次，转屏、分屏、刘海变了再说。各页都来问 shell_screen，谁也不自己猜
__attribute__((constructor)) static void screenAsked(void){const char *e=getenv("TOWN_SCREEN");if(e){screenPut(screen_named(e));screenNamed=YES;}}      // 出图和自检：TOWN_SCREEN=2368x1088@874
int town_edge(uint64_t serial){                              // 看它的来历（packs.h）。标题包里第 2 张是标题画，别的是法律声明和公司标志
    const int title=lb_pic(serial,LB_TITLE);return title>=0?title==2?EDGE_COVER:EDGE_FLAT:lb_pic(serial,LB_CHART)==0?EDGE_FRAME:-1;
}
// 剧情的画按屏幕取景：镜头在大画上移的，往两边多露真的画；整张插图，等比放大盖满，裁掉的多半在脚下。上面的字和对话留在正中原位
static id<MTLTexture> underOut[4];
static id<MTLTexture> underLay(Under *u,id<MTLTexture> src,uint64_t ev,uint64_t ticket){
    static id<MTLComputePipelineState> pipe;static BOOL tried;id<MTLTexture> __strong *out=underOut;static int unused;
    if(!u){if(out[0]&&++unused>30)shed(out,4);return nil;}unused=0;
    if(!tried){tried=YES;NSError *e=nil;id<MTLLibrary> l=town_lib("glass",&e);if(l)pipe=town_pipe(l,@"laid",&e);if(!pipe)LOG("[RED] 剧情画铺不了 %s",e.localizedDescription.UTF8String);}if(!pipe||!u->n)return nil;
    const Screen *s=shell_screen();const NSUInteger w=lroundf(s->w),h=lroundf(s->h);const int n=ticket%4;struct{float uv[3][4],ink[3][4],wide[2];int n,cuts;float cut[4][4];}f={.wide={w/1920.f,h/1080.f},.n=u->n,.cuts=u->cuts};memcpy(f.cut,u->cut,sizeof f.cut);
    for(int i=0;i<u->n;i++){
        const float *q=u->uv[i],a=q[2]-q[0],b=q[3]-q[1];float U=a*f.wide[0],V=b*f.wide[1];const float k=fmaxf(1,fmaxf(U,V));U/=k;V/=k;       // k：大画也不够宽时放大多少
        float x=(q[0]+q[2]-U)/2,y=(q[1]+q[3]-V)/2;const float *g=u->face[i];
        if(g[0]>=0)y=fmaxf(q[1],fminf(q[3]-V,g[0]-.01f));      // 有人的：先裁头顶以上，不够再裁脚下，头顶一定留着。镜头推近时也一样，只在它看着的那一块里挑
        if(g[0]>=0&&a>.99f&&b>.99f){if(g[2]-g[1]>U-.04f)x=(g[1]+g[2]-U)/2;else x=fminf(g[1]-.02f,fmaxf(g[2]+.02f-U,x));}      // 左右把脸都留住
        f.uv[i][0]=fminf(1-U,fmaxf(0,x));f.uv[i][1]=fminf(1-V,fmaxf(0,y));f.uv[i][2]=U;f.uv[i][3]=V;memcpy(f.ink[i],u->ink[i],16);}
    if(out[n].width!=w||out[n].height!=h){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;out[n]=[g_dev newTextureWithDescriptor:d];}
    id<MTLCommandBuffer> cb=[g_queue commandBuffer];if(ev&&g_ext_ev)[cb encodeWaitForEvent:g_ext_ev value:ev];id<MTLComputeCommandEncoder> c=[cb computeCommandEncoder];[c setComputePipelineState:pipe];
    for(int i=0;i<3;i++)[c setTexture:u->pic[MIN(i,u->n-1)] atIndex:i];[c setTexture:u->over atIndex:3];[c setTexture:out[n] atIndex:4];[c setBytes:&f length:sizeof f atIndex:0];[c dispatchThreads:MTLSizeMake(w,h,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[c endEncoding];
    [cb commit];[cb waitUntilCompleted];return cb.status==MTLCommandBufferStatusCompleted?out[n]:nil;
}
// 只有 1920×1080 的画（标题、整页剧情图）摆在画布中间，四周用它自己的边镜像延展出去，越往外越虚。海上说话时底子是透明的，四周也留透明，露出海面。已经是画布大小的原样还回
static id<MTLTexture> fillSoft,fillOut[4];                    // 垫底虚边和四张成品，约 54 MB
static int fillIdle;
static void fillDrop(void){shed(&fillSoft,1);shed(fillOut,4);}
static void fillRest(void){if(fillSoft&&++fillIdle>30)fillDrop();}
static id<MTLTexture> screenFill(id<MTLTexture> src,uint64_t ev,uint64_t ticket){
    const Screen *s=shell_screen();const NSUInteger w=lroundf(s->w),h=lroundf(s->h);
    if(src.width==1920&&src.height==1080){id<MTLTexture> t=underLay(underNow,src,ev,ticket);if(t)return t;}
    static id<MTLComputePipelineState> pipe,clear;static id<MTLCommandQueue> queue;static BOOL tried;
    if(atomic_load(&lbGlass)==1||(w==1920&&h==1080)||src.width!=1920||src.height!=1080){fillRest();return src;}      // 半秒没用上就不留
    fillIdle=0;
    if(!tried){tried=YES;NSError *e=nil;queue=g_queue;id<MTLLibrary> l=town_lib("glass",&e);if(l){pipe=town_pipe(l,@"fill",&e);clear=town_pipe(l,@"bare",&e);}if(!pipe||!clear)LOG("[满屏] 铺不了 %s",e.localizedDescription.UTF8String);}
    if(!fillSoft){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:src.pixelFormat width:1920 height:1080 mipmapped:YES];d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageShaderRead;fillSoft=[g_dev newTextureWithDescriptor:d];}
    if(!pipe||!clear||fillSoft.pixelFormat!=src.pixelFormat)return src;
    const int n=ticket%4;if(fillOut[n].width!=w||fillOut[n].height!=h){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;fillOut[n]=[g_dev newTextureWithDescriptor:d];}
    id<MTLCommandBuffer> cb=[queue commandBuffer];if(ev&&g_ext_ev)[cb encodeWaitForEvent:g_ext_ev value:ev];
    id<MTLBlitCommandEncoder> b=[cb blitCommandEncoder];[b copyFromTexture:src sourceSlice:0 sourceLevel:0 toTexture:fillSoft destinationSlice:0 destinationLevel:0 sliceCount:1 levelCount:1];[b generateMipmapsForTexture:fillSoft];[b endEncoding];
    id<MTLComputeCommandEncoder> c=[cb computeCommandEncoder];[c setComputePipelineState:atomic_load(&lbGlass)?clear:pipe];[c setTexture:fillSoft atIndex:0];[c setTexture:fillOut[n] atIndex:1];const int kind=edgeNow==EDGE_NONE?EDGE_BLUR:edgeNow;[c setBytes:&kind length:4 atIndex:0];
    [c dispatchThreads:MTLSizeMake(w,h,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[c endEncoding];[cb commit];[cb waitUntilCompleted];return cb.status==MTLCommandBufferStatusCompleted?fillOut[n]:src;
}
static int town_point(float *x,float *y);                  // compose.inc：城里贴边的牌子、底栏、店铺
// 点在画面的几分之几，换成原程序那 1920×1080 里的几分之几。还回 0：点在中间那块以外，原程序管不到
extern _Atomic int lbOpen;
int town_where(float *x,float *y){
    const Screen *s=shell_screen();
    if(atomic_load(&lbOpen)||town_point(x,y))return 1;           // 我们的整页就是按画布画的，原样给它
    const ScreenBox m=screen_middle(s);const float u=(*x*s->w-m.x)/m.w,v=(*y*s->h-m.y)/m.h;if(u<0||v<0||u>=1||v>=1)return 0;*x=u;*y=v;return 1;
}
