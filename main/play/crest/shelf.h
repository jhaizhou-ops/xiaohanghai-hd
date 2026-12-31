// 眼下这一枚纹章的记录，和跟着存档走的那一份：原版第几格旁边放一个 crest_几，原版存档一个字节不动。旧档没有就算没画过。
#pragma once
void crest_slot_saved(int slot);                           // 原程序就要往第 slot 格存一份：在它动手之前叫
void crest_slot_loaded(int slot);                          // 原程序读了第 slot 格
void crest_slot_none(void);                                // 回到标题、从头来：没画过
#ifdef __OBJC__
#import <Foundation/Foundation.h>
NSData *crest_now(void);                                   // 画布页要的 JSON，没画过是 nil
void crest_keep(NSData *json);
void crest_spare(NSData *json);                            // 另留一份底：存档夹旁边的 crest.kept/，一枚一个文件，按时刻起名。读别的格、另开一局都不动它
NSArray<NSDictionary*> *crest_spares(void);                // 留过底的，新的在前：at 是留的时刻（毫秒），json 是原文。认得出认不出都给，不改不删
#endif
