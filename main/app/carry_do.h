// “存档和日志”那一页按下去叫的一处。页面归架构线，各平台自己做：选文件、分享、弹系统的框、重开游戏都在里头。
//   iPhone：ios/carry.inc　Mac：mac/carry.inc　安卓、Windows 各写自己的
// 都在主线程叫，马上就回；做完在主线程叫 then。words 是给玩家看的一句话，nil 是不用说（玩家自己取消了，或者系统的框已经说过了）
#pragma once
#import <Foundation/Foundation.h>
enum{
    CARRY_BACKUP,        // 备份存档：先存盘，再出一份，弹分享
    CARRY_RESTORE,       // 恢复存档，从别处选一份：弹选文件，问一句，装好，再请玩家重开
    CARRY_LOGS,          // 发日志：直接弹分享，只有日志，不带存档，也不问
    CARRY_FOLDER};       // 打开存档备份所在的夹子，只有电脑有
#ifdef __cplusplus
extern "C"{
#endif
void carry_do(int what,void(^then)(NSString *words));
// 现有的备份，新的在前，后台读好了在主线程交回来。每份：path 路径、when 哪天的（NSDate）、from 哪个平台出的、slots 里头几格、hero 主角（“拉斐尔·卡斯特罗”）、day 游戏里第几日（这两样说最新的那一格）、before 是不是恢复之前自动留的
void carry_bags(void(^then)(NSArray<NSDictionary*> *bags));
void carry_restore(NSString *path,void(^then)(NSString *words));      // 恢复 carry_bags 里的这一份，后头和 CARRY_RESTORE 一样
bool carry_can(int what);                                  // 这个平台有没有这一样，没有就别画那个按钮
#ifdef __cplusplus
}
#endif
