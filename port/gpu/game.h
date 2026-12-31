// 编整个游戏时每个文件最先包含的：替身的总入口
#pragma once
#include <stdarg.h>
#ifdef __cplusplus
// 苹果的头会顺带带进这些，源码里没写
#include <algorithm>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#endif
#ifdef __OBJC__
#include "kit.h"
#endif
#ifdef __cplusplus
extern "C" int gpu_rung(void);      // 手机上掉过线以后，帆影那道不画了（mtl.mm 的 ways）
extern "C" void gpu_title(bool on);extern "C" const char *gpu_title_say(void);      // 标题页底下那片海在不在画，停在那儿要记下来（mtl.mm 的 titleRead）
extern "C" int gpu_shore_bare(void);      // 这台在岸边停过，房子和树不画
extern "C" int gpu_last(void);      // 1 正用着最后一档；2 也是，可下回还有别的画法换
extern "C" int gpu_dated(void);      // 手机显卡的驱动不到 Vulkan 1.3，走老式画布通道（mtl_old.inc）。都是几年前的芯片，画面从最省的一档起步
extern "C" int gpu_unordered(void);      // 这块显卡不会“同一点按次序读回再写”：帆影、白刃战那四个着色器用替代版（mtl.mm、port/win/over.py 的 game）
#endif
