// 跟着原版第几格走的小账：纹章、爱情线、赌场、灯、补给站、奇观。原版第几格旁边放一个“名字_几”，原版存档一个字节不动，旧档没有就算没有。
// 宿主先在副本 save.work 里写好，提交时整个换进来，小账也写在副本里，和那一格同进退：有一本没写成，这次提交整个作废，
// 旧的主档照旧配旧的小账，不会存出“新主档配旧小账”。六本都走这一对函数
#pragma once
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
__attribute__((weak)) void dm_fs_poison_save(int err){(void)err;}      // 真身在 kernel/host/hle_save.c；单独试一本账的小程序里没有宿主
__attribute__((weak)) int dm_fs_save_sealed(void){return 0;}      // 同上。1：存档夹只读顶着，没有副本
static inline int side_path(const char *name,int slot,char *f,size_t n){
    const char *d=getenv("DM_SAVE");if(!d||!*d)return 0;struct stat s;char w[1024];snprintf(w,sizeof w,"%s.work",d);
    return snprintf(f,n,"%s/%s_%02d",!dm_fs_save_sealed()&&!stat(w,&s)&&S_ISDIR(s.st_mode)?w:d,name,slot)<(int)n;
}
// 副本里已经一字不差：不重写。十几本里一回只变一两本，Windows 上改名一回要落盘一回，全写一遍八十毫秒
static inline int side_kept(const char *f,const void *q,size_t n){
    FILE *i=fopen(f,"rb");if(!i)return 0;const char *p=(const char*)q;char b[4096];size_t k,at=0;while((k=fread(b,1,sizeof b,i))>0&&k<=n-at&&!memcmp(b,p+at,k))at+=k;fclose(i);return !k&&at==n;
}
// 存一本。n 是 0 就是没什么可记，把前一位留下的拿掉。落不落盘由提交那头统一管
static inline void side_save(const char *name,int slot,const void *q,size_t n){
    char f[1100],t[1110];if(dm_fs_save_sealed()||!side_path(name,slot,f,sizeof f))return;      // 没有副本时那一格反正存不上，小账也不能写：会直接写进正本，旧主档就配上了新小账
    if(!n){if(!unlink(f)||errno==ENOENT)return;}
    else if(side_kept(f,q,n))return;
    else{
        snprintf(t,sizeof t,"%s.new",f);FILE *o=fopen(t,"wb");int ok=o&&fwrite(q,1,n,o)==n;if(o&&fclose(o))ok=0;
        if(ok&&!rename(t,f))return;
        const int e=errno;unlink(t);errno=e;
    }
    const int e=errno?errno:EIO;fprintf(stderr,"RED 小账 %s 第 %d 格没写成 errno=%d，这次存档作废\n",name,slot+1,e);dm_fs_poison_save(e);
}
// 读一本，回读到几个字节；没有这一本回 -1。对不对各家自己看
static inline long side_load(const char *name,int slot,void *q,size_t most){
    char f[1100];FILE *i=side_path(name,slot,f,sizeof f)?fopen(f,"rb"):NULL;if(!i)return -1;const size_t n=fread(q,1,most,i);fclose(i);return (long)n;
}
