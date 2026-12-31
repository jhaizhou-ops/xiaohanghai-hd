// 内核和前端之间的约定。前端在应用里是 towns/host/front.m，不开窗的是 port/win/front.c
#pragma once
#include <stdint.h>
// ---------- 前端实现，内核来叫 ----------
void front_run(void (*guest)(void));                       // 跑原版程序的主函数
void *front_metal_layer(void);                             // 画面交到哪一层（CAMetalLayer），没有窗口还空
int front_window_covered(void);                            // 那一层收着、看不见：不等屏幕，自己按钟点走
int front_display_pixels(int *w, int *h);                  // 那一层有多少像素，还没摆上还 0
int front_screen_max_fps(void);                            // 屏幕眼下一秒最多几格
int front_screen_capable_fps(void);                        // 这块屏幕本来一秒最多几格
int front_screen_variable_refresh(void);                   // 刷新率能不能随画面变
void front_save_failed(int why);                           // 存档没写成，why 是 errno；这一次整个作废，上一份完好。在原程序的线程上叫，不许停
// ---------- 内核实现，前端来叫 ----------
typedef struct { uint32_t id; float x, y; } dm_touch;      // 一根手指点在画面的几分之几，左上角起
void dm_touch_set(const dm_touch *t, int n);               // 手指按下、挪动、抬起都把眼下按着的整组报一遍，0 根就是全抬起了
