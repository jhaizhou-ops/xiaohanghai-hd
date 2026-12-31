// kit.mm 和 mtl.mm 之间的口子
#pragma once
#include "kit.h"
#include <atomic>
#include <vector>
@class KitCanvas;
@interface KitDrawable:NSObject<CAMetalDrawable>{@public KitCanvas *canvas;CALayer *home;NSUInteger no;double at;std::vector<void(^)(id<MTLDrawable>)> seen;}@end
void kit_hang(KitDrawable *d);                               // 画它的那批活交了：摆上去
bool kit_done(uint64_t batch);                               // 第几批活显卡做完没有
uint64_t kit_batch(id<MTLCommandBuffer> c);                  // 交上去以后问：这是第几批
