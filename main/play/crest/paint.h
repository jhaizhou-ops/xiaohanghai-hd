// 纹章的记录和画法。坐标 0–1024，正中 512，y 向下。同一份记录在哪台机器上重画都一样：随机数带种子。
// 算法逐句照 交接/试玩/纹章/paint.js，改这里要两边一起改。
#pragma once
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#include "crest.h"
enum{CREST_SIZE=1024,CREST_DYES=8,CREST_BOLTS=6,CREST_PLATES=10};
extern const uint8_t CREST_DYE[CREST_DYES][3],CREST_BOLT[CREST_BOLTS][3];
extern const uint8_t CREST_NEAR[CREST_BOLTS];              // 每卷布上哪几种颜料会认不出来（一位一种）：给它们镶一道细边。48 种搭配逐个看过定的，见 交接/交付/城镇.md
extern const char *const CREST_PLATE[CREST_PLATES];        // 花样的名字，也是记录里的 n
typedef struct{double x,y,w;}CrestDot;                     // 一个点，和笔那时的粗细
// 记录里的一条。定了就不再改：要改就抄一份换掉，退一步才退得回去
@interface CrestItem:NSObject{@public
    char k;                                                // s 笔画 e 湿布 d 花样 f 对折 m 居中 p 一张小图（收来的，tile.h）
    int b,c,a,o,f,plate;                                   // 哪支笔、哪种颜色；对折的方向、印自哪半边；花样翻没翻面、是哪一张
    unsigned e;double z,x,y,s,r;                           // 种子；笔放大几倍；花样或居中的位置、大小、转角
    NSData *p;NSArray<CrestItem*> *w;                      // 一串 CrestDot；花样自己的擦痕
    NSData *map;                                           // 小图，压着的
}
-(CrestItem*)twin;                                         // 抄一份
-(int)dots;-(const CrestDot*)dot;
@end
typedef struct{int base,flag,edge,hem,lay;}CrestDress;     // 帆布、旗布是哪一卷，镶边哪种颜色，几道，怎么摆
NSArray<CrestItem*> *crest_parse(NSData *json,CrestDress *dress);   // 认不得是 nil。和网页的 localStorage.crest1 同一种写法
NSData *crest_write(NSArray<CrestItem*> *items,const CrestDress *dress,unsigned seq);
NSData *crest_tile(CGContextRef c,size_t most);              // 画好的画布（1024）压成小图，不超过 most 个字节；太碎就抹掉零碎、再不行缩小格子
// ---------- 画布 ----------
enum{CREST_PALE=127,CREST_DARK=128};                       // 细边两种颜色，各管哪几种颜料：白颜料镶深褐，别的镶米白
uint8_t *crest_rim(CGContextRef c,unsigned dyes);          // 给这几种颜料镶边：和画布一样大，每一点镶几成（0–255），用完 free；没用到这几种颜料是 NULL
void crest_under(CGContextRef c,const uint8_t *rim,int dark);          // 垫到颜料底下
typedef struct{CGContextRef c,tmp;int n;}CrestCloth;       // n 见方的一张和一张草稿
CrestCloth crest_cloth(int n);void crest_uncloth(CrestCloth *q);
void crest_render(CrestCloth *q,NSArray<CrestItem*> *items);       // 从空布画起
// 画好的整套（1024 到 16 七级）压着留一份，盘上也存着。一笔笔重画，手机上一枚要好几秒：进画架、给船印帆都先来问，是同一枚就直接拿。key 是“画了什么”，算一回要过一遍所有的点，传着用
NSData *crest_key(NSArray<CrestItem*> *items);             // 空的是 nil
BOOL crest_made(CrestCloth *q,NSData *key);                // 有就填进去；没有是 NO
void crest_bake(CrestCloth *q,NSData *key);                // 这一级画好了，留下。没画完的不许交
void crest_shelve(NSData *key);                            // 七级齐了，存盘
int crest_whole(NSData *key);                              // 这一枚七级都有现成的
void crest_paint(CrestCloth *q,NSArray<CrestItem*> *items,NSData *key);   // 1024 那张：有就拿，没有就画，画完留下。同一枚别处正画着，等它画完拿现成的，不画两遍
unsigned crest_peek(CrestCloth *q,NSData *key,unsigned seen);      // 这一枚正画着，抄一份画到哪儿的；回第几份，没有更新的回 seen
BOOL crest_halve(CrestCloth *to,CrestCloth *from,NSArray<CrestItem*> *items);     // 从大一倍的那张缩出来；缩不得（有细线）是 NO
void crest_add(CrestCloth *q,CrestItem *it,CGContextRef wet);      // 接着画一条。wet：512 见方，记哪里还湿着，可以空
void crest_copy(CGContextRef to,CGContextRef from);
void crest_stencil(CrestCloth *q,CrestItem *d,double grow);        // 扑花样。grow 小于 1 是从中间往外扑到一半
@interface CrestPen:NSObject                               // 一支笔：点一个个喂进来，喂多少画多少；重画时一次喂完，结果一样
-(instancetype)initWith:(CrestItem*)it;
-(void)feed:(CrestCloth*)q wet:(CGContextRef)wet done:(BOOL)done;
@end
CGImageRef crest_pounce(void);                             // 扑花样时一团团的浓淡
CGPathRef crest_plate(int i);                              // 花样的轮廓，自己的坐标 0–1000
int crest_plate_of(const char *n);
double crest_rnd(uint32_t *s);                             // 0–1
// ---------- 船那边看到的 ----------
void crest_ink(CGContextRef c,const double rgb[3],double a,int stroke);   // 把摆好的路径描出来或填上，几条线程一起画也不串色
void crest_wear_sewn(NSArray<CrestItem*> *items,const CrestDress *dress,void (^sew)(CGContextRef c));   // 同下，大的两级上另画一圈针脚（坐标照 1024，在后台叫）：退远了自然看不见
int crest_settled(void);                                   // 要换的都换好了
void crest_wear(NSArray<CrestItem*> *items,const CrestDress *dress);   // 换上这一枚：后台画好贴图，和样子一起换。items 空就是没画过
