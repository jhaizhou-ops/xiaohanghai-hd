// 帆上手绘那幅画：几笔线、几个印、几个字 → 一张透明底的图。界面上画板和船上的帆用同一张
#pragma once
#include "plan.h"
#include <CoreGraphics/CoreGraphics.h>
#ifdef __OBJC__
#import <Metal/Metal.h>
#endif
namespace forge {
void draw(CGContextRef,const Art&,float size);                           // 画在左上角为原点、size 见方的地方
void sketch(CGContextRef,const char *path);                              // 把 SVG 写法的一条路放进当前路径
void drawStamp(CGContextRef,const char *word,CGRect,uint32_t ink);
#ifdef __OBJC__
id<MTLTexture> picture(id<MTLDevice>,id<MTLCommandQueue>,const Art&);     // 同一张画，做成贴图；没画过是空
#endif
inline const char *const STAMPS[]={"骷髅","星","月","锚","心","王冠","太阳","十字"};constexpr int STAMP=8;
}
