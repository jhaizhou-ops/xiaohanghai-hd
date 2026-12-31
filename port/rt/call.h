// 换宏的地方：编 x86 时用 -include 排在最前、或跟在 bridge.h 后面。我们自己的一千多处 CALL、VT 一处不改。
// 只有返回 16 字节以上结构体的要换个门：ARM 用 x8 交“结果放哪”，x86 占掉第一个参数。原函数地址加 8 处另有一扇门专收这种。
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void *port_caller(void);void *port_frame(void);
#ifdef __cplusplus
}
#endif
#if defined(__x86_64__)
#define __builtin_return_address(n) port_caller()          // 原程序从哪调进来的；我们自己互相调时别用
#define __builtin_frame_address(n) port_frame()            // 原程序的栈帧链：[0] 上一帧，[1] 返回地址，和 ARM 上一样能一路往上走
#endif
#include "doors.h"
