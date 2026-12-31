// 晒船：整张图纸压成几块二维码印在图上。朋友收到图，挑出来就能接着改；不经过任何服务器。小船厂和游戏出的是同一种，互相收得了
#pragma once
#include "plan.h"
#include <CoreGraphics/CoreGraphics.h>
#include <string>
#include <vector>
namespace forge {
constexpr int CODES=16;                                                   // 一张图上最多几块码
std::vector<std::string> pack(const Plan&,int *over=nullptr);             // 几块码的内容；十六块还装不下就回空，over：帆上的画要擦掉百分之几才装得下。纹章也用这套码，最多四块（share.mm 末尾）
CGImageRef code(const std::string&);                                      // 一块码，每格一个像素，四边各留一格白，用完要放
bool scan(CGImageRef,Plan&);                                              // 从一张图里认出图纸
}
