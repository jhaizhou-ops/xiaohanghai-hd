// 剧情画布底下铺着的画：哪几张（最多三张，叠化时会有两张）、各取了哪一块、什么颜色和浓淡、脸在哪（头顶、最左、最右，没有脸是 -1）；over 是画上面的字和对话，透明底子；cut 是切掉画面一侧的斜线（横竖两个系数和界，画布坐标，大于界的那一侧全黑），屏幕多大就切多大。画架记（easel.m），上屏时合（screen.inc）
#pragma once
#import <Metal/Metal.h>
@interface Under:NSObject{@public id<MTLTexture> pic[3],over;float uv[3][4],ink[3][4],face[3][3],cut[4][4];int n,cuts;uint64_t at;BOOL live,fresh;}
@end
extern Under *underNow;                                    // 正要上屏的这一帧的，只在上屏那条线上看；空的就是没有
// 屏幕四周没有画的地方怎么铺：照镜子化开；纯色底，边上什么颜色就铺什么颜色；整幅画放大盖满；带框海图，框贴屏幕边，图放大盖满
// 铺法跟着画走：画布上整张铺了哪张画，就是哪一种，整张拷给别的画布时一起带过去（easel.m）。认不出来历的一律化开
enum{EDGE_BLUR,EDGE_FLAT,EDGE_COVER,EDGE_FRAME,EDGE_NONE};      // 最后一种只在画布上记着：眼下是纯色，还没铺画，上屏当化开
extern int town_edge(uint64_t serial);                     // 这张图该用哪一种，-1 是认不出（screen.inc）
extern int edgeNow;                                        // 正要上屏的这一帧用哪一种，只在上屏那条线上看
extern _Atomic int underOn;                                // 屏幕不是 16:9 才记
