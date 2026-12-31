// 捏船台：一条船、能拖的把手、底下一条纸上此刻有哪些东西。只管事，不管长什么样：字、纸、按钮由叫它的那一页画，三维那一张由 bench_draw 出
// 哪个线程都能叫。坐标一律是画面的几分之几，左上角 0,0
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum{BENCH_ICON=0,BENCH_MAT,BENCH_CLOTH,BENCH_RAINBOW,BENCH_STAMP,BENCH_BAR,BENCH_NOTE,BENCH_DYE};      // 一件东西是什么：线条图标、材质、布色（a 底 b 条纹 n 几条）、调色、印章、竖线、说明、调色条
typedef struct{const char *word,*ink;int kind,on,n;uint32_t a,b;}BenchItem;      // ink：图标的线，42×34 的格子里，写法和 SVG 的 path 一样
enum{BENCH_BONES,BENCH_SAILS,BENCH_POWER,BENCH_HOUSE,BENCH_CLAY,BENCH_GUNS,BENCH_LIGHT,BENCH_SKIN,BENCH_PAGES};
void bench_home(const char *plan);                          // 这条船自己的起手图纸，开台前交：没捏过的从它开始，“换一条”里也有它
void bench_open(const char *plan);                          // 空的就从起手图纸开始，连它也没有就从一条盖伦开始
void bench_close(void);                                     // 收摊，贴图和船模都还掉
int bench_on(void);int bench_ready(void);                  // 开着没有；台上的船画出来没有
char *bench_plan(void);                                     // 眼下的图纸，用完 free
void bench_pick(void);                                      // 底下换成几条起手的，挑一条从它捏起；再叫一回收起来
void bench_load(const char *plan);                          // 换成这张图纸，能撤销
int bench_swaps(void);                                      // 整条换过几回（挑起手的、收图纸）
unsigned bench_seq(void);                                   // 底下那条纸、撤销、提示要重画了就变
int bench_page(void);const char *bench_page_name(int i);void bench_turn(int page);
int bench_items(const BenchItem **to);                      // 到下回叫它以前一直有效
void bench_hit(int i);void bench_dye(float x,float y,int done);uint32_t bench_ink(void);      // 点一件；在调色条上划到哪儿（0–1）；眼下调的颜色
int bench_can(int redo);void bench_back(int redo);          // 撤销、重做
const char *bench_said(double *age);                        // 刚说的一句，几秒以前说的；没有回空
// 手指：先交给船，落在纸、按钮上的（shield 圈出来的几块，x y w h）不收。回 1 是收了
void bench_shield(const float (*rects)[4],int n);int bench_touch(int finger,int kind,float x,float y,double t);      // kind 和 crest 的一样：1 按下 2 挪 3 抬起 5 断了
void bench_wheel(float turn,float lift,float zoom);         // 键盘、手柄、滚轮：转、抬、推近（大于 1 是近）
// 画帆：左边一张布，右边看着船
void bench_edge(float left);                                // 画面左边让开多宽（灵动岛），高算 402。不叫就不让
int bench_easel(void);void bench_word(const char *word);    // 正画着；要写的字
int bench_asks(void);                                       // 问一回就清掉。1：要玩家打几个字，打完交 bench_word；2：点了“收图纸”，要挑一张图；3：点了“原来的船”，要换回船厂的样子
void bench_extras(int photo,int plain);                     // “换一条”里要不要“收图纸”（这个平台挑得了图）、“原来的船”（捏过，有得换）
char *bench_scan(const char *path);                         // 从一张晒船图里认出图纸，用完 free；认不出回空。慢，别在画面那条线上叫
void bench_specs(float *metres,float *beam,float *draft,float *tons,int *guns,int *masts);
#ifdef __OBJC__
#import <Metal/Metal.h>
#import <CoreGraphics/CoreGraphics.h>
CGImageRef bench_portrait(void);                            // 给眼下这条船拍一张，不带把手和纸。船还没长好回空
int bench_codes(CGImageRef *to,int most);                   // 图纸压成几块码（最多 16），一格一个像素；帆上画得太满装不下回负数：要擦掉百分之几。都要自己放
id<MTLTexture> bench_draw(int w,int h,double now);          // 画一张，回成品；船还没长好回空
void bench_icon(CGContextRef c,const BenchItem *i,CGFloat side,int on);      // 把图标或色块画在左上角为原点、42×34（色块 side 见方）的地方
void bench_ramp(CGContextRef c,CGFloat w,CGFloat h,CGFloat *x,CGFloat *y);int bench_cloth(CGContextRef c,CGRect *at);
#endif
#ifdef __cplusplus
}
#endif
