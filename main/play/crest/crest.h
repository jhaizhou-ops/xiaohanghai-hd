// 玩家手绘的纹章。一枚用在全船队的帆和旗上。画法、规矩见 交接/创新/纹章.md；这一份是给船看的，画布页用的在 paint.h。
// 下面两个函数任何线程都能叫。改了就给一张新贴图，不在旧的上面改；贴图和样子一起换，重画的时候照旧还旧的那张、旧的 seq。
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct{
    unsigned seq;                                          // 每改一次加一。0 是没画过：船照现在的画
    float sail[3],edge[3],flag[3];                         // 帆布、镶边、旗布的颜色，sRGB，0–1
    int hem,lay;                                           // 镶几道边 0–2；0 一枚大的 1 满帆小花
    float reach;                                           // 颜料离正中最远多少：1 是内切圆，最多 1.414。摆的时候按 max(1,reach) 留地方，不要照它放大
}CrestLook;
void crest_look(CrestLook *to);                            // 抄一份
#ifdef __OBJC__
@protocol MTLTexture,MTLDevice;
// 1024 见方，RGBA8Unorm_sRGB，带全套小图。透明处露帆布；预乘在线性里做过，取样出来按 帆布×(1−a)＋颜料 混。正中是圆心，uv=q*.5+.5，y 向下。没画过是 nil
id<MTLTexture> crest_texture(id<MTLDevice> dev);
#endif
#ifdef __cplusplus
}
#endif
