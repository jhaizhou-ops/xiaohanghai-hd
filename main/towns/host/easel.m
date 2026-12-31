// 画架：替原程序画图的后端，顶掉上游 nvn_mtl.m（三万多行，要 Metal 4 和 BC 贴图，也就是 iOS 26、A17 Pro 以上）。
// 原程序是纯 2D：一个顶点着色器、一个像素着色器（贴图 × 颜色）、两种混合、四种贴图格式，没有深度、没有计算、没有查询。
// 这里只认它真用到的那几条指令，别的一律写红字跳过。用的都是老接口，iOS 17、A12 就能跑；Mac 和手机同一份。
// 内核那边（kernel/gfx/nvn）把原程序的调用收成一条条指令，按先后交给 mtl_exec；指令长什么样、它要这边给哪些函数，都在 nvn_obj.h。
// 一条显卡队列：原程序的画、上屏都走它，先交的先画，所以不用等来等去。
#import <Metal/Metal.h>
#import <objc/runtime.h>
#import <QuartzCore/QuartzCore.h>
#import <ImageIO/ImageIO.h>
#import <CoreGraphics/CoreGraphics.h>
#include <TargetConditionals.h>
#include <pthread.h>
#include <stdatomic.h>
#include <sys/mman.h>
#import <os/lock.h>
#include "dm.h"
#include "front.h"
#include "nvn_obj.h"
#include "shed.h"
#define MLOG(...) dm_log("[dm] [nvn-mtl] " __VA_ARGS__)
static _Atomic int reds;                                     // 遇到没写过的画法多少次。同一处只写一条红字，次数照数；截图和退出时报总数，走到哪页都该是 0
#define RED(...) do{static _Atomic int told;atomic_fetch_add(&reds,1);if(!atomic_exchange(&told,1))MLOG("[RED] 画架：" __VA_ARGS__);}while(0)
__attribute__((destructor)) static void tally(void){MLOG("画架：没写过的画法一共遇到 %d 次",atomic_load(&reds));}
extern _Atomic int lbGlass;                                 // 下面四个在 town.m
extern void *town_texture(void *was,const tex_t *info);
extern id<MTLTexture> town_present(id<MTLTexture> src,int blank,int anew,uint64_t frame,uint64_t ev_val,uint64_t ticket,const int crop[4],int *ready);      // blank：原程序这一层什么都没画。anew：屏幕上那一张作不得数了（换了大小、刚露出来），一定要重送。还回空：摆好了还没画，叫 town_lay 直接画上屏幕
extern BOOL town_laid(CGSize *canvas);extern void town_lay(id<MTLRenderCommandEncoder> e,MTLPixelFormat f);extern int town_hidden(void);extern void town_spare(uint64_t frame);
extern int town_glass(id<MTLTexture> src,uint64_t frame,uint64_t ev_val);
extern void town_film(const char *path,id<MTLBuffer> buf,size_t row,size_t w,size_t h,int bgra);
// ---------- 设备、队列、进度 ----------
static id<MTLDevice> dev;static id<MTLCommandQueue> queue;static id<MTLSharedEvent> beat;      // beat：每交一批画，画完就走到那一批的号
static id<MTLLibrary> lib;static BOOL packed;                                                // packed：显卡认得 BC 压缩贴图（Mac、A17 Pro 以上），不认就自己解开
static _Atomic uint64_t frameNow,doneNow,sent,inkFence;                                               // 第几帧；画完到第几批；交到第几批
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;static pthread_cond_t bell=PTHREAD_COND_INITIALIZER;
static void mtl_init(void){
    static dispatch_once_t once;dispatch_once(&once,^{
        dev=MTLCreateSystemDefaultDevice();queue=[dev newCommandQueue];beat=[dev newSharedEvent];packed=dev.supportsBCTextureCompression&&!getenv("DM_NO_BC");
        NSError *e=nil;lib=[dev newLibraryWithURL:[NSURL fileURLWithPath:@"../../towns/assets/shaders/easel.metallib"] error:&e];
        if(!lib){MLOG("[RED] 画架的着色器打不开 %s",e.localizedDescription.UTF8String);abort();}
        MLOG("画架：%s，%s",dev.name.UTF8String,packed?"原版压缩贴图直接用":"原版压缩贴图自己解开");
    });
}
static int until(BOOL(^met)(void),uint64_t ns){              // 等到成立，最多等 ns
    struct timespec t;const BOOL ever=ns==UINT64_MAX;if(!ever){clock_gettime(CLOCK_REALTIME,&t);const uint64_t n=t.tv_nsec+ns%1000000000;t.tv_sec+=ns/1000000000+n/1000000000;t.tv_nsec=n%1000000000;}
    pthread_mutex_lock(&lock);int ok;while(!(ok=met())&&ns){if(ever)pthread_cond_wait(&bell,&lock);else if(pthread_cond_timedwait(&bell,&lock,&t)){ok=met();break;}}
    pthread_mutex_unlock(&lock);return ok;
}
uint64_t mtl_last_fence(void){return atomic_load(&sent);}
int mtl_wait(uint64_t fence,uint64_t ns){return until(^{return (BOOL)(atomic_load(&doneNow)>=fence);},ns);}
void mtl_set_frame(uint64_t f){atomic_store(&frameNow,f);}
// ---------- 贴图：按内核给的编号记 ----------
@interface Sheet:NSObject{@public id<MTLTexture> raw,cut;uint32_t cutAs;BOOL fed;const tex_t *home;int pins;BOOL gone;}     // cut：换了颜色通道的样子（cutAs 是怎么换的）；fed：从内存装过内容；home：在哪个对象里建的，拷贝出去的对象收摊不算数；pins：排着队的指令还要用
@end
@implementation Sheet
@end
static NSMutableDictionary<NSNumber*,Sheet*> *sheets;static os_unfair_lock sheetLock=OS_UNFAIR_LOCK_INIT;
static Sheet *sheetOf(uint64_t serial,BOOL make){            // 锁着调
    if(!sheets)sheets=[NSMutableDictionary new];Sheet *s=sheets[@(serial)];if(!s&&make)sheets[@(serial)]=s=[Sheet new];return s;
}
void mtl_tex_init(const tex_t *t){if(!t->serial)return;os_unfair_lock_lock(&sheetLock);sheetOf(t->serial,YES)->home=t;os_unfair_lock_unlock(&sheetLock);}
int mtl_tex_release(tex_t *t){
    int last=1;os_unfair_lock_lock(&sheetLock);Sheet *s=sheetOf(t->serial,NO);
    if(s&&s->home!=t)last=0;else if(s){s->gone=YES;s->home=NULL;if(!s->pins)[sheets removeObjectForKey:@(t->serial)];}
    os_unfair_lock_unlock(&sheetLock);return last;             // 画到一半的显卡指令自己拿着贴图，这里放手就行
}
void mtl_tex_pin(uint64_t n){if(!n)return;os_unfair_lock_lock(&sheetLock);sheetOf(n,YES)->pins++;os_unfair_lock_unlock(&sheetLock);}
void mtl_tex_unpin(uint64_t n){if(!n)return;os_unfair_lock_lock(&sheetLock);Sheet *s=sheetOf(n,NO);if(s&&!--s->pins&&s->gone)[sheets removeObjectForKey:@(n)];os_unfair_lock_unlock(&sheetLock);}
static MTLPixelFormat kind(int f){                          // 只有这四种
    switch(f){case NVN_FORMAT_R8:return MTLPixelFormatR8Unorm;case NVN_FORMAT_RGBA8:return MTLPixelFormatRGBA8Unorm;
        case NVN_FORMAT_RGBA_DXT1:return packed?MTLPixelFormatBC1_RGBA:MTLPixelFormatRGBA8Unorm;case NVN_FORMAT_RGBA_DXT5:return packed?MTLPixelFormatBC3_RGBA:MTLPixelFormatRGBA8Unorm;}
    return MTLPixelFormatInvalid;
}
// 哪些画布此刻是干净透明的：刚建的、整张刷空了还没画过的。海上值班时内核一秒醒好几回，多半没话说，只把空画布一层层拷过去：拷空的、再刷一遍空的，都不用劳动显卡
// 刚建的里头是什么说不准，头一次下笔先真刷一遍（NEWBORN）
static const char blankKey;enum{SOILED,CLEAN,NEWBORN};
static int cleanness(id<MTLTexture> t){return t?[objc_getAssociatedObject(t,&blankKey) intValue]:SOILED;}
static BOOL isBlank(id<MTLTexture> t){return cleanness(t)!=SOILED;}
void gate_blank(id<MTLTexture> t);
static void become(id<MTLTexture> t,int how){if(t&&cleanness(t)!=how)objc_setAssociatedObject(t,&blankKey,how?@(how):nil,OBJC_ASSOCIATION_RETAIN);}
void gate_blank(id<MTLTexture> t){become(t,CLEAN);}           // town.m 用来顶替的全透明小图
static id<MTLTexture> art(const tex_t *t){                  // 用到才建
    if(!t||!t->serial)return nil;os_unfair_lock_lock(&sheetLock);Sheet *s=sheetOf(t->serial,YES);id<MTLTexture> a=s->raw;os_unfair_lock_unlock(&sheetLock);if(a)return a;
    const MTLPixelFormat f=kind(t->d.format);if(f==MTLPixelFormatInvalid||t->d.depth>1||t->d.levels>1){RED("没见过的贴图：格式 %#x，%ux%ux%u，%u 级",t->d.format,t->d.width,t->d.height,t->d.depth,t->d.levels);if(f==MTLPixelFormatInvalid)return nil;}
    MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:MAX(1,t->d.width) height:MAX(1,t->d.height) mipmapped:NO];d.storageMode=MTLStorageModePrivate;
    d.usage=MTLTextureUsageShaderRead|(t->d.format==NVN_FORMAT_RGBA8?MTLTextureUsageRenderTarget:0)|(t->d.format==NVN_FORMAT_R8?MTLTextureUsagePixelFormatView:0);
    a=[dev newTextureWithDescriptor:d];if(f==MTLPixelFormatRGBA8Unorm)become(a,NEWBORN);os_unfair_lock_lock(&sheetLock);s=sheetOf(t->serial,YES);if(s->raw)a=s->raw;else s->raw=a;os_unfair_lock_unlock(&sheetLock);return a;
}
// 船在海上、内核睡着：它照样每秒走十几格，画的没人看。连着几格都睡着就不画了，整屏的画布（没从内存装过内容的）也放掉，醒来头一格自己重画
static _Atomic int dozed;
static BOOL dark(void){return atomic_load(&lbGlass)==1&&atomic_load(&dozed)>4;}
static BOOL dim;                                             // 这一批算不算睡着，开头定一次：叫醒正好落在一批中间的话，画布照睡着的绑成空、下一笔又照醒着的画，就漏一笔还报红字
extern void town_doze(int longer);
static void doze(void){                                      // 每次上屏叫一回
    if(atomic_load(&lbGlass)!=1){atomic_store(&dozed,0);return;}const int n=atomic_fetch_add(&dozed,1);if(n==40)town_doze(1);if(n!=8)return;town_doze(0);
    os_unfair_lock_lock(&sheetLock);for(Sheet *s in sheets.allValues)if(!s->fed&&s->raw.width==1920&&s->raw.height==1080)shed(&s->raw,1),s->cut=nil;os_unfair_lock_unlock(&sheetLock);
}
// 原程序把贴图、取样方式登记成号码，画的时候给号码
typedef struct{tex_t t;uint32_t swap;}Slot;enum{SLOTS=1<<20,TAPS=1<<12};
static Slot *slot;static samp_par tap[TAPS];static __strong id<MTLSamplerState> tapMade[TAPS];static os_unfair_lock slotLock=OS_UNFAIR_LOCK_INIT;
__attribute__((constructor)) static void room(void){slot=mmap(NULL,sizeof(Slot)*SLOTS,PROT_READ|PROT_WRITE,MAP_ANON|MAP_PRIVATE,-1,0);}      // 用到哪页才占哪页
void mtl_reg_tex(int n,const tex_t *t,const view_t *v){
    if(n<0||n>=SLOTS)return;uint8_t c[4]={2,3,4,5};if(v&&v->set_swizzle)memcpy(c,v->swz,4);
    os_unfair_lock_lock(&slotLock);slot[n].t=*t;memcpy(&slot[n].swap,c,4);os_unfair_lock_unlock(&slotLock);
}
void mtl_reg_samp(int n,const samp_par *p){if(n<0||n>=TAPS)return;os_unfair_lock_lock(&slotLock);tap[n]=*p;tapMade[n]=nil;os_unfair_lock_unlock(&slotLock);}
static id<MTLTexture> bound(int n,tex_t *info){             // 登记时可以换颜色通道（字库只存一路透明度，颜色一律当 1）。同一张贴图每帧都换新号码，town.m 按对象认图，所以样子跟着贴图存，不跟着号码存
    if(n<0||n>=SLOTS)return nil;os_unfair_lock_lock(&slotLock);*info=slot[n].t;uint32_t as=slot[n].swap;os_unfair_lock_unlock(&slotLock);
    id<MTLTexture> a=art(info);uint8_t c[4];memcpy(c,&as,4);if(!a||(c[0]==2&&c[1]==3&&c[2]==4&&c[3]==5))return a;
    os_unfair_lock_lock(&sheetLock);Sheet *s=sheetOf(info->serial,YES);
    if(!s->cut||s->cutAs!=as)s->cutAs=as,s->cut=[a newTextureViewWithPixelFormat:a.pixelFormat textureType:MTLTextureType2D levels:NSMakeRange(0,1) slices:NSMakeRange(0,1) swizzle:MTLTextureSwizzleChannelsMake(c[0],c[1],c[2],c[3])];
    a=s->cut;os_unfair_lock_unlock(&sheetLock);return a;
}
static id<MTLSamplerState> tapOf(int n){
    if(n<0||n>=TAPS)n=0;os_unfair_lock_lock(&slotLock);id<MTLSamplerState> s=tapMade[n];
    if(!s){
        static const MTLSamplerAddressMode way[8]={MTLSamplerAddressModeClampToEdge,MTLSamplerAddressModeRepeat,MTLSamplerAddressModeMirrorClampToEdge,MTLSamplerAddressModeMirrorClampToEdge,MTLSamplerAddressModeClampToZero,MTLSamplerAddressModeClampToZero,MTLSamplerAddressModeMirrorRepeat,MTLSamplerAddressModeClampToEdge};
        const samp_par *p=tap+n;MTLSamplerDescriptor *d=[MTLSamplerDescriptor new];d.minFilter=p->minf&1?MTLSamplerMinMagFilterLinear:MTLSamplerMinMagFilterNearest;d.magFilter=p->magf?MTLSamplerMinMagFilterLinear:MTLSamplerMinMagFilterNearest;
        d.sAddressMode=way[p->ws&7];d.tAddressMode=way[p->wt&7];tapMade[n]=s=[dev newSamplerStateWithDescriptor:d];}
    os_unfair_lock_unlock(&slotLock);return s;
}
// ---------- 和前几格一模一样就不画 ----------
// 剧情里等人按键、菜单停着的时候，原程序照样每格把同一幅画从头画一遍。给每一格的画法算两个指纹：look 是画了什么，spot 再加上画在哪张画布上（送屏幕的有三张轮着用）。
// 连着几格 look 都没变、这一格要画的画布上回也是照样画的，画布里就已经是这幅画：这一批不交，屏幕也不重送。从内存搬进新内容的一格永远算变了
enum{SAME=6};static uint64_t look,spot,looks[8],spots[8];static int calm,batches;static uint64_t kept;      // looks、spots：近八格的；calm：连着几格没变；batches：这一格交过几批有画的；kept：攥着没交的那一批的号，等到上屏时还没有别的批来，就不交了
static uint64_t skipped[256];
static uint64_t blend64(uint64_t h,const void *p,size_t n){const uint8_t *b=p;for(;n>=8;n-=8,b+=8){uint64_t v;memcpy(&v,b,8);h=(h^v)*0x9E3779B97F4A7C15ull;h^=h>>32;}uint64_t v=n;memcpy(&v,b,n);h=(h^v)*0x9E3779B97F4A7C15ull;return h^h>>29;}
static void note(const void *p,size_t n){look=blend64(look,p,n);spot=blend64(spot,p,n);}
static BOOL again(void){if(calm<SAME||batches)return NO;for(int i=1;i<=4;i++)if(spots[(8+calm%8-i)%8]==spot)return look==looks[(8+calm%8-1)%8];return NO;}
static void pass8(void){                                    // 这一格走完了，记进账
    if(calm&&looks[(calm-1)%8]!=look)calm=0;looks[calm%8]=look;spots[calm%8]=spot;calm=calm<(1<<20)?calm+1:SAME+8;look=spot=1;batches=0;
}
// ---------- 一批画 ----------
static id<MTLCommandBuffer> batch;static BOOL inked,hide;static id<MTLRenderCommandEncoder> pen;static id<MTLTexture> board;      // 正在攒的一批；画笔；画在哪张上
static struct{p_scissor cut;float fit[4],port[4];uint64_t ubo,vbuf;blend_st blend;uint32_t blending;int tex,tap,stride;BOOL old,deep,plain,fresh,wipe;float bg[4];}now;static id<MTLTexture> paper;static _Atomic uint64_t hidden[64];      // plain：这会儿只涂颜色，不用贴图；fresh：换了贴图还没查；wipe：下笔前先整张刷成 bg；paper：现在蘸的这张
// ---------- 着色器程序：顶点一个；像素两个，贴图 × 颜色、只涂颜色。原版箱子里另有九个，没见它用过 ----------
static void known(const prog_t *p,int pixel){
    static uint64_t seen[2];if(!p||p->serial==seen[pixel])return;uint8_t k[8];if(pixel)now.plain=NO;for(int i=0;i<p->nstage;i++)if(prog_key(p,i,k)){
        static const uint8_t mine[3][8]={{0xed,0x6a,0x14,0x8f,0xf8,0xa0,0x4d,0x3c},{0x2c,0x5c,0xb9,0xae,0x0d,0x1d,0x3c,0x9c},{0xac,0xd1,0x8c,0xaa,0x96,0xd0,0x34,0x43}};
        static const uint8_t sea[2][4]={{0x76,0xf9,0xbc,0x69},{0x65,0x85,0xf7,0x62}};if(!pixel)now.old=!memcmp(k,sea[0],4);      // 原版自己的海面：弯成弧的一条带子贴上海图。海归高清海面管，这里不画；画到它就是原版的航海画面漏出来了，要报
        if(!memcmp(k,sea[pixel],4))continue;if(pixel&&!memcmp(k,mine[2],8))now.plain=YES;else if(memcmp(k,mine[pixel],8))RED("没写过的着色器 %02x%02x%02x%02x（%s），按贴图 × 颜色画",k[0],k[1],k[2],k[3],pixel?"像素":"顶点");}
    seen[pixel]=p->serial;
}
const prog_t *own_prog_record(const prog_t *p){              // 指令里记的是这份副本，原对象收摊了也读得到
    static NSMutableDictionary<NSNumber*,NSValue*> *all;static const prog_t none;static os_unfair_lock l=OS_UNFAIR_LOCK_INIT;if(!p)return NULL;if(!p->serial)return &none;
    os_unfair_lock_lock(&l);if(!all)all=[NSMutableDictionary new];prog_t *c=all[@(p->serial)].pointerValue;if(!c){c=malloc(sizeof *c);*c=*p;all[@(p->serial)]=[NSValue valueWithPointer:c];}os_unfair_lock_unlock(&l);return c;
}
static void lift(void){[pen endEncoding];pen=nil;}
// ---------- 剧情画和它上面的字分两层 ----------
// 屏幕不是 16:9 时，剧情的画要按屏幕的比例重新取景，字和对话框留在原位。所以画布上铺了一张整屏的画，就在旁边记下是哪张、取了哪一块（Under），
// 往后画上去的东西照样画进画布，同时在另一张透明底子的纸（over）上也画一份。画布整张拷给别的画布，这份账跟着走；上屏时交给 screen.inc 合。16:9 的屏幕不记账。
#include "under.h"
@implementation Under
@end
extern int lb_pic(uint64_t serial,int pack),lb_face(uint64_t serial,float *to);
static const char underKey;
static Under *under(id<MTLTexture> t){                      // 眼下有效的那份；用过、停了一秒半的，连纸一起扔
    Under *u=t?objc_getAssociatedObject(t,&underKey):nil;if(u&&!u->live&&atomic_load(&frameNow)>u->at+90){objc_setAssociatedObject(t,&underKey,nil,OBJC_ASSOCIATION_RETAIN);u=nil;}return u&&u->live?u:nil;
}
static void retire(id<MTLTexture> t){Under *u=under(t);if(u){if(t==board)lift();u->live=NO;u->at=atomic_load(&frameNow);for(int i=0;i<3;i++)u->pic[i]=nil;u->n=u->cuts=0;}}      // 这张画布重新来过，旧账作废
static void bare(void){retire(board);}
static const char solidKey;                                // 这张图处处不透：从内存搬进来时看过一遍；画布是刷过不透的底、或者整张铺过不透的图，往后再叠什么都还不透
static BOOL isSolid(id<MTLTexture> t){return t&&objc_getAssociatedObject(t,&solidKey)!=nil;}
static void solidSet(id<MTLTexture> t,BOOL on){if(t&&isSolid(t)!=on)objc_setAssociatedObject(t,&solidKey,on?@YES:nil,OBJC_ASSOCIATION_RETAIN);}
static const char edgeKey;                                 // 四周怎么铺（under.h），也跟着画布走
static int edgeOf(id<MTLTexture> t){return [objc_getAssociatedObject(t,&edgeKey) intValue];}
static void edgeSet(id<MTLTexture> t,int e){if(t&&edgeOf(t)!=e)objc_setAssociatedObject(t,&edgeKey,e?@(e):nil,OBJC_ASSOCIATION_RETAIN);}
static Under *layUnder(void){                               // 给这张画布开一份账，纸还是上回那张
    if(!under(board)){lift();Under *u=objc_getAssociatedObject(board,&underKey);if(!u){u=[Under new];MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:board.width height:board.height mipmapped:NO];d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageShaderRead|MTLTextureUsageRenderTarget;u->over=[dev newTextureWithDescriptor:d];objc_setAssociatedObject(board,&underKey,u,OBJC_ASSOCIATION_RETAIN);}
        u->live=u->fresh=YES;u->n=u->cuts=0;}
    return under(board);
}
static void settle(void){if(now.wipe&&now.bg[3]==0&&now.bg[0]+now.bg[1]+now.bg[2]==0&&cleanness(board)==CLEAN)now.wipe=NO;}
static BOOL press(void){                                    // 要下笔了
    settle();if(pen)return YES;if(!board)return NO;if(!now.wipe&&cleanness(board)==NEWBORN)memset(now.bg,0,16),now.wipe=YES;
    if(now.wipe){bare();solidSet(board,now.bg[3]>=1);if(now.bg[3]==0&&now.bg[0]+now.bg[1]+now.bg[2]==0)become(board,CLEAN);else become(board,SOILED);}MTLRenderPassDescriptor *d=[MTLRenderPassDescriptor renderPassDescriptor];MTLRenderPassColorAttachmentDescriptor *c=d.colorAttachments[0];c.texture=board;c.storeAction=MTLStoreActionStore;
    c.loadAction=now.wipe?MTLLoadActionClear:MTLLoadActionLoad;c.clearColor=MTLClearColorMake(now.bg[0],now.bg[1],now.bg[2],now.bg[3]);now.wipe=NO;
    Under *u=under(board);if(u){MTLRenderPassColorAttachmentDescriptor *o=d.colorAttachments[1];o.texture=u->over;o.storeAction=MTLStoreActionStore;o.loadAction=u->fresh?MTLLoadActionClear:MTLLoadActionLoad;o.clearColor=MTLClearColorMake(0,0,0,0);u->fresh=NO;}
    inked=YES;{const void *at=(__bridge void*)board;spot=blend64(spot,&at,8);const uint64_t how[2]={board.width<<16|board.height,c.loadAction};note(how,16);if(c.loadAction==MTLLoadActionClear)note(now.bg,16);}pen=[batch renderCommandEncoderWithDescriptor:d];return pen!=nil;
}
static MTLScissorRect fence(void){                          // 裁到画面里
    const NSInteger W=board.width,H=board.height;NSInteger x=MIN(MAX(0,now.cut.x),W),y=MIN(MAX(0,now.cut.y),H),r=MIN(MAX(x,(NSInteger)now.cut.x+now.cut.w),W),b=MIN(MAX(y,(NSInteger)now.cut.y+now.cut.h),H);
    return (MTLScissorRect){x,y,r-x,b-y};
}
static BOOL full(MTLScissorRect r){return !r.x&&!r.y&&r.width==board.width&&r.height==board.height;}
static id<MTLRenderPipelineState> recipe2(const char *v,const char *f,MTLPixelFormat p,void(^more)(MTLRenderPipelineColorAttachmentDescriptor*),void(^two)(MTLRenderPipelineColorAttachmentDescriptor*)){
    MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[lib newFunctionWithName:@(v)];d.fragmentFunction=[lib newFunctionWithName:@(f)];d.colorAttachments[0].pixelFormat=p;if(more)more(d.colorAttachments[0]);if(two)d.colorAttachments[1].pixelFormat=MTLPixelFormatRGBA8Unorm,two(d.colorAttachments[1]);
    NSError *e=nil;id<MTLRenderPipelineState> s=[dev newRenderPipelineStateWithDescriptor:d error:&e];if(!s)MLOG("[RED] 画架：管线 %s",e.localizedDescription.UTF8String);return s;
}
static id<MTLRenderPipelineState> recipe(const char *v,const char *f,MTLPixelFormat p,void(^more)(MTLRenderPipelineColorAttachmentDescriptor*)){return recipe2(v,f,p,more,nil);}
static MTLBlendFactor factor(int f){
    static const MTLBlendFactor m[12]={0,MTLBlendFactorZero,MTLBlendFactorOne,MTLBlendFactorSourceColor,MTLBlendFactorOneMinusSourceColor,MTLBlendFactorSourceAlpha,MTLBlendFactorOneMinusSourceAlpha,MTLBlendFactorDestinationAlpha,MTLBlendFactorOneMinusDestinationAlpha,MTLBlendFactorDestinationColor,MTLBlendFactorOneMinusDestinationColor,MTLBlendFactorSourceAlphaSaturated};
    if(f<1||f>11){RED("没见过的混合系数 %#x",f);return MTLBlendFactorOne;}return m[f];
}
static MTLBlendOperation joinBy(int e){static const MTLBlendOperation m[6]={0,MTLBlendOperationAdd,MTLBlendOperationSubtract,MTLBlendOperationReverseSubtract,MTLBlendOperationMin,MTLBlendOperationMax};return e<1||e>5?MTLBlendOperationAdd:m[e];}
static BOOL idleBlend(void){                                // 照这种混合，叠上来的是全透明的话，画布一点不变
    const blend_st b=now.blend;if(!(now.blending&1)||joinBy(b.eq_rgb)!=MTLBlendOperationAdd||b.dst_rgb!=NVN_BLEND_FUNC_ONE_MINUS_SRC_ALPHA)return NO;const MTLBlendOperation a=joinBy(b.eq_a);
    return a==MTLBlendOperationMax||(a==MTLBlendOperationAdd&&(b.dst_a==NVN_BLEND_FUNC_ONE_MINUS_SRC_ALPHA||b.dst_a==NVN_BLEND_FUNC_ONE||(b.dst_a==NVN_BLEND_FUNC_DST_ALPHA&&b.src_a==NVN_BLEND_FUNC_SRC_ALPHA)));
}
static id<MTLRenderPipelineState> ink(int two){             // 每种混合一条管线，用过的记着。two：1 旁边那张纸上也画一份，2 整张拷画布，纸也照拷
    static struct{uint64_t key;__strong id<MTLRenderPipelineState> p;}all[32];static int n;uint64_t key;memcpy(&key,&now.blend,8);key=(now.blending&1?key&~15ull|1:0)|(now.plain?2:0)|two<<2;
    for(int i=0;i<n;i++)if(all[i].key==key)return all[i].p;const blend_st b=now.blend;
    void(^mix)(MTLRenderPipelineColorAttachmentDescriptor*)=^(MTLRenderPipelineColorAttachmentDescriptor *c){
        if(!(key&1))return;c.blendingEnabled=YES;c.sourceRGBBlendFactor=factor(b.src_rgb);c.destinationRGBBlendFactor=factor(b.dst_rgb);c.rgbBlendOperation=joinBy(b.eq_rgb);c.alphaBlendOperation=joinBy(b.eq_a);
        c.sourceAlphaBlendFactor=factor(b.src_a);c.destinationAlphaBlendFactor=factor(b.dst_a);
        if(b.src_a==NVN_BLEND_FUNC_SRC_ALPHA&&b.dst_a==NVN_BLEND_FUNC_DST_ALPHA)c.sourceAlphaBlendFactor=MTLBlendFactorOne,c.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;};      // 透明底子上叠画要叠对：原来的透明度混合只在不透明底子上成立
    id<MTLRenderPipelineState> p=two?recipe2("tileV",two==2?"tileCopyF":two==3&&!now.plain?"tileOnlyF":now.plain?"ink2F":"tile2F",MTLPixelFormatRGBA8Unorm,mix,^(MTLRenderPipelineColorAttachmentDescriptor *c){if(two==1)mix(c);if(two==3)c.writeMask=MTLColorWriteMaskNone;}):recipe("tileV",now.plain?"inkF":"tileF",MTLPixelFormatRGBA8Unorm,mix);
    if(n<32)all[n].key=key,all[n++].p=p;return p;
}
static void wipe(const p_clear_color *c){
    if(!board||c->index||hide)return;const MTLScissorRect r=fence();if(!r.width||!r.height)return;
    if(full(r)&&!pen){memcpy(now.bg,c->rgba,16);now.wipe=YES;return;}
    if(!full(r)||c->rgba[3]!=0)become(board,SOILED);
    if(full(r))bare();static id<MTLRenderPipelineState> q[2];if(!press())return;const int two=under(board)!=nil;if(!q[two])q[two]=two?recipe2("wipeV","wipe2F",MTLPixelFormatRGBA8Unorm,nil,^(MTLRenderPipelineColorAttachmentDescriptor *c){}):recipe("wipeV","wipeF",MTLPixelFormatRGBA8Unorm,nil);id<MTLRenderPipelineState> p=q[two];
    note(c->rgba,16);note(&r,sizeof r);
    [pen setRenderPipelineState:p];[pen setScissorRect:r];[pen setViewport:(MTLViewport){0,0,board.width,board.height,0,1}];[pen setFragmentBytes:c->rgba length:16 atIndex:0];[pen drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
}
// 各种图元摊成一个个三角或线段：第 i 个角是原来第几个角。还回一共几个角，0 是没写过的
static int corners(int prim,int n){return prim==1?n&~1:prim==2?n>1?2*n:0:prim==3?n>1?2*(n-1):0:prim==4?n/3*3:prim==5||prim==6||prim==9?n>2?3*(n-2):0:prim==7?n/4*6:0;}
static int corner(int prim,int n,int i){
    const int k=i/3,q=i%3;static const int quad[6]={0,1,2,0,2,3};
    switch(prim){case 2:return (i+1)/2%n;case 3:return (i+1)/2;case 5:return k+(k&1&&q?3-q:q);case 6:case 9:return q?k+q:0;case 7:return i/6*4+quad[i%6];}return i;
}
// 黑三角，直角正贴着画布的一个角：原程序拿它从角上往里斜着推，夹出一道斜缝。它的意思是“斜线那一侧全黑”，记进账里，上屏时按整块屏幕切，不画在那张纸上（纸只有 16:9，外头接不出斜线）
static BOOL wedge(const uint8_t *put,int n){
    Under *u=under(board);if(!u||!now.plain||n!=3||u->cuts>=4||board.width!=1920)return NO;float p[3][2];for(int i=0;i<3;i++){memcpy(p[i],put+i*24,8);if(memcmp(put+i*24+12,"\0\0\0\xff",4))return NO;}
    for(int i=0;i<3;i++){
        const float *c=p[i],*a=p[(i+1)%3],*b=p[(i+2)%3];if((c[0]!=0&&c[0]!=1920)||(c[1]!=0&&c[1]!=1080)||!((a[0]==c[0]&&b[1]==c[1])||(a[1]==c[1]&&b[0]==c[0])))continue;
        float x=b[1]-a[1],y=a[0]-b[0],k=hypotf(x,y);if(k<1)return NO;x/=k;y/=k;float d=x*a[0]+y*a[1];if(x*c[0]+y*c[1]<d)x=-x,y=-y,d=-d;memcpy(u->cut[u->cuts++],(float[4]){x,y,d,0},16);return YES;}
    return NO;
}
static void tile(const p_draw *d){                           // itype -1：没有序号，挨着画
    if(dim)return;if(now.old){RED("原版的航海画面漏出来了");return;}if(now.deep)RED("用到了深度或模板");
    if(!board||!now.vbuf||!now.ubo||d->prim<1||d->prim>9||d->prim==8||now.stride!=24){RED("没见过的画法：图元 %d，一个角 %d 字节",d->prim,now.stride);return;}
    const MTLScissorRect r=fence();const int n=corners(d->prim,d->count);if(!r.width||!r.height||n<=0||now.port[2]<=0||now.port[3]<=0)return;
    if(now.fresh&&!now.plain){                               // 我们自己的画顶替原来的。那边按“这一帧第几次换上这张”认谁是谁，所以换一次只问一次
        tex_t info;now.fresh=NO;paper=bound(now.tex,&info);void *ours=paper?town_texture((__bridge void*)paper,&info):NULL;if(ours)paper=(__bridge id<MTLTexture>)ours;}
    id<MTLTexture> t=paper;if((!t&&!now.plain)||hide)return;
    enum{CORNER=24};static uint8_t *put;static int room;if(n>room)put=realloc(put,(size_t)(room=n+256)*CORNER);      // 照次序摊开，不用再传一份序号
    const uint8_t *from=(const uint8_t*)now.vbuf+(int64_t)d->base*CORNER;const void *at=(const void*)d->ibuf;
    for(int i=0;i<n;i++){const int k=corner(d->prim,d->count,i);memcpy(put+i*CORNER,from+(size_t)(d->itype<0?k:d->itype==1?((const uint16_t*)at)[k]:d->itype==2?((const uint32_t*)at)[k]:((const uint8_t*)at)[k])*CORNER,CORNER);}

    Under *copied=nil;                                       // 铺满整张画布的一笔：是剧情的画就记账，是别的画布就把它的账抄过来，是别的不透的整张图就销账，认不认得出来历都一样（不销的话，新画会被当成“上面的字”，往四周一延就成竖纹）
    if(n==6&&board.width==1920&&board.height==1080&&full(r)){
        const float *a=(const float*)put,*b=a;float x0=1e9,y0=1e9,x1=-1e9,y1=-1e9,q[4]={0};for(int i=0;i<6;i++,b+=6){if(b[0]+b[1]<x0+y0)x0=b[0],y0=b[1],q[0]=b[4],q[1]=b[5];if(b[0]+b[1]>x1+y1)x1=b[0],y1=b[1],q[2]=b[4],q[3]=b[5];}
        if(x0<=.5f&&y0<=.5f&&x1>=1919.5f&&y1>=1079.5f){
            const uint8_t *c=(const uint8_t*)(a+3);const float tint[4]={c[0]/255.f,c[1]/255.f,c[2]/255.f,now.blending&1?c[3]/255.f:1};tex_t info;if(!now.plain)bound(now.tex,&info);const uint64_t id=now.plain?0:info.serial;
            if(!now.plain&&(now.blending&1)&&now.blend.src_rgb==NVN_BLEND_FUNC_SRC_ALPHA&&isBlank(t)){                                          // 空画布整张盖上来，什么都不会变。海上，前台那张跟着后台走：后台空了，前台留着的旧画也刷掉
                if(atomic_load(&lbGlass)&&!isBlank(board)){lift();memset(now.bg,0,16);now.wipe=YES;press();}return;}
            if(now.plain||t.width<=8){if(tint[3]>.996f)edgeSet(board,EDGE_NONE);}      // 刷了一层纯色：等着看上面铺什么，淡入时从头一格起就按那张画的铺法
            else if(tint[3]>.5f||edgeOf(board)==EDGE_NONE){const int e=town_edge(id);edgeSet(board,e<0?edgeOf(t):e);}                      // 叠化时谁占多半算谁的
            if(tint[3]>.996f&&(now.plain||isSolid(t)))solidSet(board,YES);
            Under *from=now.plain?nil:under(t);const BOOL story=underOn&&!now.plain&&(t.width>=1920&&t.height>=1080&&(lb_pic(id,250)>=0||(t.width>1920&&t.height>1080)));
            if(from&&from!=under(board)){
                if(now.wipe)press();Under *u=layUnder();if(u->pic[0]!=from->pic[0]||u->n!=from->n)lift();u->n=from->n;u->cuts=from->cuts;memcpy(u->cut,from->cut,sizeof u->cut);for(int i=0;i<from->n;i++){u->pic[i]=from->pic[i];memcpy(u->uv[i],from->uv[i],16);memcpy(u->face[i],from->face[i],12);for(int k=0;k<4;k++)u->ink[i][k]=from->ink[i][k]*(k<3?tint[k]*tint[3]:1);}copied=from;
            }else if(story){
                if(now.wipe)press();if(tint[3]>.996f)bare();Under *u=layUnder();if(u->n>2){for(int i=0;i<2;i++)u->pic[i]=u->pic[i+1],memcpy(u->uv[i],u->uv[i+1],16),memcpy(u->ink[i],u->ink[i+1],16),memcpy(u->face[i],u->face[i+1],12);u->n=2;}
                u->pic[u->n]=t;if(!lb_face(id,u->face[u->n]))u->face[u->n][0]=-1;memcpy(u->uv[u->n],q,16);memcpy(u->ink[u->n++],tint,16);
            }else if(tint[3]>.996f&&(now.plain||t.width<=4||isSolid(t)||lb_pic(id,255)>=0||lb_pic(id,1)>=0||lb_pic(id,3)>=0||lb_pic(id,4)>=0||lb_pic(id,5)>=0))bare();
            if(copied||story)become(board,SOILED);
            if(copied||story){                               // 画布里照画；纸上不画这一笔（画在底下），整张拷的就照拷那张纸
                if(!press())return;Under *u=under(board);[pen setRenderPipelineState:story&&!copied?ink(3):ink(2)];[pen setFragmentTexture:copied?copied->over:u->pic[0] atIndex:1];goto drawn;}
        }
    }
    if(!now.plain&&cleanness(t)==CLEAN&&idleBlend())return;      // 全透明的东西叠上来：不下笔，画布还算干净的
    static int tell=-1;if(tell<0)tell=getenv("TILE_LOG")!=NULL;if(tell&&atomic_load(&frameNow)%20==0){      // 走查用：隔二十格，把原程序这一格画的每一笔列出来（qa/输入/粉块.py）
        float x0=1e9,y0=1e9,x1=-1e9,y1=-1e9;for(int i=0;i<n;i++){float q[2];memcpy(q,put+i*24,8);x0=MIN(x0,q[0]);y0=MIN(y0,q[1]);x1=MAX(x1,q[0]);y1=MAX(y1,q[1]);}const uint8_t *c=put+12;tex_t info={0};if(!now.plain)bound(now.tex,&info);fprintf(stderr,"TILE %llu %.0f,%.0f %.0fx%.0f 色 %d,%d,%d,%d %s %dx%d 图 %llu 画布 %dx%d\n",(unsigned long long)atomic_load(&frameNow),x0,y0,x1-x0,y1-y0,c[0],c[1],c[2],c[3],now.plain?"只涂色":"贴图",now.plain?0:(int)t.width,now.plain?0:(int)t.height,(unsigned long long)info.serial,(int)board.width,(int)board.height);}
    if(!press())return;become(board,SOILED);[pen setRenderPipelineState:ink(under(board)?wedge(put,n)?3:1:0)];
drawn:{const void *with[3]={(__bridge void*)t,now.plain?NULL:(__bridge void*)tapOf(now.tap),(__bridge void*)(copied?copied->over:nil)};note(put,(size_t)n*CORNER);note((const void*)now.ubo,16);note(with,24);note(&now.blend,8);const uint32_t how[3]={now.blending,now.plain,d->prim};note(how,12);note(&r,sizeof r);note(now.port,16);}
    [pen setScissorRect:r];[pen setViewport:(MTLViewport){now.port[0],now.port[1],now.port[2],now.port[3],0,1}];
    if(n*CORNER<=4096)[pen setVertexBytes:put length:n*CORNER atIndex:0];else [pen setVertexBuffer:[dev newBufferWithBytes:put length:n*CORNER options:MTLResourceStorageModeShared] offset:0 atIndex:0];
    [pen setVertexBytes:(const void*)now.ubo length:16 atIndex:1];if(!now.plain)[pen setFragmentTexture:t atIndex:0],[pen setFragmentSamplerState:tapOf(now.tap) atIndex:0];
    [pen drawPrimitives:d->prim<4?MTLPrimitiveTypeLine:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:n];
}
// 老手机不认 BC 压缩贴图：4×4 一块，自己解成 RGBA。DXT1 8 字节一块；DXT5 前 8 字节是透明度
static void unpackBlock(const uint8_t *b,int five,uint8_t *to,size_t row,int w,int h){
    uint8_t a[8]={255},c[4][4];uint64_t ai=0;
    if(five){a[0]=b[0];a[1]=b[1];for(int i=2;i<8;i++)a[i]=a[0]>a[1]?((8-i)*a[0]+(i-1)*a[1])/7:i<6?((6-i)*a[0]+(i-1)*a[1])/5:i==6?0:255;for(int i=0;i<6;i++)ai|=(uint64_t)b[2+i]<<(8*i);b+=8;}
    const int p=b[0]|b[1]<<8,q=b[2]|b[3]<<8,v[2]={p,q};for(int i=0;i<2;i++){const int r=v[i]>>11,g=v[i]>>5&63,l=v[i]&31;c[i][0]=r<<3|r>>2;c[i][1]=g<<2|g>>4;c[i][2]=l<<3|l>>2;c[i][3]=255;}
    const int four=five||p>q;for(int k=0;k<3;k++){c[2][k]=four?(2*c[0][k]+c[1][k])/3:(c[0][k]+c[1][k])/2;c[3][k]=four?(c[0][k]+2*c[1][k])/3:0;}c[2][3]=255;c[3][3]=four?255:0;
    uint32_t ci;memcpy(&ci,b+4,4);for(int y=0;y<h;y++)for(int x=0;x<w;x++){const int k=y*4+x;uint8_t *o=to+y*row+x*4;memcpy(o,c[ci>>(2*k)&3],4);if(five)o[3]=a[ai>>(3*k)&7];}
}
static BOOL allSolid(const uint8_t *p,size_t line,size_t rows,int block){      // 搬进来的这块是不是处处不透。压缩的按块看：DXT5 看透明度两头，DXT1 看有没有用到透明的那一号
    for(size_t y=0;y<rows;y++,p+=line){
        if(!block){uint32_t a=~0u;for(size_t x=0;x<line/4;x++)a&=((const uint32_t*)p)[x];if(a>>24!=255)return NO;}
        else for(size_t x=0;x<line;x+=block){const uint8_t *b=p+x;if(block==16){if(b[0]!=255||b[1]!=255)return NO;continue;}uint16_t c[2];uint32_t i;memcpy(c,b,4);memcpy(&i,b+4,4);if(c[0]<=c[1]&&(i&i>>1&0x55555555))return NO;}
    }return YES;
}
static void load(const p_copy_b2t *c){                       // 整张或一块，从内存搬上贴图。跟着这一批走，不会抢在前面的画之前
    id<MTLTexture> t=art(&c->tex);if(!t||!c->src)return;become(t,SOILED);os_unfair_lock_lock(&sheetLock);sheetOf(c->tex.serial,YES)->fed=YES;os_unfair_lock_unlock(&sheetLock);const int f=c->tex.d.format,block=f==NVN_FORMAT_RGBA_DXT1?8:f==NVN_FORMAT_RGBA_DXT5?16:0,W=c->r.width,H=c->r.height;if(W<=0||H<=0)return;
    if(c->flags||c->r.zoffset||c->r.depth>1)RED("没见过的搬法 %#x",c->flags);
    const size_t line=block?(size_t)((W+3)/4)*block:(size_t)W*(f==NVN_FORMAT_R8?1:4),rows=block?(H+3)/4:H;const uint8_t *from=(const uint8_t*)c->src;
    const BOOL open=block&&!packed;const size_t row=open?(size_t)W*4:line,size=row*(open?H:rows);id<MTLBuffer> b=[dev newBufferWithLength:size options:MTLResourceStorageModeShared];uint8_t *to=b.contents;
    if(open)dispatch_apply(rows,DISPATCH_APPLY_AUTO,^(size_t y){for(int x=0;x<(W+3)/4;x++)unpackBlock(from+y*line+x*block,block==16,to+y*4*row+x*16,row,MIN(4,W-x*4),MIN(4,H-(int)y*4));});
    else for(size_t y=0;y<rows;y++)memcpy(to+y*row,from+y*line,line);
    lift();inked=YES;{static uint64_t news;news++;note(&news,8);}id<MTLBlitCommandEncoder> e=[batch blitCommandEncoder];[e copyFromBuffer:b sourceOffset:0 sourceBytesPerRow:row sourceBytesPerImage:size sourceSize:MTLSizeMake(W,H,1) toTexture:t destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(c->r.xoffset,c->r.yoffset,0)];
    // 内容是从内存直接搬进画布的，不经过下笔那一段，账要在这里管：整张换掉，旧账作废；只换一块，旁边那张纸上也搬一份
    if(W>=(int)t.width&&H>=(int)t.height)retire(t),edgeSet(t,0),solidSet(t,f!=NVN_FORMAT_R8&&allSolid(from,line,rows,block));else{Under *u=under(t);if(u&&u->over.pixelFormat==t.pixelFormat)[e copyFromBuffer:b sourceOffset:0 sourceBytesPerRow:row sourceBytesPerImage:size sourceSize:MTLSizeMake(W,H,1) toTexture:u->over destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(c->r.xoffset,c->r.yoffset,0)];}
    [e endEncoding];
}
void mtl_exec(const uint8_t *p){
    for(;;){
        op_hdr h;memcpy(&h,p,8);const void *a=p+8;
        switch(h.op){
            case OP_END:return;
            case OP_COPY_B2B:{const p_copy_b2b *c=a;memmove((void*)c->to,(const void*)c->from,c->n);break;}
            case OP_SET_RT:{const p_set_rt *r=a;id<MTLTexture> t=r->n>0&&!dim?art(&r->to):nil;if(t==board)break;settle();if(now.wipe)press();lift();board=t;break;}
            case OP_CLEAR_COLOR:wipe(a);break;
            case OP_VIEWPORT:memcpy(now.port,a,16);break;
            case OP_SCISSOR:now.cut=*(const p_scissor*)a;break;
            case OP_BIND_PROGRAM:{const p_bind_program *b=a;for(int i=0;i<2;i++)if(b->stages>>i&1)known(b->prog,i);break;}
            case OP_BIND_STATE:{const p_bind_state *b=a;if(b->kind==STATE_BLEND)memcpy(&now.blend,b->bytes,8);else if(b->kind==STATE_COLOR){color_st c;memcpy(&c,b->bytes,4);now.blending=c.blend_en;}
                else if(b->kind==STATE_MASK){chmask_st m;memcpy(&m,b->bytes,4);if((m.mask&15)!=15)RED("只画部分颜色 %#x",m.mask);}else if(b->kind==STATE_DEPTH){ds_st d;memcpy(&d,b->bytes,8);now.deep=d.dt||d.st;}break;}
            case OP_BIND_VBUF:now.vbuf=((const p_bind_addr*)a)->addr;break;
            case OP_BIND_VSTREAM:now.stride=((const p_bind_vstream*)a)->stride;break;
            case OP_BIND_UBO:now.ubo=((const p_bind_addr*)a)->addr;break;
            case OP_BIND_TEX:{const uint64_t n=((const p_bind_tex*)a)->handle;now.tex=n&0xfffff;now.tap=n>>20&0xfff;now.fresh=YES;break;}
            case OP_DRAW:tile(a);break;
            case OP_COPY_B2T:load(a);break;
            default:{static _Atomic uint64_t told;atomic_fetch_add(&reds,1);if(h.op>63||!(atomic_fetch_or(&told,1ull<<h.op)>>h.op&1))MLOG("[RED] 画架：没写过的指令 %u，跳过",h.op);}
        }
        p+=h.size;
    }
}
static void done(uint64_t n){if(atomic_load(&doneNow)<n)atomic_store(&doneNow,n);for(uint64_t k;(k=atomic_load(&doneNow)+1),skipped[k%256]==k;)atomic_store(&doneNow,k);pthread_cond_broadcast(&bell);}      // 锁着调。没交的那些号跟着前一批一起算画完
static void handInAs(id<MTLCommandBuffer> b,uint64_t n){             // 交给显卡，画完报数
    [b encodeSignalEvent:beat value:n];
    [b addCompletedHandler:^(id<MTLCommandBuffer> c){if(c.error)MLOG("[RED] 画架：render error %s",c.error.localizedDescription.UTF8String);pthread_mutex_lock(&lock);done(n);pthread_mutex_unlock(&lock);}];
    atomic_store(&inkFence,n);[b commit];
}
static void giveUp(BOOL draw){                              // 攥着的那一批：交了，或者不要了
    if(!kept)return;const uint64_t n=kept;kept=0;id<MTLCommandBuffer> b=batch;batch=nil;if(draw)batches++,handInAs(b,n);
}
void mtl_sub_begin(void){mtl_init();dim=dark();giveUp(YES);static uint64_t was;const uint64_t f=atomic_load(&frameNow);if(f!=was)was=f,hide=town_hidden(),hidden[f%64]=hide?f:0;if(!batch)batch=[queue commandBuffer];}      // hide：这一格上头有整页盖着，照走不画
uint64_t mtl_sub_commit(void){settle();if(now.wipe)press();lift();paper=nil;now.fresh=YES;if(!inked)return atomic_load(&sent);inked=NO;const uint64_t n=atomic_fetch_add(&sent,1)+1;kept=n;if(!again()){giveUp(YES);return n;}
    pthread_mutex_lock(&lock);skipped[n%256]=n;done(0);pthread_mutex_unlock(&lock);return n;}      // 攥着的这就算画完：等这个号的人只是想知道内存能不能改，用到的早抄走了；压着不报，它要是等完才肯上屏就锁死了。一笔没画的不交，号还是上一批的
static void mtl_finish(void){mtl_wait(mtl_last_fence(),UINT64_MAX);}
// ---------- 截图 ----------
static struct{uint64_t at;char path[1024];}ask[32];static int asks;static uint64_t shown;static pthread_mutex_t askLock=PTHREAD_MUTEX_INITIALIZER;
void dm_gfx_shot_at(long k,const char *path){pthread_mutex_lock(&askLock);if(asks<32){ask[asks].at=shown+MAX(0,k);strlcpy(ask[asks++].path,path,1024);}pthread_mutex_unlock(&askLock);}
void gate_present_shot(id<MTLTexture> src,const char *path,const int crop[4],uint64_t ev,int *ready){
    *ready=1;const size_t w=src.width,h=src.height,row=(w*4+255)&~255ul;id<MTLBuffer> b=[dev newBufferWithLength:row*h options:MTLResourceStorageModeShared];id<MTLCommandBuffer> c=[queue commandBuffer];if(ev)[c encodeWaitForEvent:beat value:ev];id<MTLBlitCommandEncoder> e=[c blitCommandEncoder];
    [e copyFromTexture:src sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(w,h,1) toBuffer:b destinationOffset:0 destinationBytesPerRow:row destinationBytesPerImage:row*h];[e endEncoding];[c commit];[c waitUntilCompleted];
    const int bgra=src.pixelFormat==MTLPixelFormatBGRA8Unorm;if(path[0]=='@'){town_film(path,b,row,w,h,bgra);return;}
    CGColorSpaceRef s=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);const CGBitmapInfo bi=bgra?(CGBitmapInfo)kCGImageAlphaNoneSkipFirst|kCGBitmapByteOrder32Little:atomic_load(&lbGlass)?kCGImageAlphaPremultipliedLast:kCGImageAlphaNoneSkipLast;
    CGContextRef x=CGBitmapContextCreate(b.contents,w,h,8,row,s,bi);CGImageRef m=CGBitmapContextCreateImage(x);CGImageDestinationRef d=CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:@(path)],CFSTR("public.png"),1,NULL);
    int ok=0;if(d){CGImageDestinationAddImage(d,m,NULL);ok=CGImageDestinationFinalize(d);CFRelease(d);}CGImageRelease(m);CGContextRelease(x);CGColorSpaceRelease(s);MLOG("screenshot %zux%zu → %s %s，没写过的画法 %d 次",w,h,path,ok?"ok":"FAILED",atomic_load(&reds));
}
// ---------- 上屏 ----------
// 一帧画完，交给单独一条线：先合上我们自己的画（town.m），再送上屏幕。原程序下回要用这张画布之前，会等这一帧送完。
extern int town_rest(uint64_t frame),town_quiet(void),town_half(void);
Under *underNow;int edgeNow;
static id<MTLCommandBuffer> page,flying;                     // 上屏这一帧攒着的那张；最近交出去的一张
id<MTLCommandBuffer> gate_page(void){if(!page)page=[queue commandBuffer];return page;}
void gate_page_done(int wait){if(page){[page addCompletedHandler:^(id<MTLCommandBuffer> c){if(c.error)MLOG("[RED] 画架：上屏 %s",c.error.localizedDescription.UTF8String);}];[page commit];flying=page;page=nil;}if(wait)[flying waitUntilCompleted];}
static uint64_t queued,over;static _Atomic int still;        // still：退到后台了，不送
static int asking,unmoved;int gate_asked(void){return asking;}         // 这一帧有人要截图：得有整张的成品
int gate_same(void){return unmoved;}
static void show(id<MTLTexture> src,int blank,int same,int edge,Under *lay,uint64_t frame,uint64_t ev,uint64_t ticket,const int crop[4]){
    static CGSize was;static int hid,owed;CAMetalLayer *layer=(__bridge CAMetalLayer*)front_metal_layer();const int covered=front_window_covered();const CGSize size=layer.drawableSize;
    pthread_mutex_lock(&askLock);const int asked=asking=asks;if(!asked)shown++;unmoved=same&&!owed;pthread_mutex_unlock(&askLock);
    if(town_rest(frame)&&!asked&&covered==hid&&CGSizeEqualToSize(size,was))return;if(hidden[frame%64]==frame&&!asked&&!town_hidden())return;const int anew=covered!=hid||!CGSizeEqualToSize(size,was);if(!anew&&!asked&&frame&1&&town_half()){owed|=!same;return;}owed=0;was=size;hid=covered;/* “老电脑”：隔一格一画。歇的那格要是变了，记着，下一格不许当没变 */      // 屏幕上已经是这一张了；这一格是盖着的时候走的、没画，盖子刚拿开：等下一格
    static const int whole[4];int ready=-1;underNow=lay;edgeNow=edge;id<MTLTexture> out=town_present(src,blank,anew,frame,ev,ticket,crop,&ready);const int *cut=out==src?crop:whole;
    pthread_mutex_lock(&askLock);if(asked)shown++;for(int i=0;i<asks;)if(shown>=ask[i].at){char path[1024];strlcpy(path,ask[i].path,1024);ask[i]=ask[--asks];pthread_mutex_unlock(&askLock);gate_present_shot(out,path,cut,ev,&ready);pthread_mutex_lock(&askLock);}else i++;pthread_mutex_unlock(&askLock);
    if(town_glass(out,frame,ev)||atomic_load(&still)||covered)return;if(!layer)return;CGSize z=CGSizeMake(out.width,out.height);if(!out&&!town_laid(&z))return;
    id<CAMetalDrawable> to=[layer nextDrawable];if(!to)return;static id<MTLRenderPipelineState> p;if(!p)p=recipe("showV","showF",layer.pixelFormat,nil);
    const float w=z.width,h=z.height,part[4]={cut[2]?cut[0]/w:0,cut[2]?cut[1]/h:0,cut[2]?cut[2]/w:1,cut[2]?cut[3]/h:1};id<MTLCommandBuffer> b=gate_page();MTLRenderPassDescriptor *d=[MTLRenderPassDescriptor renderPassDescriptor];
    d.colorAttachments[0].texture=to.texture;d.colorAttachments[0].loadAction=MTLLoadActionClear;d.colorAttachments[0].clearColor=MTLClearColorMake(0,0,0,1);d.colorAttachments[0].storeAction=MTLStoreActionStore;
    id<MTLRenderCommandEncoder> e=[b renderCommandEncoderWithDescriptor:d];const double W=to.texture.width,H=to.texture.height,k=fmin(W/w,H/h);const BOOL near=fabs(W/H/(w/h)-1)<.01;const double pw=near?W:round(w*k),ph=near?H:round(h*k);    // 窗口形状和画不一样就居中放，不拉伸
    [e setViewport:(MTLViewport){floor((W-pw)/2),floor((H-ph)/2),pw,ph,0,1}];
    if(out){[e setRenderPipelineState:p];[e setVertexBytes:part length:16 atIndex:0];[e setFragmentTexture:out atIndex:0];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];}else town_lay(e,to.texture.pixelFormat);      // 都在一条队列上，先交的先画，不用另外等
    [e endEncoding];[b presentDrawable:to];gate_page_done(0);
}
static dispatch_queue_t showLine(void){static dispatch_queue_t line;static dispatch_once_t o;dispatch_once(&o,^{line=dispatch_queue_create("画架上屏",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INTERACTIVE,0));});return line;}
// 原程序在海上真睡下了，往后一格都不走，上面那个数数不到四十：睡之前替它数完，该还的画布当场还（ui/logbook/sealink.m 的 next）
void gate_asleep(void){if(atomic_load(&lbGlass)==1&&atomic_load(&dozed)<=40)dispatch_async(showLine(),^{@autoreleasepool{while(atomic_load(&lbGlass)==1&&atomic_load(&dozed)<=40)doze();}});}
uint64_t mtl_present(const tex_t *t,double period,const int crop[4],unsigned flags,uint64_t *copy){
    const dispatch_queue_t line=showLine();
    mtl_init();if(copy)*copy=0;id<MTLTexture> src=dark()?nil:art(t);const BOOL same=kept!=0||(!batches&&calm>=SAME&&look==looks[(calm-1)%8]);giveUp(NO);pass8();const uint64_t frame=atomic_load(&frameNow),ev=atomic_load(&inkFence);town_spare(frame);struct{int v[4];}c={{0}};if(crop)memcpy(c.v,crop,16);
    pthread_mutex_lock(&lock);const uint64_t k=++queued;pthread_mutex_unlock(&lock);
    Under *was=under(src),*lay=nil;if(was){lay=[Under new];lay->n=was->n;lay->cuts=was->cuts;memcpy(lay->cut,was->cut,sizeof lay->cut);lay->over=was->over;for(int i=0;i<was->n;i++){lay->pic[i]=was->pic[i];memcpy(lay->uv[i],was->uv[i],16);memcpy(lay->ink[i],was->ink[i],16);memcpy(lay->face[i],was->face[i],12);}}      // 抄一份，那边接着画不碍事
    const int edge=src?edgeOf(src):0;const BOOL blank=isBlank(src),idle=blank&&!asks&&town_quiet();      // 海上，没话说也没翻着页：没东西可看，不往下合
    dispatch_async(line,^{@autoreleasepool{if(src&&!idle)show(src,blank,same,edge,lay,frame,ev,k,c.v);gate_page_done(0);doze();}pthread_mutex_lock(&lock);over=k;pthread_cond_broadcast(&bell);pthread_mutex_unlock(&lock);});return k;
}
void mtl_present_wait(uint64_t k){until(^{return (BOOL)(over>=k);},UINT64_MAX);}
void mtl_present_flush(void){mtl_present_wait(queued);}
void mtl_set_present_suspended(int on){atomic_store(&still,on);}
void mtl_suspend_drain(void){mtl_present_flush();mtl_finish();}
// ---------- 给城镇代码用的（town_gate.h） ----------
__strong id<MTLDevice> *const gate_dev=&dev;__strong id<MTLCommandQueue> *const gate_queue=&queue;__strong id<MTLSharedEvent> *const gate_event=&beat;_Atomic uint64_t *const gate_frame=&frameNow;
void gate_finish_gpu(void){mtl_finish();}
// 按键文件（hle_hid.c）里还有几条指令叫这三个，等那边砍掉再删
void dm_gfx_bufsnap(const char *key,uint64_t a,size_t n,const char *path){}void dm_gfx_passdump_next(long n){}void dm_gfx_texdump_next(const char *path){}
