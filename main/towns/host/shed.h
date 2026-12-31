// 用完的贴图怎么真的还掉。光置空不够：显卡驱动把每批命令用过的贴图记在名单上，名单等下一批命令重用才清；画面一停住就没有下一批，几十兆一直挂着。
// 所以置空之前先交到这里：一秒后（早画完了）声明内容不要了，内存当场还，名单留着也不占地方。只交再也不用的
// 开着苹果的显卡校验层会报“还被一条命令用着就声明不要”（Set Purgeable），是误报：画面停住时画架把重复的批整批丢掉不交（easel.m 的 giveUp），校验层只在命令画完时销账，丢掉的永远挂着
#pragma once
#import <Metal/Metal.h>
static int64_t shedWait=NSEC_PER_SEC;
static inline void shed(id<MTLTexture> __strong *t,int n){           // 交出去，顺手置空
    NSMutableArray<id<MTLTexture>> *a=[NSMutableArray new];for(int i=0;i<n;i++)if(t[i]){[a addObject:t[i]];t[i]=nil;}if(!a.count)return;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,shedWait),dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{for(id<MTLTexture> x in a)[x setPurgeableState:MTLPurgeableStateEmpty];});
}
