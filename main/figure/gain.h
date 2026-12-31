// 得到船首像、珍贵物品的那一屏：旧帆布盖着，看得出轮廓；光打下来，布被扯走，亮名字。实时画，垫在整页底下，字由 page.h 画在上面。
// 和 rite.h 那一幕是一件事的两半：这里揭开的雕像，就是到船厂吊上船头的那一件，同一份网格、同一层金。
#pragma once
#define GAIN_PULL 1.35                                              // 第几秒开始扯布
#define GAIN_OPEN 2.05                                              // 第几秒露出来，光最亮
#define GAIN_NAME 2.45                                              // 字从第几秒起出来
void gain_open(int item,int kind);                                  // item：物品号；kind：像 0–11，不是船首像给 -1。马上就回，后台去读
double gain_clock(void);                                            // 演到第几秒；还没读好是 -1，读不出来是 -2
void gain_skip(void);                                               // 直接看揭开以后
void gain_close(void);
