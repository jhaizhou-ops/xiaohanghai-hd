// 画面设置：全屏还是窗口，画质四档。只有电脑上有；手机、平板、安卓上 display_here() 是 0，设置里不出这两行，画质永远是性能模式。
// 三档是 作者 2026-12-25 定的，玩家自己选，Mac 和 Windows 一套：性能模式＝和手机一样的画法（1080P 的 75%，海战 65%）；1080P＝满 1080P 不缩；4K＝照窗口的真实像素，最大 3840×2160。
// 第四档“老电脑”（2026-12-30，内测 某位玩家 的 i7-10510U 核显，性能模式缩到最小还要 78 毫秒一张）：锁每秒三十张，看不清的少算。省在哪几样见 sea.h 的 lean。只由玩家自己选，不替 TA 换。
// 头一次打开：处理器自带的显卡给性能模式，别的给 1080P；以后记着玩家选的。哪一档赶不上 60 帧都自动往小里画，设置里仍写玩家选的那档。
// 四处设置（标题、城里功能页、海上、海战）都调这里，别处不许直接叫 toggleFullScreen:。实现在 display.inc，跟着 input.m 编。C、C++、Objective-C 都能包含，哪个线程都能调。
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
int display_here(void);                                      // 这台机器有没有这两样
int display_full(void);                                      // 眼下是不是全屏
void display_full_set(int on);                               // -1 是换到另一样。系统切完以后自己记下来，下回开还是这样
enum{LOOK_FAST,LOOK_1080,LOOK_4K,LOOK_OLD,LOOKS};              // 设置里按 性能模式→老电脑→1080P→4K 转着圈换
int display_hz(void);                                        // 一秒画几张：老电脑那档 30，别的 60。船速、日子、动画都按过去的时间走，不许按张数算
int display_fine(void);                                      // 现在是哪一档 LOOK_*。怎么画见 coasts/sailing/source/budget.hpp
void display_fine_set(int look);                             // -1 换到下一档，-2 上一档，转着圈来。当场生效：换完在主线程发一声 DISPLAY_TURNED
void display_fine_say(char *to,int n);                       // 设置里那一行右边写的字，UTF-8。窗口不到 4K 的，4K 那档写明实际画多大
void display_sized(int w,int h);                             // 窗口现在多少像素：fill.inc 每回量窗口时报来，上面那句话要用
unsigned display_turns(void);                                // 两样一共换过几回：画着这两行的页看它变了就重画
void display_window(void *window);                           // 主窗口摆出来以前交来一次：放回上次的大小和位置；上次是全屏，亮出来以后接着切过去
void display_turned(int full);                               // 外壳在系统切完以后说一声：现在是全屏还是窗口。Mac 上 display.inc 自己听系统的，Windows 由 port/gpu/kit_win.inc 叫
int display_drag(void);                                      // 按住拖转头朝哪边转：1 画面跟着手走，-1 往哪边拖看哪边。没有鼠标的机器永远是 1
void display_drag_flip(void);                                // 换过来，记进偏好
int display_calm(void);                                      // 系统里开了“减弱动态效果”（Windows 是关了动画，安卓是动画调成 0）
#define DISPLAY_TURNED @"画质换了"
#ifdef __cplusplus
}
#endif
