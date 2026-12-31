// 触屏。原版程序每拍问一次有几根手指、最后一根在哪（只看这两样，main 0x71fcc），坐标按 1280×720 的屏幕算。
// 手指先问过纹章页，再换成原程序画面里的位置，再问翻开着的整页，都不要才归原程序。前端只报一根手指：两指是缩放，在 app/ios/view.m 就分走了。
#include "hle.h"
#include "front.h"
int crest_fingers(const dm_touch *t, int n);               // towns/host/easelpage.inc：开着纹章页，手指全归它
int town_where(float *x, float *y);                        // towns/host/screen.inc：还回 0，点在原程序的画面外头
int lb_touch(float x, float y, int down);                  // ui/logbook/bridge.c：有整页翻开着，手指归它
int lb_holds(void);                                        // 同上：有一页翻开着、或正在画
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int down, unread, gap; static float at[2];          // unread：按下以后原程序还没看过；gap：抬起过，下一次先答没有手指，免得两下连成一下
// eaten：这根手指已经归了整页，抬起来以前都不给原程序；told：上一次答的是有手指
static int eaten, told;
void dm_touch_set(const dm_touch *t, int n) {
    pthread_mutex_lock(&lock);
    float x = 0, y = 0; int on = !crest_fingers(t, n) && n > 0;
    if (on) { x = t->x; y = t->y; on = town_where(&x, &y); }
    if (lb_touch(on ? x : 0, on ? y : 0, on) && on) eaten = 1;
    if (n <= 0) eaten = 0;
    if (eaten) on = 0;
    if (on) { unread |= !down; at[0] = x; at[1] = y; } else if (down && !unread) gap = 1;
    down = on; pthread_mutex_unlock(&lock);
}
typedef struct { int64_t nth; int32_t n, _0; struct { int64_t dt; uint32_t attr, id; int32_t x, y, w, h, turn, _1; } finger[16]; } Touches;
_Static_assert(sizeof(Touches) == 0x290, "nn::hid::TouchScreenState<16>");
static int32_t dot(float v, int size) { const int32_t i = v * size; return i < 0 ? 0 : i >= size ? size - 1 : i; }
// 原程序在城里每拍都来问一次触屏，隔久了就是它那条线真停住了，画面、按键都跟着停。停过 200 毫秒写一行，说眼下是哪一屏；最多写六十行。船在海上时它本来就睡着，五秒以上的不算
// STALL=毫秒：走查用，换一条线，不限行数
extern const char *_Atomic lbWho;
static void stalled(void) {
    static uint64_t was; static int told, least; const uint64_t t = now_ns(), ms = was ? (t - was) / 1000000 : 0; was = t;
    if (!least) { const char *e = getenv("STALL"); least = e && atoi(e) > 0 ? -atoi(e) : 200; }
    if (ms < (uint64_t)abs(least) || ms > 5000 || (least > 0 && told >= 60)) return;
    told++; LOG("[顿] 停了 %llu 毫秒，%s", (unsigned long long)ms, lbWho);
}
HLE_FORCE("_ZN2nn3hid19GetTouchScreenStateILm16EEEvPNS0_16TouchScreenStateIXT_EEE", "触屏：手指由前端报来", void, h_touch, Touches *o) {
    stalled(); static int64_t nth; memset(o, 0, sizeof *o); pthread_mutex_lock(&lock); o->nth = ++nth;
    // 整页在等的时候，原程序一律问不到手指。光拦新按下的不够：页翻开前一瞬按下、还没递过去的那一点，会在这一页里头让原程序又开一家店，
    // 里头那家合上，外头这页就再也等不到按键（内测：流行那天进广场出不来）。原程序已经看见按下的，挪到左上角再抬，免得算成点了一下
    if (lb_holds()) { if (down) eaten = 1; down = unread = gap = 0; o->n = told; told = 0; pthread_mutex_unlock(&lock); return; }
    if (gap) gap = 0;
    else if (down || unread) { unread = 0; o->n = 1; o->finger[0].x = dot(at[0], 1280); o->finger[0].y = dot(at[1], 720); }
    told = o->n;
    pthread_mutex_unlock(&lock);
}
HLE_FORCE("_ZN2nn3hid21InitializeTouchScreenEv", "触屏：用不着准备", void, h_touch_init, void) {}
// 点、拖、捏这些手势，原程序算出来以后没有一处去读（那 0x70 字节里只读按没按着和坐标），答一个也没有
HLE_FORCE("_ZN2nn3hid17InitializeGestureEv", "手势：没有", void, h_gesture_init, void) {}
HLE_FORCE("_ZN2nn3hid16GetGestureStatesEPNS0_12GestureStateEi", "手势：没有", int, h_gesture, void *o, int n) { (void)o; (void)n; return 0; }
