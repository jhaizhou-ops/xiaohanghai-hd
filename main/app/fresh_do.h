// “有新版”要外壳办的两件事（规矩和文件格式在 fresh.h）。苹果 fresh_apple.inc，Windows、安卓各写自己的，开机时用 core_fresh 交给标题页；不交就不查
#pragma once
#include <stddef.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C"{
#endif
// 取一份小文件。马上就回，在后台取；最多等 FRESH_WAIT 秒，取好了、没取成都叫一次 then，哪条线程上都行。body 只在 then 里有效，没取成是 NULL，why 说原因，写日志用。
// 只发一个普通的 GET：不带 cookie、不带机型和版本，标识一律写 FRESH_AGENT；证书照系统的规矩验
void fresh_get(const char *url,void(^then)(const void *body,size_t n,const char *why));
bool fresh_open(const char *url);                          // 用系统的浏览器打开。在主线程叫
#ifdef __cplusplus
}
#endif
#define FRESH_AGENT "xhh"
