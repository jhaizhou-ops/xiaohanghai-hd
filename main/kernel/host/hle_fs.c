// 原程序的 nn::fs。只有两个挂载：rom: 是 romfs.pack（只读，这里答），save: 是存档夹（hle_save.c）。
// romfs.pack 在资源包里，换了图不重出它：app 带一个 romfs.app.pack，同样的排法，只装变了的那几份，摆在它旁边，先查这个（交接/分包.md）
// 一份里只变了几段的（插图包五十来张、换了一张），带的是补丁，名字后头加 ~：照旧读资源包那份，读完把变了的几段盖上去。排法见 pack/res.py 的 patch
#include "hle.h"
#include "rom.h"
#include <stdatomic.h>
#define FS(name,why,ret,cname,...) HLE_FORCE("_ZN2nn2fs" name,why,ret,cname,__VA_ARGS__)

// ---------- rom:（箱子里那份镜像的排法见 pack/rom.py）。挂好以后不再变，查和读都不用锁 ----------
typedef struct{uint64_t at,n;uint32_t name;uint16_t len;uint8_t file,flags;}item;      // 文件：在镜像里的位置、大小；夹子：头一个孩子是第几项、几个孩子
_Static_assert(sizeof(item)==24,"目录一项 24 字节");
typedef struct{Pack box;item *items;uint64_t n;const char *names;}Rom;enum{APP,RES,ROMS};static Rom roms[ROMS];      // APP 可以没有
static void rom_open(Rom *r,const char *f){
    struct{char magic[8];uint64_t at,size,n;}h;if(!pack_open(&r->box,f))die("打不开游戏数据 %s",f);
    if(!rom_read(&r->box,&h,sizeof h,0)||memcmp(h.magic,"DMROMFS1",8)||!h.n||h.n>h.size/sizeof(item)||!(r->items=malloc(h.size))||!rom_read(&r->box,r->items,h.size,h.at))die("游戏数据坏了，目录读不出来：%s",f);
    r->n=h.n;r->names=(const char *)(r->items+h.n);const uint64_t pool=h.size-h.n*sizeof(item),all=r->box.head->raw;
    for(uint64_t i=0;i<h.n;i++){const item *e=r->items+i;const uint64_t most=e->file?all:h.n;if(e->name>pool||e->len>pool-e->name||e->at>most||e->n>most-e->at||(!i&&e->file))die("游戏数据坏了，目录第 %llu 项出界：%s",(unsigned long long)i,f);}
    pack_slim(&r->box,f);LOG("[fs] rom: %s，%llu 项",f,(unsigned long long)r->n);
}
typedef struct{const item *whole,*patch;uint32_t *seg,n;}Over;static Over *overs;static uint32_t nover;
static const item *rom_in(const Rom *r,const char *p);
static void rom_over(void){                                    // 小箱子里的补丁，各认各的整份。认不上的那份不盖，报红，照旧用资源包里的：差几张图，不值得让人玩不了
    const Rom *a=&roms[APP],*b=&roms[RES];if(!a->items)return;
    for(uint32_t d=0;d<a->n;d++)for(uint64_t i=0;!a->items[d].file&&i<a->items[d].n;i++){
        const item *e=a->items+a->items[d].at+i;if(!e->file||!e->len||a->names[e->name+e->len-1]!='~')continue;
        char path[512];int k=0;uint32_t up=d;const item *line[16];int deep=0;                  // 往上找到根，拼出整条路
        while(up&&deep<16){line[deep++]=a->items+up;uint32_t q=0;while(q<a->n&&!(!a->items[q].file&&up>=a->items[q].at&&up<a->items[q].at+a->items[q].n))q++;up=q<a->n?q:0;}
        while(deep--)k+=snprintf(path+k,sizeof path-(size_t)k,"%.*s/",line[deep]->len,a->names+line[deep]->name);
        snprintf(path+k,sizeof path-(size_t)k,"%.*s",e->len-1,a->names+e->name);
        struct{char magic[4];uint32_t n;uint64_t size;}h;const item *w=rom_in(b,path);
        if(e->n<ROM_STEP||!rom_read(&a->box,&h,sizeof h,e->at)||memcmp(h.magic,"UW4D",4)||h.n>(ROM_STEP-sizeof h)/4||e->n!=(uint64_t)ROM_STEP*(1+h.n)||!w||!w->file||w->n!=h.size){LOG("[RED] [fs] 补丁和资源包对不上，没盖：%s",path);continue;}
        uint32_t *seg=malloc(4*h.n+4);overs=realloc(overs,(nover+1)*sizeof*overs);if(!seg||!overs)die("内存不够，补丁挂不上：%s",path);int bad=!rom_read(&a->box,seg,4*h.n,e->at+sizeof h);for(uint32_t j=0;!bad&&j<h.n;j++)bad=(uint64_t)seg[j]*ROM_STEP>=h.size;
        if(bad){free(seg);LOG("[RED] [fs] 补丁坏了，没盖：%s",path);continue;}
        overs[nover++]=(Over){w,e,seg,h.n};LOG("[fs] %s 盖 %u 段",path,h.n);
    }
}
static int rom_cover(const item *e,uint64_t at,uint8_t *to,size_t n){      // 刚读出来的 [at,at+n)，变了的段盖上。哪段读坏了，这份补丁从此不用，还回 0：to 里可能盖了一半，要重读
    for(uint32_t k=0;k<nover;k++)if(overs[k].whole==e)for(uint32_t j=0;j<overs[k].n;j++){
        const uint64_t s=(uint64_t)overs[k].seg[j]*ROM_STEP,lo=at>s?at:s,hi=at+n<s+ROM_STEP?at+n:s+ROM_STEP;
        if(lo<hi&&!rom_read(&roms[APP].box,to+(lo-at),(size_t)(hi-lo),overs[k].patch->at+(uint64_t)ROM_STEP*(1+j)+(lo-s))){overs[k].n=0;LOG("[RED] [fs] 补丁读不出来，这份往后用资源包里的：%.*s",e->len,roms[RES].names+e->name);return 0;}
    }
    return 1;
}
static void rom_mount(void){
    const char *f=getenv("DM_ROMFS");if(!f||!*f)die("没设 DM_ROMFS，不知道游戏数据在哪");if(roms[RES].items)return;
    char own[1024];const size_t n=strlen(f);if(n>5&&n<sizeof own-8&&!strcmp(f+n-5,".pack")){snprintf(own,sizeof own,"%.*s.app.pack",(int)(n-5),f);if(!access(own,R_OK))rom_open(&roms[APP],own);}
    rom_open(&roms[RES],f);rom_over();
}
static const item *rom_in(const Rom *r,const char *p){         // 大小写要一字不差
    const item *items=r->items,*e=items;const char *names=r->names;
    for(size_t len;e&&*(p+=strspn(p,"/"));p+=len){
        len=strcspn(p,"/");const item *k=items+e->at,*end=k+e->n;if(e->file)return NULL;
        while(k<end&&(k->len!=len||memcmp(names+k->name,p,len)))k++;
        e=k<end?k:NULL;
    }
    return e;
}
static const item *rom_find(const char *p){const item *a=rom_in(&roms[APP],p),*b=rom_in(&roms[RES],p);return a&&(a->file||!b)?a:b;}      // 夹子两边都有就给大的那边，列不列得全不要紧：原程序不列 rom: 的夹子
#define ROM (1ull<<63)                                       // 句柄：rom: 的是这一位、哪个箱子（第 62 位）、目录里第几项，关不关都一样；save: 的由 hle_save.c 编，用不到这一位
#define ROM_AT 62
static const Rom *rom_of(uint64_t h){return roms+(h>>ROM_AT&1);}
static const item *rom_file(uint64_t h){const Rom *r=rom_of(h);h&=(1ull<<ROM_AT)-1;return h<r->n&&r->items[h].file?r->items+h:NULL;}
static int saved(const char *path){return !strncmp(path,"save:",5);}
static Result tell(const char *path,Result r){if(g_flag.fs)LOG("[fs] %s → %#x",path,r);return r;}
static const item *rom_path(const char *path){const item *e=strncmp(path,"rom:",4)?NULL:rom_find(path+4);if(g_flag.fs&&!e)LOG("[fs] 没有 %s",path);return e;}

// ---------- 登记给原程序的 ----------
FS("22QueryMountRomCacheSizeEPm","它要按这个数备一块缓冲，我们不用",Result,fs_rom_cache,size_t *out){*out=0x1000;return RES_OK;}
FS("8MountRomEPKcPvm","游戏数据在 romfs.pack 里",Result,fs_mount_rom,const char *name,void *room,size_t n){(void)name;(void)room;(void)n;rom_mount();return RES_OK;}
FS("14EnsureSaveDataERKNS_7account3UidE","存档夹挂上时自己建",Result,fs_ensure_save,const uint64_t *who){(void)who;return RES_OK;}
FS("13MountSaveDataEPKcRKNS_7account3UidE","存档夹",Result,fs_mount_save,const char *name,const uint64_t *who){(void)name;return who[0]==1&&!who[1]?dm_save_mount():0x7D402;}      // 只有一位用户，见 hle_account.c
FS("12GetEntryTypeEPNS0_18DirectoryEntryTypeEPKc","1 是文件，0 是夹子",Result,fs_type,int32_t *out,const char *path){
    if(saved(path))return tell(path,dm_save_type(out,path));
    const item *e=rom_path(path);if(!e)return 0x202;*out=e->file;return RES_OK;
}
FS("10CreateFileEPKcl","新建一个全 0 的",Result,fs_create,const char *path,int64_t size){return saved(path)?dm_save_create(path,size):RES_FAIL;}
FS("10DeleteFileEPKc","删",Result,fs_delete,const char *path){return saved(path)?dm_save_delete(path):RES_FAIL;}
FS("8OpenFileEPNS0_10FileHandleEPKci","1 读，2 写",Result,fs_open,uint64_t *out,const char *path,int how){
    *out=0;                                            // 原程序不看成没成，照样拿这个数去写、去关：没开成一定要是 0
    if(saved(path))return tell(path,dm_save_open(out,path,how));
    const item *e=rom_path(path);if(!e||!e->file)return 0x202;if(how&2)return RES_FAIL;
    if(g_flag.fs)LOG("[fs] 开 %s，%llu 字节",path,(unsigned long long)e->n);
    {const int k=roms[APP].items&&e>=roms[APP].items&&e<roms[APP].items+roms[APP].n?APP:RES;*out=ROM|(uint64_t)k<<ROM_AT|(uint64_t)(e-roms[k].items);}return RES_OK;
}
FS("11GetFileSizeEPlNS0_10FileHandleE","多大",Result,fs_size,int64_t *out,uint64_t h){
    if(!(h&ROM))return dm_save_size(out,h);
    const item *e=rom_file(h);*out=e?(int64_t)e->n:0;return e?RES_OK:RES_FAIL;
}
static Result read_at(size_t *got,uint64_t h,int64_t at,void *to,size_t n){
    *got=0;if(at<0)return RES_FAIL;
    if(!(h&ROM)){return dm_save_read(got,h,at,to,n);}
    const item *e=rom_file(h);if(!e)return RES_FAIL;const uint64_t left=(uint64_t)at<e->n?e->n-(uint64_t)at:0;if(n>left)n=left;      // 到文件尾为止：后面补齐的 0 不是它的
    if(!rom_read(&rom_of(h)->box,to,n,e->at+(uint64_t)at)||(!rom_cover(e,(uint64_t)at,to,n)&&!rom_read(&rom_of(h)->box,to,n,e->at+(uint64_t)at)))die("游戏数据坏了，%.*s 解不开：%s",e->len,rom_of(h)->names+e->name,getenv("DM_ROMFS"));
    *got=n;return RES_OK;
}
FS("8ReadFileEPmNS0_10FileHandleElPvm","读",Result,fs_read,size_t *got,uint64_t h,int64_t at,void *to,size_t n){return read_at(got,h,at,to,n);}
FS("8ReadFileEPmNS0_10FileHandleElPvmRKNS0_10ReadOptionE","读，多一个选项，不用看",Result,fs_read_how,size_t *got,uint64_t h,int64_t at,void *to,size_t n,const void *how){(void)how;return read_at(got,h,at,to,n);}
FS("9WriteFileENS0_10FileHandleElPKvmRKNS0_11WriteOptionE","写。选项说要不要马上落盘，不看：落盘由提交统一管",Result,fs_write,uint64_t h,int64_t at,const void *from,size_t n,const void *how){(void)how;return h&ROM?RES_FAIL:dm_save_write(h,at,from,n);}
FS("9CloseFileENS0_10FileHandleE","关",void,fs_close,uint64_t h){if(!(h&ROM))dm_save_close(h);}
FS("14CommitSaveDataEPKc","整份换新",Result,fs_commit,const char *name){(void)name;return dm_save_commit();}
FS("7UnmountEPKc","原程序收摊时才叫，用不着办",void,fs_unmount,const char *name){(void)name;}
FS("6detail18IsEnabledAccessLogEv","不记流水",int,fs_access_log,void){return 0;}
FS("6detail18IsEnabledAccessLogEj","不记流水",int,fs_access_log_of,unsigned what){(void)what;return 0;}

// 原程序引用了、但走不到的。不登记会落到 sdk 自己那份，那份要连系统服务，出了事更难查
#define NEVER(name,cname,clear) FS(name,"走不到，真叫了要看得见",Result,cname,uint64_t *a){static _Atomic int told;if(!atomic_exchange(&told,1))LOG("[RED] 没写过的 nn::fs::" name);if(clear)*a=0;return RES_FAIL;}      // clear：头一个参数是出参
NEVER("31QueryMountAddOnContentCacheSizeEPmi",fs_aoc_cache,1)
NEVER("17MountAddOnContentEPKciPvm",fs_aoc_mount,0)
NEVER("13OpenDirectoryEPNS0_15DirectoryHandleEPKci",fs_dir_open,1)
NEVER("13ReadDirectoryEPlPNS0_14DirectoryEntryENS0_15DirectoryHandleEl",fs_dir_read,1)
NEVER("22GetDirectoryEntryCountEPlNS0_15DirectoryHandleE",fs_dir_count,1)
NEVER("14CloseDirectoryENS0_15DirectoryHandleE",fs_dir_close,0)
NEVER("9FlushFileENS0_10FileHandleE",fs_flush,0)
