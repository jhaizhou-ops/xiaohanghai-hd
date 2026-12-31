// 城镇的显卡部分。全部城镇画面代码在这一个编译单元里；规则内核（main/kernel）只在几个固定位置叫到这里的 town_ 函数。
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#include <fcntl.h>
#include <stdatomic.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include "dm.h"
#include "nvn_obj.h"
#include "town_gate.h"
#include "packs.h"
#include "../../app/link.h"
#include "../../app/display.h"
#include "../../app/input.h"
#include "front.h"
#include <mach/mach_time.h>
#include "../../ui/logbook/tight.h"
#include "../passage/sound.inc"
#include "shed.h"
#include "places.inc"
#include "check.inc"
#include "stage.h"
#include "../flag/loom.h"
#include "watch.inc"
#include "market.inc"
#include "../passage/core.inc"
#include "../ports/live.inc"
#include "stage.inc"
#include "panel.inc"
#include "market_present.inc"
#include "screen.inc"
#include "compose.inc"
#include "present.inc"
#include "../../figure/rite.inc"
#include "../../figure/gain.inc"
#include "../../figure/proof.inc"
#include "games/scene.inc"
#import "../../play/crest/page.h"
#include "../../play/crest/sound.h"
#include "../../coasts/sailing/sounds/murmur.h"
#include "../../forge/bench.h"
#include "easelpage.inc"
#include "casinopage.inc"
#include "roll.inc"
// 整页摊开、不透、翻页的动作也做完了：底下的街景不画，同一张成品不再送，屏幕自己留着。每次上屏问一回；页面换了、收了，当场照常画
// 画原程序那条线每格开头问一回：上头有整页盖着，这一格就只走不画。交出来的新页要是透着底下、或者收了，当格就照常画
int town_hidden(void){return atomic_load(&pcOn)||casino_full()||crest_page_full()||(atomic_load(&lbCovers)&&atomic_load(&lbOpen)&&!atomic_load(&lbGlass)&&lb_solid());}
int town_rest(uint64_t frame){
    poolRest(frame);
    enum{SETTLED=40};static int seen,calm,was;const int ver=atomic_load(&lbPage),mode=atomic_load(&lbGlass);
    if(!atomic_load(&lbOpen)||ver!=seen||(mode&&!coreAir.up)||atomic_load(&rite.on)||atomic_load(&gain.on)||atomic_load(&proof.on)||crest_page_on()||bench_on()||casino_showing()||lbRaining()){seen=ver;calm=0;}else if(calm<SETTLED)calm++;
    static uint64_t quayAt;const int quay=atomic_load(&townQuay);if(!quay)quayAt=0;else if(!quayAt&&calm>=8&&lbUnmoved()&&lb_solid())calm=SETTLED,quayAt=frame;      // 码头页盖满停稳了
    const int rest=calm==SETTLED&&lb_solid(),under=rest||casino_full();if(under&&!was)shedWait=quay?NSEC_PER_SEC/4:NSEC_PER_SEC,lbSettled(),fillDrop(),quay?sheetDrop():(void)0,shedWait=NSEC_PER_SEC;was=under;
    if(quayAt&&frame>quayAt+20&&atomic_exchange(&townQuay,0))quayAt=0,logbook_tell(CORE_QUAY,1);
    if(rest&&!mode)logbook_frame(atomic_load(&lbDraws[frame%64]));return rest||(casino_calm()&&casino_full());
}
// 片元着色器要用一张贴图：给出顶替它的那张，不顶替返回空。每次绑定都会问，贴图由这边一直拿着，所以只传指针
void *town_texture(void *was, const tex_t *info) {
    town_clearout();
    id<MTLTexture> t = (__bridge id<MTLTexture>)was, other = nil;
    if ((other = rolled(t, info->serial))) return (__bridge void *)other;
    if ((other = lbGift(info->serial))) return (__bridge void *)other;
    if ((other = marketBackdrop(info->serial))) {}
    else if (t.width == 180 && t.height == 180) other = wind_sign(t, info->serial);
    else if (t.width == 1920) other = lisbon_background(t, info) ?: town_bare(t);
    else other = port_layer(t);
    id<MTLTexture> card = lbPanel(t);
    return (__bridge void *)(other ?: card);
}
// 上屏之前，把我们自己的画合到最终画面上
// 摆好的那一帧上头没有别的环节要接着画：不用先画成整张
static BOOL bare_(void) {                                   // 小游戏、仪式、换画面、画纹章、牌桌，一样都没在演，也没人要截图
    return !atomic_load(&denOn) && !atomic_load(&rite.on) && !atomic_load(&gain.on) && !atomic_load(&proof.on) && !atomic_load(&lbTurn)
        && !crest_page_on() && !bench_on() && !casino_showing() && !gate_asked() && !getenv("DM_LS_JOURNEY");
}
static BOOL alone(void) { return bare_() && !atomic_load(&lbGlass); }
static BOOL straight, plain;                                // 这一帧由 town_lay 直接画上屏幕；上一帧送上去的不归城里管，也没有别的环节在动（剧情、菜单）
// 船在海上、内核有话说：原程序画的没变，页也停稳了，上一张又确实送到了那一层，就不再合、不再送。换了屏幕要重来
static BOOL glassStill(BOOL quiet) {
    static float w, h; static int held; const Screen *s = shell_screen(); const BOOL same = s->w == w && s->h == h; w = s->w; h = s->h;
    if (atomic_load(&lbGlass) != 2 || !coreAir.up || !bare_()) { held = 0; return NO; }
    plain = YES; if (!quiet || !same || !lbGlassHeld || !gate_same() || !lbUnmoved()) { held = 0; return NO; }
    if (held < 40 && ++held == 40) fillDrop(), lbSettled();   // 停久了，四张成品也不用占着
    return YES;
}
int town_half(void) { return display_hz() == 30 && alone() && atomic_load(&plazaUp) + 8 < atomic_load(&g_cur_frame); }      // 小游戏、仪式、换画面、广场那几样照数格子走，不隔
BOOL town_laid(CGSize *canvas) { *canvas = CGSizeMake(laid.on.w, laid.on.h); return straight && !laid.same; }
void town_lay(id<MTLRenderCommandEncoder> e, MTLPixelFormat f) {
    Pile q = {.n = 0}; if (!laidOnly) q = laid.q; laidPages(&q);
    pileInk(e, &q, &laid.on, f == MTLPixelFormatBGRA8Unorm);
}
id<MTLTexture> town_present(id<MTLTexture> src, int blank, int anew, uint64_t frame, uint64_t ev_val, uint64_t ticket, const int crop[4], int *ready) {
    const int shown = laid.shown; straight = laidOnly = NO; laid.same = laid.shown = 0; laidClear();
    if (!anew) laid.shown = shown;
    const BOOL quiet = plain && !anew; plain = NO;
    id<MTLTexture> craft = bench_present();
    if (craft) src = lbPresent(craft, frame, ev_val, ticket); else
    if (!crest_page_full() && !casino_full()) {             // 画布页、牌桌整个盖住时，底下的都不用画
        if (atomic_load(&denOn) == 1 && !dnBefore && laid.town) dnBefore = flat(ticket);      // 小游戏从街上那一帧化开
        const Screen *s = shell_screen(); const BOOL still = laid.town && laid.town == town_shown() && laid.on.w == s->w && laid.on.h == s->h;
        laidOnly = still && town_hidden() && alone();       // 底下全盖着：连摆都不用摆
        if (laidOnly || town_compose(src, blank, frame, ticket)) {
            if (laidOnly || (laid.on.w == s->w && laid.on.h == s->h && alone())) {
                fillRest(); turnRest(); sheetRest(); dnBefore = nil;
                const int on = laid.shown; src = lbPresent(nil, frame, ev_val, ticket); if (laid.shown == on && !laid.same) laid.shown = 0;
                if (!atomic_load(&lbCovers)) laidOnly = NO;     // 刚好这一格收页：底下拿最近摆好的那一帧垫着
                straight = !src; return src;
            }
            src = flat(ticket) ?: src;
        } else if (alone()) {
            if (quiet && gate_same() && lbUnmoved()) { plain = YES; return nil; }      // 原程序画的没变，页也停着：屏幕上就是这一张
            plain = YES;
        } else if (glassStill(quiet)) return nil;           // 海上有话等人点：那一层自己留着最后一张
        src = den_present(src, ev_val, ticket);
        src = screenFill(src, ev_val, ticket);
        src = proofUnder(gainUnder(riteUnder(src, ev_val, ticket), ev_val, ticket), ev_val, ticket);   // 换船首像、得到珍贵物品、霸者之证的那几幕，垫在字底下
        src = turnPresent(src, ev_val, ticket);
        src = den_leave(src, ticket);
        if (atomic_load(&denOn) != 1) src = lbPresent(src, frame, ev_val, ticket);   // 小游戏自己把整页一趟画完
    }
    src = casino_present(src);
    src = crest_present(src);
    int shot_ready = *ready;
#include "../passage/capture.inc"
    *ready = shot_ready;
    return src;
}
int town_quiet(void) { return atomic_load(&lbGlass) && !atomic_load(&lbOpen) && !coreAir.up && !casino_showing(); }   // 船在海上，内核没在说话，也没翻着页
// 船在海上、内核睡下了：往后不再走 town_present，铺满画布的那几张当场放掉
void town_doze(int longer) {
    fillDrop(); laidDrop();
    if (!longer || atomic_load(&lbOpen)) return;      // 又过了两三秒还没话说：翻页、开合、换画面、剧情取景的几张成品也还掉。一句接一句说话时不来回开关
    atomic_store(&lbTurn, 0); turnRest();      // 换画面换到一半船就到了海上（开机直接在海上就是这样），往后没人来走完它，四张成品会一直占到打完仗
    lbRest(); shed(underOut, 4);
}
int town_glass(id<MTLTexture> src, uint64_t frame, uint64_t ev_val) { return lbGlassShow(src, frame, ev_val); }   // 海上值班时画面交给海面，这边不上屏
// 截图路径以 @ 开头：原样像素送进录像管道，不存图片
void town_film(const char *path, id<MTLBuffer> buf, size_t row, size_t w, size_t h, int bgra) {
#include "shot.inc"
}
// 过场的声音混进原程序送往声卡（live）和存盘的那一路
void town_mix(int live, int16_t *to, unsigned n, unsigned ch) { murmur_mix(live, to, n, ch); passage_mix(live ? &passage_live_voice : &passage_dump_voice, to, n, ch, coreAir.loud / 1000.f); den_mix(live, to, n, ch); crest_mix(live, to, n, ch, coreAir.loud / 1000.f); casino_mix(live, to, n, ch, coreAir.loud / 1000.f); }
_Atomic unsigned long long dm_ls_pcm;
