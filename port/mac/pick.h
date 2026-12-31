// 带两块显卡的 MacBook Pro、iMac 用哪块。默认独立的那块：集成的那块（UHD 630）弱得多，照推算性能模式也远不到 60 张。
// 可独立的都是 AMD，着色器没有编译器能先验（苹果带的那个一开就崩）。所以留退路：连着两回没撑过头 90 秒（崩了、卡死被关掉），下回自动换集成的，换了就一直用，到换新版再试。
// GPU=集显、GPU=独显 是指定，查错用。外接显卡盒不挑，拔了就没了。
#pragma once
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
static id<MTLDevice> pickGpu(NSArray<id<MTLDevice>> *all,id<MTLDevice> system,int fell,const char *say){
    id<MTLDevice> small=nil,big=nil;for(id<MTLDevice> d in all){if(d.removable)continue;if(d.lowPower)small=small?:d;else big=big?:d;}
    if(system&&!system.removable&&!system.lowPower)big=system;      // 有几块独立的（Mac Pro），听系统的
    if(say&&!strcmp(say,"集显")&&small)return small;if(say&&!strcmp(say,"独显")&&big)return big;
    return big&&!(small&&fell>=2)?big:small?:system;
}
