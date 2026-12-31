// 每次打开先把显卡程序照单子备一遍（warm.inc），备到哪了。包里不带译好的机器码：那东西只认一款显卡，玩家的机器对不上，带着反而让我们自己量的数不准（作者 2026-12-25）
#pragma once
#ifdef __cplusplus
#include <atomic>
inline std::atomic<int> pipesWarm{99};                     // 备好了几档：1 航行 2 海战 3 单挑群战 4 城里 5 船厂 6 赌桌；99 是全好了，或者不用备
inline std::atomic<float> pipesDone{1};                    // 备到几成，0 到 1。按各档要花的时间摊，不按条数
inline std::atomic<int> pipesBad{0};                       // 译不成的条数
#endif
// 这条计算着色器在这台机器上该从哪份成品里取。A12（苹果第五代显卡，iPhone XS、XR，2018 和 2020 款 iPad Pro）没有成组求和，用了它的几条编不成，程序当场停；
// 它们另写了一份（whitecaps77.inc、entry81.metal.inc 的 PLAIN_SUM），单出成小小的 *_a12，只给 A12 装。A13 以上照旧，一个字节都不沾。名单和 forge/trim.py 的 A12 是同一张
// 只有 iPhone、iPad 的包带这两份，别的平台这个判断不编进去。OLD_GPU=1：走查用，新机器也装成 A12
#if defined(__OBJC__)&&!defined(PORT_GAME)&&TARGET_OS_IPHONE
#import <Metal/Metal.h>
inline NSString *pipesFrom(NSString *lib,NSString *name){
#if TARGET_OS_SIMULATOR
    static const bool old=getenv("OLD_GPU")!=nullptr;
#else
    static const bool old=getenv("OLD_GPU")||![MTLCreateSystemDefaultDevice() supportsFamily:MTLGPUFamilyApple6];
#endif
    return old&&([name isEqualToString:@"launch"]||[name isEqualToString:@"packEntries81"])?[lib stringByAppendingString:@"_a12"]:lib;}
#else
#define pipesFrom(lib,name) (lib)
#endif
