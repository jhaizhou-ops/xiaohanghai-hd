// 苹果的手柄接口（GameController）换成我们的按钮位
#pragma once
#import <GameController/GameController.h>
#include "dm_input.h"
// 钮上印的字照任天堂的排法（A 在右、B 在下）。苹果给任天堂手柄的品类名里都带 Switch
static inline int dm_pad_labelled(GCController *c) { return [c.productCategory containsString:@"Switch"]; }
// 哪家的手柄都按印的字算：印着 A 的就是 A。索尼的叉、圈、方、三角，苹果报作 A、B、X、Y
static inline uint64_t dm_pad_face(GCExtendedGamepad *g) {
    return (g.buttonA.isPressed ? DM_BTN_A : 0) | (g.buttonB.isPressed ? DM_BTN_B : 0) | (g.buttonX.isPressed ? DM_BTN_X : 0) | (g.buttonY.isPressed ? DM_BTN_Y : 0);
}
