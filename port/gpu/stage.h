// Windows 的窗口、键鼠手柄（window.cpp）和上屏（mtl.mm 末尾）给开船主程序（stage.mm）用的口子。画布坐标和正式游戏一样：中间那块 1920×1080，左上角是原点
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
// 动作：0～ACT_N 是 main/app/input.h 那张表里的；那张表没有的（帆、停船、鼠标手势）排在 100 往后
enum{DO_SAIL=100,DO_STOP,DO_RESUME,DO_ZOOM,DO_DOWN,DO_MOVE,DO_UP,DO_WHEEL};
typedef struct{int act;float v,x,y;int again;}StageDo;       // v 往哪边、多少；x y 鼠标在画布上哪里；again 是按住不放的连发
void *stage_window(const char *title,const char *hint);      // 开窗口，消息循环自己一条线程；hint 是海画出来之前写在窗口里的话
void stage_hint(const char *hint);
int stage_next_do(StageDo *d);
void stage_poke(int what,int a,int b);                       // 自检：给自己的窗口发真消息。what 0 按一下键 a；1 在画布 a,b 点一下；2 从中间拖 a,b；3 滚轮 a 格；4 缩成图标再还原
void stage_size(int *w,int *h);                              // 客户区像素
int stage_shown(void),stage_closed(void);                    // 没缩成图标；玩家关了窗口
double stage_hz(void);                                       // 窗口所在那块屏一秒刷几次
double stage_now(void);void stage_until(double t);           // 秒；睡到某一刻
// 上屏
void stage_glass(void);                                      // 造显卡设备之前叫一次：要上屏
extern double stage_hold,stage_ready;                       // 上屏那批活几时交（0 是做完就交）；处理器几时就做完了
double stage_wait(int back);                                 // 等到倒数第几张真的上了屏（1 是上一张），给出那一刻；没有就 0
void stage_reel(const char *path,int every);                 // 录：每几张存一张，720 高，NV12 裸数据（ffmpeg -f rawvideo -pix_fmt nv12）
#ifdef __cplusplus
}
#endif
#ifdef __OBJC__
MTLPixelFormat stage_format(void);                           // 屏幕那张图是什么格式
id<CAMetalDrawable> stage_drawable(void *window,int w,int h); // 下一张画到哪；窗口正变大小时可能没有
#endif
