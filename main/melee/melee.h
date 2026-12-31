// 白刃战实时播放。一局一个对象：开打前 open，每次刷新 draw，打完释放，这局的图随之还掉。
#pragma once
#import <Metal/Metal.h>
#include <simd/simd.h>
#include <memory>
#include <string>
struct MeleeStats{int frames=0,waits=0,missing=0;double wait=0,cpuMax=0,cpuSum=0,loadMax=0,loadSum=0;int loads=0;std::string firstMissing;};
// 背景这一格的样子。混战是一面烧破的大帆，帆后有火，人影投在帆上；单挑是雾海上的一轮日（夜里是月），天色跟着生死走。样子见 交接/白刃战.md“背景”
struct Vista{simd_float4 sway{};                              // 船身的转角、起伏；背景的转角、起伏
 double time=0;unsigned seed=0;                               // 云、火、人影走到第几秒；人影抽哪些动作
 double told=-1;                                              // 混战报胜负报了几秒，还没报是负数
 float omen=0,hold=0,flare=0;};                               // omen：0 晨雾，1 日头转红，2 血红合拢；hold：分出生死那一下，定住几成；flare：火亮一下
struct Melee{
 virtual ~Melee(){}
 virtual int count()=0;                                       // 一共几格（每秒 24 格）
 virtual bool ready(int n)=0;                                 // 第 n 格要用的图是不是都到了
 virtual void want(int n)=0;                                  // 从第 n 格往后预取，前面的放掉
 virtual void lay(int from,NSArray*frames)=0;                // 从第 from 格起换成这些格。单挑一招一段现接，后面的随时会换
 virtual void hint(NSArray*frames)=0;                         // 可能马上要接上的格（几条岔路的开头），先把人物图解开
 virtual void draw(id<MTLCommandBuffer>cb,id<MTLTexture>target,int n,const Vista&)=0;
 virtual void over(id<MTLCommandBuffer>cb,id<MTLTexture>target,int n,simd_float3 spot)=0;      // 只把人叠画在 target 已有的画上：甲板正中的横坐标、脚底纵坐标、一米多少像素，都是 target 的像素
 virtual simd_float2 world(int n,simd_float2 uv)=0;          // 画面上的一点（0–1，左上起）在单挑的画布上是哪里：横从甲板正中量，竖从脚下往上
 virtual simd_float3 place(int n,simd_float2 at,int pair=0)=0;      // 反过来，按第几对的画布；第三个数是画布一个像素合画面高的几分之一
 virtual MeleeStats stats()=0;
 float inset=.045f;                                          // 站位两边各让出屏幕宽的几成：留一点边，刘海也让开
 float lean=1;                                                // 镜头再推近多少
};
// root 是 main 目录；score 是排好的一局，show.h 编的
std::unique_ptr<Melee> meleeOpen(id<MTLDevice>device,NSString*root,NSDictionary*score,NSString**error);
