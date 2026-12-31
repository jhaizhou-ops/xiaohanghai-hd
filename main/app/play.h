// 给玩家开的那一份，环境照 启航.command 那样设：没有存档就先到标题选主角，往后接着上次的航程。iPhone 和 Mac 的应用都用；存档在 mine 里
#pragma once
#import <Foundation/Foundation.h>
static inline void playSet(NSString *mine){
    [NSFileManager.defaultManager createDirectoryAtPath:mine withIntermediateDirectories:YES attributes:nil error:nil];
    NSDictionary *set=@{@"SEA_VOYAGE":mine,@"TITLE_FIRST":@"1",@"SHIP_CODE":@"15",@"PORT_SCENE":@"1",@"OCEAN_CAPE":@"1",@"INSIGNIA":@"1",@"HOUR":@"14.5",@"DAY_CYCLE":@"240",@"SHOT":@"3",@"SEA":@"1",@"ORIGIN":@"18",@"RATE":@"1",@"AT_ANCHOR":@"1"};
    for(NSString *k in set)setenv(k.UTF8String,[set[k] UTF8String],0);
}
