// 赌场那一屏（play/casino/room.m）接到上屏、触摸和声音。由 town.m 包含一次
#import "../../play/casino/room.h"
static uint64_t casino_tap(void){extern int lb_tap(float*,float*);float x,y;return casino_showing()==1&&lb_tap(&x,&y)?(uint64_t)1<<63|(uint64_t)(x*65535)<<16|(uint64_t)(y*65535):0;}
static uint64_t casinoTap;
static int casino_calm(void){                              // 每次上屏先走一步牌局；1 是画面没变，屏幕留着上一张
    if(!casino_showing())return 0;extern _Atomic uint64_t lbPen;const Screen *s=shell_screen();casinoTap=casino_tap();return casino_still(s,density(s),now_ns()*1e-9,atomic_load(&lbPen),casinoTap);
}
static id<MTLTexture> casino_present(id<MTLTexture> src){
    if(!casino_showing())return src;extern _Atomic uint64_t lbPen;const Screen *s=shell_screen();
    return casino_draw(g_queue,^id<MTLLibrary>{NSError *e=nil;id<MTLLibrary> l=town_lib("casino",&e);if(!l)MLOG("[赌场] 着色器 %s",e.description.UTF8String);return l;},s,density(s),now_ns()*1e-9,atomic_load(&lbPen),casinoTap,src);
}
