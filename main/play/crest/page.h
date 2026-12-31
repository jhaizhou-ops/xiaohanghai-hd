// 画布页：绷着帆布的木架、三支笔、花样、颜料，画完一针针缝上帆。照 交接/试玩/纹章/ 的摆法和手感。
// 手势、画面都在上屏线程上走（自己的一条串行队列），游戏那边只管等它收场。
#pragma once
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "../../app/screen.h"
enum{CREST_DOWN=1,CREST_MOVE,CREST_UP,CREST_HOVER,CREST_LOST};
enum{CREST_BACK=1,CREST_UNDO,CREST_SEW,CREST_LEFT,CREST_RIGHT,CREST_YES,CREST_AIM_L,CREST_AIM_R,CREST_AIM_U,CREST_AIM_D,CREST_PICK};      // AIM：键盘、手柄挑哪一件，PICK 就是点它   // 左、右：把案子推到旁边那一段；缝好以后 YES、SEW 是满意，BACK 是接着改
void crest_page_open(NSData *json,void (^keep)(NSData *json));   // json：上回画的，没有是 nil；每改一下 keep 一次，在后台叫
void crest_page_past(NSArray<NSDictionary*> *(^read)(void),void (^spare)(NSData *json));      // 从前画的：开页以后交。read 还回留过底的，新的在前，每枚 at（毫秒）和 json；spare 是换掉身上这枚之前先留底。都在后台叫。不交就没有那块旧布
void crest_page_door(void (^pick)(void (^then)(NSString *path)),void (^give)(NSString *path,void (^then)(NSString *words)));      // 晒纹章、收纹章：挑一张图、把图交到玩家手上，都在主线程叫。开页以后交，不交就没有这两样
int crest_page_on(void);                                   // 0 没有 1 开着 2 正化回去
int crest_page_full(void);                                 // 整屏都是这一页，底下的不用画
void crest_page_touch(int finger,int kind,float x,float y,float force,double t);   // x、y 是画面的几分之几；force 笔的轻重，手指给 0；t 秒，和 crest_page_draw 的 now 同一个钟
void crest_page_key(int what);                             // 键盘、手柄
id<MTLTexture> crest_page_draw(id<MTLCommandQueue> q,id<MTLLibrary> (^lib)(void),const Screen *s,float density,double now,id<MTLTexture> under);   // 画一帧，还回成品
// 升帆出海：页面告诉游戏线程“船画成什么样”，那边拿船台那套画好交回来。单位是画布上的点
typedef struct{float px,x,y,turn,time,top,slack;int look;}CrestSail;    // 一个船身单位几个点；船身正中的水线落在哪；船头朝向；第几秒；上层帆收起几成、帆瘪几成。look：这张不上屏，只为量桅顶和纹章在哪，量完交 crest_page_found
typedef struct{float stern,bow,half;}CrestHull;              // 船尾、船头离船身正中多远，半宽，船身单位
void crest_page_hull(const CrestHull *h);                  // 有船可开：开页以后随时可以交。不交，收尾就停在帆升起来那一刻
void crest_page_found(const CrestSail *as,float top,const float badge[4]);   // look 那张量出来的：船最高的一点在第几行；最大那枚纹章的圆心和横、竖半径，没有是 NULL
int crest_page_wants(CrestSail *to);                       // 1：要一张新的
void crest_page_shipped(const void *rgba,int w,int h,const CrestSail *as,double ms);   // 画好了，照 as 画的，花了几毫秒；画不出来交 NULL
