// 原版包的箱子（rom.py 出的 romfs.pack）：里面是一份 DMROMFS1 镜像，256 KB 一段，第 i 段就是镜像从 i*256KB 起的那一截。
// kernel/host/hle_fs.c 用它读：给镜像里的位置和长度，只解碰得到的那几段。
#pragma once
#include "pack.h"
#include <pthread.h>
enum { ROM_STEP=1<<18, ROM_KEEP=8 };                                    // 零碎地读同一段很常见，留最近 8 段（2 MB）不重解
static struct { pthread_mutex_t lock; const Pack *of[ROM_KEEP]; uint32_t part[ROM_KEEP]; uint64_t used[ROM_KEEP],clock; uint8_t *room; } rom_near={PTHREAD_MUTEX_INITIALIZER};
static int rom_piece(const Pack *k,uint32_t i,size_t from,size_t n,uint8_t *to){
    pthread_mutex_lock(&rom_near.lock);int at=-1,old=0,ok=1;
    if(!rom_near.room&&!(rom_near.room=(uint8_t*)malloc((size_t)ROM_KEEP*ROM_STEP)))ok=0;
    for(int j=0;ok&&j<ROM_KEEP;j++){if(rom_near.of[j]==k&&rom_near.part[j]==i)at=j;if(rom_near.used[j]<rom_near.used[old])old=j;}
    if(ok&&at<0){rom_near.of[at=old]=NULL;ok=k->part[i].raw<=ROM_STEP&&pack_read(k,i,rom_near.room+(size_t)at*ROM_STEP);if(ok){rom_near.of[at]=k;rom_near.part[at]=i;}}
    if(ok){rom_near.used[at]=++rom_near.clock;memcpy(to,rom_near.room+(size_t)at*ROM_STEP+from,n);}
    pthread_mutex_unlock(&rom_near.lock);return ok;
}
static int rom_read(const Pack *k,void *buf,size_t size,uint64_t off){
    if(off>k->head->raw||size>k->head->raw-off)return 0;
    if(!size)return 1;
    const uint32_t a=(uint32_t)(off/ROM_STEP),b=(uint32_t)((off+size-1)/ROM_STEP);__block _Atomic int bad=0;uint8_t *to=(uint8_t*)buf;
    dispatch_apply(b-a+1,DISPATCH_APPLY_AUTO,^(size_t j){
        const uint32_t i=a+(uint32_t)j;const uint64_t at=(uint64_t)i*ROM_STEP,lo=at>off?at:off,end=at+k->part[i].raw,hi=end<off+size?end:off+size;
        if(!(lo==at&&hi==end?pack_read(k,i,to+(lo-off)):rom_piece(k,i,(size_t)(lo-at),(size_t)(hi-lo),to+(lo-off))))bad=1;      // 整段要的直接解到位
    });
    return !bad;
}
