// 陆上单挑：广场上碰到路人，当街三局两胜。原版规矩见 交接/单挑规则.md 第九节。
// 谁赢、扣生命、赔钱得钱、对话都由原程序照走，这里只管演：两个人直接叠画在城镇的广场上，不切画面。
// 我方在右、朝左，路人在左、朝右。除了 street_draw，别的函数哪条线程都能叫，叫了就回，不等演完。C、ObjC 都能包含。
#pragma once
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct Street Street;
enum{STREET_FOE,                                             // ac840：路人换成能打的样子，站在左边戒备
     STREET_COME,                                            // ace8c：出战的人从右边沿外跑进来站好。主角自己上，就在原地换成能打的样子
     STREET_LEAVE};                                          // ad508：打完，出战的人转身跑出右边沿；路人、主角原地换回去
typedef struct{float x,foot,metre,edge;}StreetSpot;          // 都按目标贴图的像素：两人正中的横坐标、脚底的纵坐标、一米多少像素、画面右边沿的横坐标
Street*street_open(id<MTLDevice>device,NSString*root,int fighter,int hero,unsigned seed);      // 马上就回，后台去读。root 是 main 目录；fighter 是出战的人，hero 是主角，都是原版人物编号
void street_step(Street*,int what);
void street_round(Street*,bool won);                         // 打一局，我方赢没赢。哪边先满两局，这一局就收场
bool street_idle(Street*);                                   // 前面叫的都演完了。没演完时让原程序等着；素材读不出来会记日志，然后一直回 true，原程序照走
float street_shown(Street*,int side);                         // 这一侧的人最近一次画了几分浓，0–1，还没露面和已经走了是 0。side：0 左边路人，1 右边。街上原来的人照 1 减它来淡
void street_draw(Street*,id<MTLCommandBuffer>cb,id<MTLTexture>target,StreetSpot spot,double dt,float loud);      // 画在 target 已有的画上。每帧在画的那条线程叫一次，时间也靠它走；loud：日记页“音效”的音量
void street_close(Street*);                                  // 之后不能再用。正在画的那一帧不受影响
#ifdef __cplusplus
}
#endif
