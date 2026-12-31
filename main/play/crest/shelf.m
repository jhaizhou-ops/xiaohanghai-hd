#import "shelf.h"
#import "paint.h"
#include "../../app/sidebook.h"
#include <os/lock.h>
#include <dirent.h>
#include <string.h>
#include <time.h>
static void put_on(NSData *d);static int blind;static NSData *now;static os_unfair_lock lock=OS_UNFAIR_LOCK_INIT;
// CREST_FILE=记录：走查用，还没画过时身上就穿着这一枚
NSData *crest_now(void){static dispatch_once_t o;dispatch_once(&o,^{const char *f=getenv("CREST_FILE");NSData *d=f?[NSData dataWithContentsOfFile:@(f)]:nil;if(d.length&&!now)put_on(d);});os_unfair_lock_lock(&lock);NSData *d=now;os_unfair_lock_unlock(&lock);return d;}
void crest_keep(NSData *d){os_unfair_lock_lock(&lock);now=d;if(d.length)blind=0;os_unfair_lock_unlock(&lock);}
// blind：那一格明明有纹章，打不开：什么也别删
// 认不出来的也原样拿着：帆上先空着，存的时候原样写回去。从前当成没画过，下一次存就把盘上那份删了（2026-12-27）
static void put_on(NSData *d){if(!d.length&&getenv("CREST_FILE"))return;CrestDress q={0};NSArray *a=d.length?crest_parse(d,&q):nil;blind=0;crest_keep(d.length?d:nil);crest_wear(a?:@[],&q);if(d.length&&!a)fprintf(stderr,"[纹章] 这一枚认不出来，%zu 字节，原样留着\n",(size_t)d.length);if(d.length)crest_spare(d);}
// 画过的都留底，留过一模一样的不重留；太多了丢最早的。文件名是时刻，按名字排就是先后
enum{SPARES=200};
void crest_spare(NSData *d){@autoreleasepool{
    const char *save=getenv("DM_SAVE");if(!d.length||!save||!*save||dm_fs_save_sealed())return;char dir[1040],f[1100],t[1110],first[24]="";snprintf(dir,sizeof dir,"%s",save);char *cut=strrchr(dir,'/');if(!cut)return;snprintf(cut,sizeof dir-(cut-dir),"/crest.kept");
    if(mkdir(dir,0755)&&errno!=EEXIST){fprintf(stderr,"[纹章] 留底的夹子建不出来 errno=%d\n",errno);return;}
    int n=0;DIR *o=opendir(dir);if(!o)return;for(struct dirent *e;(e=readdir(o));){if(strlen(e->d_name)!=20||strcmp(e->d_name+15,".json"))continue;n++;struct stat s;snprintf(f,sizeof f,"%s/%s",dir,e->d_name);if(!stat(f,&s)&&(size_t)s.st_size==d.length&&[[NSData dataWithContentsOfFile:@(f)] isEqualToData:d]){closedir(o);return;}if(!*first||strcmp(e->d_name,first)<0)snprintf(first,sizeof first,"%s",e->d_name);}closedir(o);
    struct timespec w;clock_gettime(CLOCK_REALTIME,&w);snprintf(f,sizeof f,"%s/%015lld.json",dir,(long long)w.tv_sec*1000+w.tv_nsec/1000000);snprintf(t,sizeof t,"%s.new",f);FILE *q=fopen(t,"wb");int ok=q&&fwrite(d.bytes,1,d.length,q)==d.length;if(q&&fclose(q))ok=0;if(!ok||rename(t,f)){unlink(t);ok=0;}
    fprintf(stderr,"[纹章] 留底第 %d 枚%s\n",n+1,ok?"":"没写成");if(ok&&n>=SPARES&&*first){snprintf(f,sizeof f,"%s/%s",dir,first);unlink(f);}
}}
NSArray<NSDictionary*> *crest_spares(void){
    const char *save=getenv("DM_SAVE");NSMutableArray *a=[NSMutableArray new];char dir[1040];snprintf(dir,sizeof dir,"%s",save?:"");char *cut=strrchr(dir,'/');if(!cut)return a;snprintf(cut,sizeof dir-(cut-dir),"/crest.kept");DIR *o=opendir(dir);if(!o)return a;
    for(struct dirent *e;(e=readdir(o));){char f[1300];if(strlen(e->d_name)!=20||strcmp(e->d_name+15,".json"))continue;snprintf(f,sizeof f,"%s/%s",dir,e->d_name);NSData *d=[NSData dataWithContentsOfFile:@(f)];if(d.length)[a addObject:@{@"at":@(atoll(e->d_name)),@"json":d}];}closedir(o);
    [a sortUsingComparator:^NSComparisonResult(NSDictionary *x,NSDictionary *y){return [y[@"at"] compare:x[@"at"]];}];return a;
}
// 跟着存档走（app/sidebook.h）。没画过就不留前一位的；那一格原来那枚不是我们这回写的，换掉以前先留底（正画着的时候一笔存一回，不一笔留一份：画一场就把两百枚的老底全挤没了）
void crest_slot_saved(int slot){@autoreleasepool{static NSMutableDictionary *mine;if(!mine)mine=[NSMutableDictionary new];NSData *d=crest_now();char f[1100];if(!d.length&&blind)return;NSData *was=side_path("crest",slot,f,sizeof f)?[NSData dataWithContentsOfFile:@(f)]:nil;if(was.length&&![was isEqualToData:d]&&![was isEqualToData:mine[@(slot)]])crest_spare(was);side_save("crest",slot,d.bytes,d.length);mine[@(slot)]=d?:[NSData data];}}
void crest_slot_loaded(int slot){@autoreleasepool{char f[1100];struct stat s;const int there=side_path("crest",slot,f,sizeof f)&&(!stat(f,&s)?s.st_size>0:errno!=ENOENT);NSData *d=there?[NSData dataWithContentsOfFile:@(f)]:nil;put_on(d);if(there&&!d.length){blind=1;fprintf(stderr,"[纹章] 第 %d 格有纹章，打不开 errno=%d，不动它\n",slot+1,errno);}}}
void crest_slot_none(void){@autoreleasepool{if(crest_now()||blind)put_on(nil);}}
int crest_worn(void){NSArray *a=crest_now()?crest_parse(crest_now(),NULL):nil;return (int)a.count;}   // 自检用：身上这一枚有几条
