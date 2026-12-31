// 前端把按键和摇杆交给原版程序的口子（hle_hid.c）。按钮的位和任天堂 nn::hid::NpadButton 一致，摇杆 ±32767，右和上为正
#pragma once
#include <stdint.h>
enum {
    DM_BTN_A = 1u << 0, DM_BTN_B = 1u << 1, DM_BTN_X = 1u << 2, DM_BTN_Y = 1u << 3,
    DM_BTN_LS = 1u << 4, DM_BTN_RS = 1u << 5, DM_BTN_L = 1u << 6, DM_BTN_R = 1u << 7,
    DM_BTN_ZL = 1u << 8, DM_BTN_ZR = 1u << 9, DM_BTN_PLUS = 1u << 10, DM_BTN_MINUS = 1u << 11,
    DM_BTN_LEFT = 1u << 12, DM_BTN_UP = 1u << 13, DM_BTN_RIGHT = 1u << 14, DM_BTN_DOWN = 1u << 15,
};
#define DM_STICK_MAX 32767
void dm_input_set(uint64_t buttons, int32_t lx, int32_t ly, int32_t rx, int32_t ry);     // 键盘：眼下按着的
void dm_pad_set(uint64_t buttons, int32_t lx, int32_t ly, int32_t rx, int32_t ry);       // 手柄：眼下按着的
void dm_script_set(uint64_t buttons);                                                    // 走查脚本：眼下按着的，0 就是全松开（ctl.c）
void dm_press(uint64_t buttons);                                                         // 替玩家按一下，原程序读到一次就松
void dm_input_hold(int on);                                                              // 原程序睡着：这期间的按键不算，也不攒着
