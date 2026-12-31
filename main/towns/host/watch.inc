#include "pack.h"
#include <os/lock.h>
#define WEATHER_SLOTS 8
enum { NAME_ROWS = 14 };                             // 名牌图集几行：八家店、总督府、遗址教会城门、中国的衙门（ports/common/marks.sh）
extern _Atomic int lbMing;                           // 眼下这座城：1 中国，2 朝鲜（ui/logbook/bridge.c）
enum { AIR_SLOTS = 6 };                              // 街景轮着画的画布几张：原程序最多比上屏早三格，换场还要用上一格的，六张够错开；一张 8 MB
typedef struct {
    float q[32];
} HarborWeather;
typedef struct {
    float poses[24];
} GullPass;
enum { ROUTE_COUNT = 6, ROUTE_FRAMES = 43200 };
typedef struct {
    float pose[8 * 12];
} ShorePass;
static unsigned routeIndex = 0, lastAirTime = ~0u;
static id<MTLComputePipelineState> paintWind, glowOnce, paintQuay, paintFort;
static id<MTLRenderPipelineState> flagCast, flagFace; static id<MTLDepthStencilState> flagNear;
static id<MTLCommandQueue> weatherQueue;
#define TOWN_STAGE 3
// 这一帧城里画了什么。原程序照常画它那一遍，我们的东西在它那边都换成全透明，记在这里，上屏时按屏幕比例自己摆（compose.inc）
typedef struct {
    uint64_t frame;
    __unsafe_unretained id<MTLTexture> picture, sign[18], glow[18], card, strip;   // 底图；八块招牌和它们的亮光、第九块，用哪张图集和哪张描边光晕；情报牌；日期条
    float hang[18][4]; BOOL lit[18];                          // 每块牌子怎么挂（hang_sign）；选中没有
    int office, ruin;                                         // 王宫那块是不是总督府，2 是中国、朝鲜的衙门；第九块是哪一种（ruinRow）。跟着这一帧走：拼名牌在另一条线程，那时下一帧已经在画，读全局的会读到清掉一半的
    int place, rack, name, plaza, covered;                    // 第几处景；有没有底栏；选中的名牌是图集第几行＋1；在不在广场；有没有剧情插图盖在上面
    LBPlaza stalls;
} TownShot;
// 一座城的全部显卡资源和大块数据：进城建，离城整个放掉。场景代码里别处不许再留贴图和缓冲。
// 渲染线程和呈现线程各拿一份引用：渲染线程用 town，呈现线程每帧开头 town_shown() 取一次，拿着的这一帧不会被放掉。
@interface Town : NSObject { @public
    int city, born;                                  // portSpec 的编号，0 是里斯本；第几次建城，认“还是不是这一座”用
    NSMutableArray<id<MTLResource>> *stock;          // 建过的都登记在这里，放的时候照单放
    int air, scene, market, passage;                 // 各部分备好没有：0 没试 1 好了 -1 缺东西
    const HarborWeather *harborClock;                // 三份大表直接映射文件，不占内存
    const GullPass *routes;
    const ShorePass *shore;
    // 里斯本三景
    id<MTLTexture> skyLayers, skyPano, lightPass, gullCast, portChart, fortPlate, shipField, portSky, quayBase, pavilion, clothMesh, flagShade, flagDepth;
    id<MTLBuffer> flagKey[4], flagWeave;            // 旗子的布点，隔四格一份，轮着用；三角的次序
    unsigned flagOf[4];                              // 每一份是第几格的
    dispatch_group_t clothWork;
    LisbonScene stage[TOWN_STAGE];
    int stageOpen[TOWN_STAGE];
    id<MTLTexture> stageArt[TOWN_STAGE], walkers;
    // 其他港
    id<MTLTexture> plate[4], cover[3], signs, crowd, launch, skiffs;
    const void *reachOf; float reach[256][3];      // crowd 里每个角色的图格伸到脚边多远（ports/live.inc 的 whoNear）
    // 共用
    id<MTLTexture> seabirds, breezeRing[2][AIR_SLOTS];
    id<MTLTexture> uiSwap[WEATHER_SLOTS], kitMedals, kitFittings, kitJapan, kitMing, glowMedals, glowJapan, glowMing, kitNames, keyed, caps, navAtlas, navButton;
    // 广场
    id<MTLTexture> marketWall, marketSigns, errands, marketPreview[4], marketBoards[4], captain, folk, stockSheet, boards, facade, wall;
    int captainWho;                                      // 上面那张是哪位主角的
    char folkName[40], boardsName[40], facadeName[96];
    // 换场
    id<MTLTexture> passPaint, passOutput[3], passHeld;
    uint64_t previousFrame, begin;
    int previous, wasPlace;                          // 上一帧在哪（城×16＋景）；换场是从哪一处来的
    float direction;
    // 上屏
    TownShot shot[WEATHER_SLOTS], now, was;          // 近八帧；正在上屏的一帧；换场前的一帧
    id<MTLTexture> sheet[3], tight, wasPicture, nowBoards, wasBoards;
    NSMutableArray<id<MTLTexture>> *spent;           // 轮着用的整屏画布，歇下来的先搁这儿，见 town_spend
    id<MTLTexture> held;                             // 搁着的里头，街景停在的那一张；读写都锁着 spent
    uint64_t spentAt, ringUsed[2], wipeUsed, plazaUsed;      // 各组最后用在第几格
    int tightVer, last;                               // last：laid（compose.inc）里摆着的是这座城的，还能再用一格
}
@end
static Town *town;                                   // 渲染线程正在画的那座
static void town_keep(Town *town, id<MTLResource> r) { if (r) { res_add(r); @synchronized(town->stock) { [town->stock addObject:r]; } } }
// 先放一件：显卡用完在途的帧才真的还
static void town_drop(Town *town, id<MTLTexture> t) {
    if (!t) return;
    id<MTLBuffer> file = t.buffer;
    @synchronized(town->stock) { [town->stock removeObjectIdenticalTo:t]; if (file) [town->stock removeObjectIdenticalTo:file]; }
    defer_obj_release(t); defer_obj_release(file);
}
// 街景、换场、广场那几组整屏画布，一张 8 MB，半秒没用上就还。眼前那一帧可能还拿着其中一张（整页盖着时街景停在最后一格，收页那一下要用它垫），
// 所以先从轮换里摘出来搁着；画街景的线只管摘，真还由上屏那条线确认没人拿着了再办（compose.inc 的 poolRest）。
// 整页盖着时上屏那头手里的是盖上之前那一张，街景停在的往往是后来画好的另一张，收页要用的正是后一张：摘到它就明着留住，不然收页那一下拿到的已经还掉了，当场停机（2026-12-28，进船厂翻页）
static unsigned sceneLag;                            // “老电脑”那档街景隔一格一算，歇了几格（stage.inc）
static __weak id<MTLTexture> sceneSeen;              // 街景最后画好的那张，谁也看不见的时候一直沿用它（stage.inc）
enum { IDLE = 30 };
// 码头页翻开，多半就要走，海面等着造海（1 是等着）。翻页、垫底、街景那几组画布先还掉再叫它，不然两头叠在一起，多占约一百九十兆。
// 盖满停稳就还，不等那半秒；手快没等到就点了出港的，走先放城再造海那条路
_Atomic int townQuay; static int idle(void) { return atomic_load(&townQuay) ? 6 : IDLE; }
static void town_spend(Town *town, id<MTLTexture> __strong *t, int n, uint64_t frame) {
    for (int i = 0; i < n; i++) if (t[i]) { town_drop(town, t[i]); @synchronized(town->spent) { [town->spent addObject:t[i]]; town->spentAt = frame; if (t[i] == sceneSeen) town->held = t[i]; } t[i] = nil; }
}
void town_spare(uint64_t frame) {                    // 画街景的线每格问一回（easel.m）
    Town *t = town; if (!t) return;
    for (int i = 0; i < 2; i++) if (t->ringUsed[i] && frame > t->ringUsed[i] + idle()) { t->ringUsed[i] = 0; town_spend(t, t->breezeRing[i], AIR_SLOTS, frame); }
}
@implementation Town
- (void)dealloc {
    for (id<MTLResource> r in stock) defer_obj_release(r);       // 当场放，不走 shed()：离城时显卡已经停下，晚一秒还会压在造海那一下
    for (int i = 0; i < TOWN_STAGE; i++) lisbon_close(&stage[i]);
    if (harborClock) munmap((void *)harborClock, ROUTE_FRAMES * sizeof(HarborWeather));
    if (routes) munmap((void *)routes, (size_t)ROUTE_COUNT * ROUTE_FRAMES * sizeof(GullPass));
    if (shore) munmap((void *)shore, ROUTE_FRAMES * sizeof(ShorePass));
    MLOG("[town] left %d", city);
}
@end
// 呈现线程用的那份引用；刚离开的那座多留半秒，等晚几帧上屏的画走完
static os_unfair_lock townLock = OS_UNFAIR_LOCK_INIT;
static Town *townShown, *townLeaving, *townWiping;   // 上屏的、刚离开的、正从上面盖下来的
static uint64_t townLeft, townWiped;
static Town *town_shown(void) { os_unfair_lock_lock(&townLock); Town *t = townShown; os_unfair_lock_unlock(&townLock); return t; }
static void town_show(Town *t) { os_unfair_lock_lock(&townLock); Town *old = townShown; townShown = t; os_unfair_lock_unlock(&townLock); (void)old; }   // 旧的在锁外才放
static Town *town_new(int city) { static _Atomic int born; Town *t = [Town new]; t->city = city; t->born = ++born; t->stock = [NSMutableArray new]; t->spent = [NSMutableArray new]; memset(t->flagOf, 255, sizeof t->flagOf); return t; }
static void town_leave(uint64_t now) {
    if (!town) return;
    townLeaving = town; townLeft = now; town = nil; townWiping = nil;
    town_show(nil);
}
static void town_enter(int city, uint64_t now) {
    if (town && town->city == city) return;
    Town *next = townWiping && townWiping->city == city ? townWiping : town_new(city);
    if (next == townWiping && town && town->begin) {   // 换场换到一半城就变了：剩下的一半交给新的这座接着放
        id<MTLTexture> held = town->passHeld;
        @synchronized(town->stock) { [town->stock removeObjectIdenticalTo:held]; }
        @synchronized(next->stock) { [next->stock addObject:held]; }
        next->passHeld = held; next->wasPlace = town->wasPlace; next->direction = town->direction;
        next->previousFrame = town->previousFrame; next->begin = town->begin;   // previous 留空：编号里带着城，带过去会当成又换了一处
    }
    town_leave(now);
    town = next;
    town_show(next);
}
// 船在海上，或者点了出港、码头页盖着整屏等海面（lbStay）：城里的东西一件不留。海面等着这块地方造海，所以送完手上几帧当场放。每次绑贴图都来问，离场那几帧未必还绑街景底图。
// 出港路上又有人说话会清掉 lbStay，下一帧重新装上
extern _Atomic int lbStay; extern void logbook_tell(int kind, int port);
static void laidDrop(void);                          // compose.inc
static void larder_fill(NSArray<NSString*> *files);
static void lbTexRest(void);                         // ui/logbook/panel.inc
static void town_clearout(void) {
    const int glass = atomic_load(&lbGlass);
    if ((!town && !townLeaving && !townWiping) || (!glass && atomic_load(&lbStay) != 1)) return;
    mtl_present_flush();
    laidDrop(); lbTexRest(); larder_fill(@[]);
    town_leave(atomic_load(&g_cur_frame)); townLeaving = townWiping = nil;
    if (!glass) { mtl_finish_gpu(); logbook_tell(CORE_LEAVING, -1); }     // 地方腾出来了，海面可以开造
}
static void town_tick(uint64_t now) {                // 每帧头一次绑整屏图时
    if (townLeaving && now - townLeft > 30) townLeaving = nil;
    if (townWiping && now - townWiped > 30) townWiping = nil;
}
// 0: the scene the frame is in. 1: a second town plate the game is wiping in over it.
static int sceneLayer;
static uint64_t windFrame = ~0ull;
static int ruinRow;                                  // 第九块挂牌是哪一种：0 遗迹 1 教堂 2 城门 3 日本城门
static unsigned signSlots;
static BOOL signOffice;
static unsigned windNum, windSlot, windTime;
// 盘上的图就是原样像素，直接拿文件当贴图：不读进内存，也不再复制一份给显卡；用到哪页系统调哪页，内存紧时自己收回。
// 行宽不合显卡对齐的小图返回空，照旧拷贝。
// 着色器由 shaders.sh 提前编好
static id<MTLLibrary> town_lib(const char *name, NSError **error) {
    return [g_dev newLibraryWithURL:[NSURL fileURLWithPath:[NSString stringWithFormat:@"../../towns/assets/shaders/%s.metallib", name]] error:error];
}
static id<MTLComputePipelineState> town_pipe(id<MTLLibrary> lib, NSString *kernel, NSError **error) {
    id<MTLFunction> f = [lib newFunctionWithName:kernel];
    if (f.functionConstantsDictionary.count) f = [lib newFunctionWithName:kernel constantValues:[MTLFunctionConstantValues new] error:error];      // 能按场面分开编的（north），这里要的是通用的那份
    if (!f) return nil;                                 // 空的不能往下交：开着显卡检查会当场停机
    return [g_dev newComputePipelineStateWithFunction:f error:error];
}
// 这一处景专用的那份着色器：看场面的那几个数（着色器里的 function_constant，一律浮点）写死了再编，别处的画法都不带，显卡少花一半多。
// 头一回用到在后台现编，编好之前还回空，先用通用的
static id<MTLComputePipelineState> own_pipe(NSString *lib, NSString *kernel, const float *fix, int n) {
    static os_unfair_lock lock = OS_UNFAIR_LOCK_INIT; static NSMutableDictionary<NSString *, id> *all;
    NSMutableString *key = [kernel mutableCopy]; for (int i = 0; i < n; i++) [key appendFormat:@" %g", fix[i]];
    os_unfair_lock_lock(&lock); if (!all) all = [NSMutableDictionary new]; id p = all[key]; if (!p) all[key] = NSNull.null; os_unfair_lock_unlock(&lock);
    if (p) return p == (id)NSNull.null ? nil : p;
    MTLFunctionConstantValues *v = [MTLFunctionConstantValues new]; for (int i = 0; i < n; i++) [v setConstantValue:fix + i type:MTLDataTypeFloat atIndex:i];
    [town_lib(lib.UTF8String, NULL) newFunctionWithName:kernel constantValues:v completionHandler:^(id<MTLFunction> f, NSError *e) {
        if (!f) { MLOG("[town] own shader %s: %s", key.UTF8String, e.description.UTF8String); return; }
        [g_dev newComputePipelineStateWithFunction:f completionHandler:^(id<MTLComputePipelineState> made, NSError *e) {
            if (!made) { MLOG("[town] own shader %s: %s", key.UTF8String, e.description.UTF8String); return; }
            os_unfair_lock_lock(&lock); all[key] = made; os_unfair_lock_unlock(&lock);
        }];
    }];
    return nil;
}
static id<MTLTexture> file_texture(Town *town, unsigned w, unsigned h, MTLPixelFormat fmt, const char *path) {
    size_t stride = w * (fmt == MTLPixelFormatR8Unorm ? 1 : 4), need = stride * h, size = (need + 16383) & ~(size_t)16383;
    if (TARGET_OS_SIMULATOR || stride % [g_dev minimumLinearTextureAlignmentForPixelFormat:fmt]) return nil;      // 模拟器不许拿映射的文件当贴图，走 air_texture 的读取
    int fd = open(path, O_RDONLY);
    if (fd < 0) return nil;
    struct stat st;
    void *p = fstat(fd, &st) || (size_t)st.st_size < need ? MAP_FAILED : mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE, fd, 0);
    close(fd);
    if (p == MAP_FAILED) return nil;
    id<MTLBuffer> b = [g_dev newBufferWithBytesNoCopy:p length:size options:MTLResourceStorageModeShared deallocator:^(void *q, NSUInteger n) { munmap(q, n); }];
    if (!b) { munmap(p, size); return nil; }
    MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt width:w height:h mipmapped:NO];
    d.storageMode = MTLStorageModeShared; d.usage = MTLTextureUsageShaderRead;
    id<MTLTexture> t = [b newTextureWithDescriptor:d offset:0 bytesPerRow:stride];
    if (t) { town_keep(town, b); town_keep(town, t); }
    return t;
}
// 交给显卡就走，不在这里等它画完：都在一条队列上，先交的先画
static BOOL air_commit(id<MTLCommandBuffer> cb, const char *what) {
    [cb addCompletedHandler:^(id<MTLCommandBuffer> b) { if (b.status != MTLCommandBufferStatusCompleted) MLOG("[%s] render error %s", what, b.error.description.UTF8String); }];
    [cb commit];
    return YES;
}
// 整张表直接映射，要用哪页系统才读哪页
static const void *air_table(size_t bytes, const char *path) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return NULL;
    struct stat st;
    void *p = fstat(fd, &st) || (size_t)st.st_size != bytes ? MAP_FAILED : mmap(NULL, bytes, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    return p == MAP_FAILED ? NULL : p;
}
static id<MTLTexture> air_texture(Town *town, unsigned w, unsigned h, MTLPixelFormat fmt, const char *path) {
    id<MTLTexture> mapped = path ? file_texture(town, w, h, fmt, path) : nil;
    if (mapped) return mapped;
    MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt
                                                                                    width:w
                                                                                   height:h
                                                                                mipmapped:NO];
    desc.storageMode = path ? MTLStorageModeShared : MTLStorageModePrivate;
    desc.usage = path ? MTLTextureUsageShaderRead : MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite | MTLTextureUsageRenderTarget;
    id<MTLTexture> t = [g_dev newTextureWithDescriptor:desc];
    if (!t) return nil;
    if (path) {
        size_t stride = w * (fmt == MTLPixelFormatR8Unorm ? 1 : 4);
        FILE *f = fopen(path, "rb");
        if (!f) return nil;
        void *p = malloc(stride * h);
        BOOL ok = p && fread(p, 1, stride * h, f) == stride * h;
        fclose(f);
        if (ok) [t replaceRegion:MTLRegionMake2D(0, 0, w, h) mipmapLevel:0 withBytes:p bytesPerRow:stride];
        free(p);
        if (!ok) return nil;
    }
    town_keep(town, t);
    return t;
}
// 底图、遮挡、招牌、行人、鸟、船、货都是压好的素材箱（交接/素材格式.md）
static id<MTLTexture> larder_take(const char *file);
static id<MTLTexture> town_pack(Town *town,const char *file){
    id<MTLTexture> t=larder_take(file)?:pack_mended(g_dev,file);
    if(!t){MLOG("[town] missing %s",file);return nil;}
    town_keep(town,t);
    return t;
}
// 马上要用的箱子先在后台解好：排一条队一件件来，要的时候排到队尾去拿，正解着的等它解完，没备的拿空自己现解。同时只留一批
static NSMutableDictionary<NSString*,id<MTLTexture>> *larder;
static dispatch_queue_t larderLine(void){static dispatch_queue_t q;static dispatch_once_t o;dispatch_once(&o,^{larder=[NSMutableDictionary new];q=dispatch_queue_create("城里备图",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_UTILITY,0));});return q;}
static void larder_fill(NSArray<NSString*> *files){
    dispatch_async(larderLine(),^{[larder removeAllObjects];});
    for(NSString *f in files)dispatch_async(larderLine(),^{@autoreleasepool{id<MTLTexture> t=pack_mended(g_dev,f.fileSystemRepresentation);if(t)larder[f]=t;}});
}
static id<MTLTexture> larder_take(const char *file){NSString *f=@(file);__block id<MTLTexture> t;dispatch_sync(larderLine(),^{t=larder[f];[larder removeObjectForKey:f];});return t;}
#include "../navigation/kit.inc"
static id<MTLComputePipelineState> portPaint;
static id<MTLTexture> sign_glow(id<MTLTexture> sheet) {      // 一张招牌图集的描边和光晕，两倍大小，算一次
    MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:392 height:sheet.height / 180 * 392 mipmapped:NO];
    d.textureType = MTLTextureType2DArray; d.arrayLength = 2; d.storageMode = MTLStorageModePrivate; d.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
    id<MTLTexture> t = [g_dev newTextureWithDescriptor:d]; town_keep(town, t);
    id<MTLCommandBuffer> cb = [weatherQueue commandBuffer]; id<MTLComputeCommandEncoder> e = [cb computeCommandEncoder];
    [e setComputePipelineState:glowOnce]; [e setTexture:sheet atIndex:0]; [e setTexture:t atIndex:1];
    [e dispatchThreads:MTLSizeMake(t.width, t.height, 1) threadsPerThreadgroup:MTLSizeMake(16, 16, 1)]; [e endEncoding];
    air_commit(cb, "sign");
    return t;
}
static BOOL prepare_port(id<MTLLibrary> library) {
    NSError *err = nil;
    if (!portPaint) portPaint = town_pipe(library, @"port_ui", &err);
    town->kitNames = air_texture(town, 152, 60 * NAME_ROWS, MTLPixelFormatRGBA8Unorm, "../../towns/ports/common/names.rgba");
    town->kitMedals = air_texture(town, 180, 2340, MTLPixelFormatRGBA8Unorm, "../../towns/ports/common/porcelain.rgba");
    town->kitFittings = air_texture(town, 180, 1440, MTLPixelFormatRGBA8Unorm, "../../towns/assets/fittings.rgba");
    if (!(portPaint && town->kitNames && town->kitMedals && town->kitFittings && navOpen())) return NO;
    town->glowMedals = sign_glow(town->kitMedals);
    MLOG("[port] custom art ready");
    return YES;
}
// 全透明的一小块。原程序拿它去画，等于没画
static id<MTLTexture> town_clear(void) {
    static id<MTLTexture> none;
    if (none) return none;
    MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:4 height:4 mipmapped:NO];
    d.storageMode = MTLStorageModeShared; d.usage = MTLTextureUsageShaderRead;
    const char z[64] = {0};
    none = [g_dev newTextureWithDescriptor:d];
    [none replaceRegion:MTLRegionMake2D(0, 0, 4, 4) mipmapLevel:0 withBytes:z bytesPerRow:16];
    res_add(none);
    gate_blank(none);
    return none;
}
// 这一帧的快照；还没画到城镇底图就是空
static TownShot *town_shot(void) {
    uint64_t now = atomic_load(&g_cur_frame);
    TownShot *s = town ? &town->shot[now % WEATHER_SLOTS] : NULL;
    return s && s->frame == now && s->picture ? s : NULL;
}
static id<MTLTexture> lbCard(int k);
static id<MTLTexture> port_layer(id<MTLTexture> t) {
    TownShot *s = town_shot();
    if (!s || t.pixelFormat != MTLPixelFormatRGBA8Unorm) return nil;
    const int w = (int)t.width, h = (int)t.height;
    if (w == 708 && h == 936) { s->card = lbCard(0); return town_clear(); }
    if (w == 700 && h == 88) { s->strip = lbCard(1); return town_clear(); }
    if (w == 1064 && h == 112) { s->rack = 1; return town_clear(); }
    if (w == 182 && h == 74) return town_clear();
    // 按键提示都是这个大小。只有底栏上的归我们，船员名单之类各有各的
    if (w == 37 && h == 37) return s->rack || s->plaza ? town_clear() : nil;
    if (s->plaza && ((w == 118 && h == 130) || (w == 160 && h == 96))) return town_clear();
    if (w != 702 || h != 62) return nil;
    // 选中招牌时原程序在底下写一行建筑名：换成牌子下面我们自己的名牌，这一行收掉
    int row = signRow(streetFocus);
    if (row >= 0) {
        s->name = row == 8 ? 10 + ruinRow : signOffice && row == 6 ? 9 : row + 1;
        return town_clear();
    }
    if (s->plaza) return town_clear();
    if (!town->uiSwap[windSlot]) town->uiSwap[windSlot] = air_texture(town, w, h, MTLPixelFormatRGBA8Unorm, NULL);
    id<MTLTexture> result = town->uiSwap[windSlot];
    if (!result) return nil;
    @autoreleasepool {
        id<MTLCommandBuffer> cm = [weatherQueue commandBuffer];
        id<MTLComputeCommandEncoder> enc = [cm computeCommandEncoder];
        [enc setComputePipelineState:portPaint];
        [enc setTexture:t atIndex:0];
        [enc setTexture:result atIndex:1];
        [enc dispatchThreads:MTLSizeMake(w, h, 1) threadsPerThreadgroup:MTLSizeMake(16, 16, 1)];
        [enc endEncoding];
        air_commit(cm, "air");
    }
    return result;
}

// 着色器全应用一份，编一次留到退出
static id<MTLLibrary> air_shaders(void) {
    static id<MTLLibrary> library;
    if (library) return library;
    NSError *error = nil;
    library = town_lib("breeze", &error);
    paintWind = town_pipe(library, @"lisbon", &error);
    paintQuay = town_pipe(library, @"quay", &error);
    paintFort = town_pipe(library, @"fortress", &error);
    glowOnce = town_pipe(library, @"signGlow", &error);
    weatherQueue = g_queue;
    MTLRenderPipelineDescriptor *d = [MTLRenderPipelineDescriptor new];
    d.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
    d.vertexFunction = [library newFunctionWithName:@"flagSunV"]; flagCast = [g_dev newRenderPipelineStateWithDescriptor:d error:&error];
    d.vertexFunction = [library newFunctionWithName:@"flagV"]; d.fragmentFunction = [library newFunctionWithName:@"flagF"]; d.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA16Float; flagFace = [g_dev newRenderPipelineStateWithDescriptor:d error:&error];
    MTLDepthStencilDescriptor *near = [MTLDepthStencilDescriptor new]; near.depthCompareFunction = MTLCompareFunctionGreater; near.depthWriteEnabled = YES; flagNear = [g_dev newDepthStencilStateWithDescriptor:near];
    if (!(flagCast && flagFace && paintWind && paintQuay && paintFort && glowOnce && weatherQueue)) { MLOG("[air] shader: %s", error.description.UTF8String); library = nil; }
    return library;
}
// 里斯本三景自己的天空、海、旗、鸟
static BOOL open_lisbon(void) {
    town->routes = air_table((size_t)ROUTE_COUNT * ROUTE_FRAMES * sizeof(GullPass), "../../towns/assets/routes.f32");
    town->shore = air_table(ROUTE_FRAMES * sizeof(ShorePass), "../../towns/assets/shore.bin");
    town->skyLayers = air_texture(town, 1920, 1080, MTLPixelFormatRGBA8Unorm, "../../towns/assets/field.rgba");
    town->skyPano = air_texture(town, 2560, 448, MTLPixelFormatRGBA8Unorm, "../../towns/assets/sky.rgba");
    town->lightPass = air_texture(town, 2560, 448, MTLPixelFormatR8Unorm, "../../towns/assets/shade.r8");
    town->portSky = air_texture(town, 3072, 620, MTLPixelFormatRGBA8Unorm, "../../towns/assets/portsky.rgba");
    town->quayBase = air_texture(town, 1920, 1080, MTLPixelFormatRGBA8Unorm, "../../towns/assets/empty.rgba");
    town->pavilion = air_texture(town, 360, 270, MTLPixelFormatRGBA8Unorm, "../../towns/assets/pavilion.rgba");
    town->portChart = air_texture(town, 1920, 1080, MTLPixelFormatRGBA8Unorm, "../../towns/water/chart.rgba");
    town->fortPlate = air_texture(town, 1920, 1080, MTLPixelFormatRGBA8Unorm, "../../towns/assets/fort.rgba");
    town->shipField = air_texture(town, 1920, 1080, MTLPixelFormatRGBA8Unorm, "../../towns/assets/shipfield.rgba");
    town->gullCast = town_pack(town, "../../towns/assets/roost.pack");
    town->skiffs = town_pack(town, "../../towns/assets/skiff.pack");
    MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float width:FBW height:FBH mipmapped:NO];
    d.storageMode = MTLStorageModePrivate; d.usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget;
    town_keep(town, town->clothMesh = [g_dev newTextureWithDescriptor:d]);
    d.pixelFormat = MTLPixelFormatDepth32Float; d.width = d.height = FBS;
    town_keep(town, town->flagShade = [g_dev newTextureWithDescriptor:d]);
    d.width = FBW; d.height = FBH; d.usage = MTLTextureUsageRenderTarget; if ([g_dev supportsFamily:MTLGPUFamilyApple1]) d.storageMode = MTLStorageModeMemoryless;
    town_keep(town, town->flagDepth = [g_dev newTextureWithDescriptor:d]);
    for (int i = 0; i < 4; i++) town_keep(town, town->flagKey[i] = [g_dev newBufferWithLength:sizeof(FlMesh) options:MTLResourceStorageModeShared]);
    town_keep(town, town->flagWeave = [g_dev newBufferWithLength:(FBX - 1) * (FBY - 1) * 6 * 2 options:MTLResourceStorageModeShared]);
    uint16_t *w = town->flagWeave.contents;
    for (int y = 1; y < FBY; y++) for (int x = 1; x < FBX; x++) {
        const uint16_t a = (y - 1) * FBX + x - 1, b = a + 1, c = a + FBX, e = c + 1, six[6] = {a, b, c, c, b, e};
        memcpy(w, six, 12); w += 6;
    }
    town->clothWork = dispatch_group_create();
    return town->routes && town->shore && town->skyLayers && town->skyPano && town->lightPass && town->portSky && town->quayBase && town->pavilion && town->portChart && town->fortPlate && town->shipField && town->gullCast && town->skiffs && town->clothMesh && town->flagShade && town->flagDepth && town->flagKey[3] && town->flagWeave;
}
static BOOL open_weather(void) {
    if (town->air) return town->air > 0;
    town->air = -1;
    id<MTLLibrary> library = air_shaders();
    if (!library) return NO;
    town->harborClock = air_table(ROUTE_FRAMES * sizeof(HarborWeather), "../../towns/assets/clock.f32");
    town->seabirds = town_pack(town, "../../towns/assets/flight.pack");
    if (!town->harborClock || !town->seabirds || (!town->city && !open_lisbon()) || !prepare_port(library)) { MLOG("[air] missing art"); return NO; }
    town->air = 1;
    MLOG("[air] ready");
    return YES;
}
// 第 j 块牌子这一帧怎么挂：哪张图集、挂点、晃到几度，记进快照，上屏时画（compose.inc 的 PIECE_SIGN）。j：0～7 八块，8～15 它们选中时的亮光，16、17 是第九块和它的亮光。缺图还回 NO
static BOOL hang_sign(TownShot *s, unsigned j) {
    static const float pivots[][2] = {{84, 28}, {78, 34}, {92, 36}, {90, 60},
                                      {89, 21}, {88, 31}, {90, 5},  {84, 34}};
    const int land = atomic_load(&lbMing);
    const BOOL ninth = j >= 16, ming = !ninth && (land == 1 || (land == 2 && j % 8 == 6)), japan = !ninth && (townPack == PORT_JAPAN || townPack == PORT_OSAKA), lit = signRow(streetFocus) == (ninth ? 8 : (int)j % 8);
    if (japan && !town->kitJapan && (town->kitJapan = air_texture(town, 180, 1620, MTLPixelFormatRGBA8Unorm, "../../towns/ports/coast/edo.rgba"))) town->glowJapan = sign_glow(town->kitJapan);
    if (japan && !town->kitJapan) return NO;
    if (ming && !town->kitMing && (town->kitMing = air_texture(town, 180, 1620, MTLPixelFormatRGBA8Unorm, "../../towns/ports/coast/ming.rgba"))) town->glowMing = sign_glow(town->kitMing);
    if (ming && !town->kitMing) return NO;
    if (ninth ? j == 17 && !lit : j >= 8 && !lit) return YES;       // 没选中的不发光
    const float swing = town->harborClock[windTime].q[8 + (ninth ? 0 : j % 8)];
    s->sign[j] = ming ? town->kitMing : japan ? town->kitJapan : town->kitMedals; s->glow[j] = ming ? town->glowMing : japan ? town->glowJapan : town->glowMedals; s->lit[j] = lit;
    static const float beams[] = {13, 45, 39, 34, 24, 38, 18, 22};
    float *par = s->hang[j];
    par[2] = swing;
    if (ninth) par[0] = 90, par[1] = 2, par[3] = 64 + ruinRow + (j & 1 ? 8 : 0);      // 铁链从牌子下沿垂下来，绕最上面那一点晃
    else par[0] = japan ? 90 : pivots[j % 8][0], par[1] = japan ? beams[j % 8] : pivots[j % 8][1], par[3] = j + ((signOffice || ming) && j % 8 == 6 ? 16 : 0) + (japan || ming ? 32 : 0);      // 中国、朝鲜的王宫、总督府都是衙门，挂乌纱帽那块
    return YES;
}
#include "../ports/common/marks.inc"
static id<MTLTexture> wind_sign(id<MTLTexture> tex, uint64_t serial) {
    if (!town || windFrame != atomic_load(&g_cur_frame) || tex.width != 180 || tex.height != 180 ||
        tex.pixelFormat != MTLPixelFormatRGBA8Unorm)
        return nil;
    // 遗迹、教堂、城门（原程序 9～11 号设施）是第九块，剧情走到才出现。先认出来，
    // 不让它占前八块的次序：没有对照表的四座城是按次序认牌子的。
    int kind=facilityIndex(serial)%37;if(kind>24)kind-=25;   // 25～36 是另一套里重复的同一批图
    BOOL ruin=kind>=0&&kind<24&&kind%12>=9;
    if(!ruin&&windNum>=16)return nil;
    unsigned n;
    if(ruin){ruinRow=kind==23?3:kind%12-9;n=(signSlots&(1u<<16))?17:16;}
    else n = windNum++;
    if(!ruin&&mappedPort(townPack)){
        int mark=facilityIndex(serial);
        if(mark<0)return nil;
        int relative=mark%37-((townPack==PORT_JAPAN||townPack==PORT_OSAKA)?12:0);
        if(relative<0||relative>8)return nil;
        unsigned role=(unsigned)relative;
        if(role==7)signOffice=YES;
        n=role==8?7:role==7?6:role;
        if(signSlots&(1u<<n))n+=8;
    }
    signSlots|=1u<<n;
    TownShot *s = town_shot();
    if(s)s->office=atomic_load(&lbMing)?2:signOffice,s->ruin=ruinRow;
    return s && hang_sign(s, n) ? town_clear() : nil;
}
// 旗子这一格的样子，画进 clothMesh。布点隔四格解一次（FLAG_STEP），中间的格由显卡在前后两份之间插：旗子最快的一道褶子一秒晃一个来回多一点，插出来的差不到百分之一个像素
enum { FLAG_STEP = 4 };
static void flagSolve(Town *town, unsigned phase) {
    const float *q = town->harborClock[phase].q; const int n = phase / FLAG_STEP % 4;
    flcloth(town->flagKey[n].contents, phase, .62f * q[1] + .38f * q[2]); town->flagOf[n] = phase;
}
static void flagDraw(id<MTLCommandBuffer> cb, unsigned time) {
    const unsigned a = time / FLAG_STEP * FLAG_STEP, b = (a + FLAG_STEP) % ROUTE_FRAMES, c = (b + FLAG_STEP) % ROUTE_FRAMES; const float k = (time - a) / (float)FLAG_STEP;
    dispatch_group_wait(town->clothWork, DISPATCH_TIME_FOREVER);
    if (town->flagOf[a / FLAG_STEP % 4] != a) flagSolve(town, a);
    if (town->flagOf[b / FLAG_STEP % 4] != b) flagSolve(town, b);
    if (time == a + 1 && town->flagOf[c / FLAG_STEP % 4] != c) {      // 下一份在后台先解好；解完之前这座城不会被放掉
        Town *held = town;
        dispatch_group_async(town->clothWork, dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ flagSolve(held, c); });
    }
    MTLRenderPassDescriptor *d = [MTLRenderPassDescriptor renderPassDescriptor];
    for (int face = 0; face < 2; face++) {
        d.depthAttachment.texture = face ? town->flagDepth : town->flagShade; d.depthAttachment.loadAction = MTLLoadActionClear; d.depthAttachment.clearDepth = 0; d.depthAttachment.storeAction = face ? MTLStoreActionDontCare : MTLStoreActionStore;
        if (face) { d.colorAttachments[0].texture = town->clothMesh; d.colorAttachments[0].loadAction = MTLLoadActionClear; d.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0); d.colorAttachments[0].storeAction = MTLStoreActionStore; }
        id<MTLRenderCommandEncoder> e = [cb renderCommandEncoderWithDescriptor:d];
        [e setRenderPipelineState:face ? flagFace : flagCast]; [e setDepthStencilState:flagNear];
        [e setVertexBuffer:town->flagKey[a / FLAG_STEP % 4] offset:0 atIndex:0]; [e setVertexBuffer:town->flagKey[b / FLAG_STEP % 4] offset:0 atIndex:1]; [e setVertexBytes:&k length:4 atIndex:2];
        if (face) [e setVertexTexture:town->flagShade atIndex:0];
        [e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:town->flagWeave.length / 2 indexType:MTLIndexTypeUInt16 indexBuffer:town->flagWeave indexBufferOffset:0];
        [e endEncoding];
    }
}

// Offscreen previews have their own render target. They never borrow the
// current plate ID, animation cursor, UI state, or the live texture ring.
static void encodeWeather(id<MTLComputeCommandEncoder> enc, id<MTLTexture> src, id<MTLTexture> out,
                          int plate, unsigned time) {
    if (plate >= 11 && plate <= 13) {
        if (lastAirTime == ROUTE_FRAMES - 1 && time == 0) {
            routeIndex = (routeIndex + 1 + arc4random_uniform(ROUTE_COUNT - 1)) % ROUTE_COUNT;
            MLOG("[gull] change to route %u", routeIndex);
        }
        lastAirTime = time;
        [enc setComputePipelineState:plate == 13 ? paintFort : plate == 11 ? paintQuay : paintWind];
        [enc setTexture:src atIndex:0];
        [enc setTexture:out atIndex:1];
        [enc setTexture:town->skyLayers atIndex:2];
        [enc setTexture:town->skyPano atIndex:3];
        [enc setTexture:town->lightPass atIndex:4];
        [enc setTexture:town->seabirds atIndex:5];
        if (plate == 13) {
            [enc setTexture:town->gullCast atIndex:11];
            [enc setBytes:&town->shore[time] length:sizeof(ShorePass) atIndex:2];
            [enc setTexture:town->fortPlate atIndex:6];
            [enc setTexture:town->portChart atIndex:7];
            [enc setTexture:town->shipField atIndex:8];
        }
        if (plate == 11 || plate == 13) {
            [enc setTexture:town->clothMesh atIndex:10];
            [enc setTexture:town->pavilion atIndex:9];
            if (plate == 11) {
                [enc setTexture:town->portSky atIndex:6];
                [enc setTexture:town->skiffs atIndex:7];
                [enc setTexture:town->quayBase atIndex:8];
            }
        }
        [enc setBytes:&town->harborClock[time] length:sizeof(HarborWeather) atIndex:0];
        [enc setBytes:&town->routes[routeIndex * ROUTE_FRAMES + time] length:sizeof(GullPass) atIndex:1];
        [enc dispatchThreads:MTLSizeMake(1920, 1080, 1) threadsPerThreadgroup:MTLSizeMake(16, 16, 1)];
    }
}

static void startWind(unsigned slot, unsigned time, uint64_t frame) {
    windNum = signSlots = 0;
    signOffice=NO;
    windSlot = slot;
    windTime = time;
    windFrame = frame;
}

static id<MTLTexture> weather(id<MTLTexture> src, unsigned slot, unsigned time) {
    uint64_t frame = atomic_load(&g_cur_frame);
    startWind(slot, time, ~0ull);
    if (!open_weather()) return nil;
    if (!town->breezeRing[sceneLayer][slot]) town->breezeRing[sceneLayer][slot] = air_texture(town, 1920, 1080, MTLPixelFormatRGBA8Unorm, NULL);
    if (!town->breezeRing[sceneLayer][slot]) return nil;
    town->ringUsed[sceneLayer] = frame;
    @autoreleasepool {
        id<MTLCommandBuffer> cmd = [weatherQueue commandBuffer];
        if (harborPlate == 11 || harborPlate == 13) flagDraw(cmd, time);
        id<MTLComputeCommandEncoder> enc = [cmd computeCommandEncoder];
        encodeWeather(enc, src, town->breezeRing[sceneLayer][slot], harborPlate, time);
        [enc endEncoding];
        air_commit(cmd, "air");
    }
    windFrame = frame;
    return town->breezeRing[sceneLayer][slot];
}
