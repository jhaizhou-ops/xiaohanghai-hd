// 存档夹。正本是 $DM_SAVE；旁边的 .work 是副本，原程序和六本小账都写在副本里。提交时把副本整夹克隆成 .new、逐个落盘，再和正本一步对调：
// 断在哪儿，正本都是一份完整的旧的或完整的新的。有一处没写成，这次提交整个作废，副本照正本重做。
// 试的时候用的开关。点的名字就是每一步的名字，都在那一步动手之前：
//   挂上 lock mountwipe mountclone ｜ 提交 wipe clone flush swap above drop ｜ 作废 rewipe reclone reswap redrop ｜ 删档 bin strip
//   DM_TEST_FS_KILLAT=点 当场没命；DM_TEST_FS_FAILAT=点[:次数],… 头几次照盘满失败；DM_TEST_FS_FAIL=write:N[:错误号] 第 N 次写失败
#include "hle.h"
#include <dirent.h>
#include <stdatomic.h>
#include <sys/clonefile.h>
#include <sys/file.h>
#include <sys/stat.h>
enum{NOT_FOUND=0x202,EXISTS=0x402,IN_USE=0xE02};             // nn::fs 的错误值。空间不够那一档（描述 30 到 45）绝不能回，原程序见了就停机
enum{OFF,READ_ONLY,WRITABLE};enum{LONGEST=2048};             // READ_ONLY：副本做不出来，直接指着正本，只许读
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;       // 护着副本和下面的小表。提交时一直攥着，所以主线程常问的几样另用原子数
static char home[1024],work[1040],fresh[1040],redo[1040];static int unheld=-1;      // unheld：0 攥着 .lock，1 别人攥着，-1 攥不成
static _Atomic int mode,spoiled;static _Atomic uint64_t commits;      // spoiled：这次提交作废，放头一个错误号
static void let_go(pthread_mutex_t **m){pthread_mutex_unlock(*m);}
// 自动存的，提交交给后台线程：原程序的线程只管写副本，不站着等硬盘（硬盘慢、存档多的机器一回要半秒，每倒一杯酒顿一下，内测 某位玩家）。
// 后台那份没做完，谁也不许再动副本：动笔、删、再提交、退出之前都先等它，所以不会两份写串
static pthread_mutex_t afterGate=PTHREAD_MUTEX_INITIALIZER;static pthread_cond_t afterDone=PTHREAD_COND_INITIALIZER;static _Atomic int after;
void dm_fs_save_settle(void){if(!atomic_load(&after))return;pthread_mutex_lock(&afterGate);while(atomic_load(&after))pthread_cond_wait(&afterDone,&afterGate);pthread_mutex_unlock(&afterGate);}
int dm_fs_save_wait(int ms){                                // 同上，最多等这么久：切后台、退出用，系统只给几秒。回 1 做完了
    if(!atomic_load(&after))return 1;struct timespec t;clock_gettime(CLOCK_REALTIME,&t);t.tv_sec+=ms/1000;t.tv_nsec+=ms%1000*1000000l;if(t.tv_nsec>=1000000000l)t.tv_sec++,t.tv_nsec-=1000000000l;
    pthread_mutex_lock(&afterGate);while(atomic_load(&after)&&!pthread_cond_timedwait(&afterDone,&afterGate,&t));pthread_mutex_unlock(&afterGate);
    const int ok=!atomic_load(&after);if(!ok)LOG("[存盘] 后台那份 %d 毫秒没落完，先不等了",ms);return ok;}
int dm_fs_save_busy(void){return atomic_load(&after);}
#define HOLD pthread_mutex_t *held __attribute__((cleanup(let_go)))=&lock;pthread_mutex_lock(held)

static int step(const char *name,int *gone){                 // 0 照常；-1 这一步当盘满
    const char *p=getenv("DM_TEST_FS_KILLAT");const size_t n=strlen(name);if(p&&!strcmp(p,name))_exit(9);
    if((p=getenv("DM_TEST_FS_FAILAT")))for(;*p;p+=strcspn(p,","),p+=*p==',')
        if(!strncmp(p,name,n)&&strchr(",:",p[n])&&*gone<(p[n]==':'?atoi(p+n+1):1)){++*gone;errno=ENOSPC;return -1;}
    return 0;
}
#define STEP(name) ({static int gone;step(name,&gone);})

// ---------- 整个夹子一起办的。都是 0 成、-1 没成，原因在 errno ----------
static int under(char *p,const char *dir,const char *name){if(snprintf(p,LONGEST,"%s/%s",dir,name)<LONGEST)return 0;errno=ENAMETOOLONG;return -1;}
static int dots(const char *n){return !strcmp(n,".")||!strcmp(n,"..");}
static int wipe(const char *dir){                            // 拿掉，本来就没有也算成。边列边删会漏掉几个，删不干净就再来一遍，直到一遍下来一个也没删掉
    for(;;){
        DIR *d=opendir(dir);if(!d)return errno==ENOENT?0:-1;
        int some=0,why=0;char p[LONGEST];
        for(struct dirent *e;(e=readdir(d));){
            if(dots(e->d_name))continue;if(under(p,dir,e->d_name)){why=errno;continue;}
            if(unlink(p)&&errno!=ENOENT){const int was=errno;if(wipe(p)){why=errno==ENOTDIR?was:errno;continue;}}      // 夹子 unlink 不掉
            some=1;
        }
        closedir(d);if(!rmdir(dir)||errno==ENOENT)return 0;
        if(errno!=ENOTEMPTY||!some){if(why)errno=why;return -1;}
    }
}
static int firm_tree(const char *dir){                       // 落盘：里头的文件一个个来，夹子自己最后
    DIR *d=opendir(dir);if(!d)return -1;
    int bad=0;char p[LONGEST];struct stat s;struct dirent *e;
    while(!bad&&(errno=0,e=readdir(d))){
        if(dots(e->d_name))continue;if((bad=under(p,dir,e->d_name)||lstat(p,&s)))break;
        if(S_ISDIR(s.st_mode)){bad=firm_tree(p);continue;}
        const int fd=open(p,O_RDONLY|O_CLOEXEC);bad=fd<0||fsync(fd);const int why=errno;if(fd>=0)close(fd);errno=why;
    }
    if(!bad)bad=errno||fsync(dirfd(d));                      // 列到一半出错也是 NULL，只有 errno 认得出来
    const int why=errno;closedir(d);errno=why;return bad?-1:0;
}
static int same(const char *a,const char *b){                // 两个文件一个字节不差。改过没有只能真比：写进来的路不止一条，时间戳在 Windows 上又只到秒
    int x=open(a,O_RDONLY|O_CLOEXEC),y=open(b,O_RDONLY|O_CLOEXEC),ok=0;struct stat s,t;static char p[1<<16],q[1<<16];      // 提交时攥着锁，只有一个人用
    if(x>=0&&y>=0&&!fstat(x,&s)&&!fstat(y,&t)&&S_ISREG(s.st_mode)&&S_ISREG(t.st_mode)&&s.st_size==t.st_size)for(;;){
        const ssize_t n=read(x,p,sizeof p);if(n<0||read(y,q,sizeof q)!=n||memcmp(p,q,(size_t)n))break;if(!n){ok=1;break;}}
    if(x>=0)close(x);if(y>=0)close(y);return ok;
}
// 上回提交以后（或者开机抄副本以后）副本里每个文件的大小、改动时刻。都没变、而且记的时候那个时刻已经过去两秒，就是没动过，不用打开来比。
// 刚写完就记的不算数：钟走一格的工夫里再写一笔，时刻看不出来。换过副本就整张作废。没换成的那次也作废：表里记的是“和正本一样”。只是省工夫，拿不准的一律去比
#ifdef _WIN32
int64_t port_stamp(const char *p,int64_t *size);             // port/win/apple.c：百纳秒；-1 问不到
#else
static int64_t port_stamp(const char *p,int64_t *size){struct stat s;if(lstat(p,&s)||!S_ISREG(s.st_mode))return -1;*size=s.st_size;
#ifdef __APPLE__
    return s.st_mtimespec.tv_sec*10000000ll+s.st_mtimespec.tv_nsec/100;
#else
    return s.st_mtim.tv_sec*10000000ll+s.st_mtim.tv_nsec/100;
#endif
}
#endif
enum{KNOWN=1024};static struct{char name[40];int64_t size,at;unsigned turn;}known[KNOWN];static unsigned knownTurn=1;static int nKnown;
static void forget(void){knownTurn++;nKnown=0;}
static int seat(const char *name){                           // 这个名字在表里坐哪儿；没有就给个空的；坐不下是 -1
    if(strlen(name)>=sizeof known->name)return -1;unsigned h=2166136261u;for(const char *c=name;*c;c++)h=(h^(uint8_t)*c)*16777619u;
    for(int i=0;i<KNOWN;i++){const int k=(h+(unsigned)i)%KNOWN;if(known[k].turn!=knownTurn)return nKnown<KNOWN*3/4?k:-1;if(!strcmp(known[k].name,name))return k;}return -1;
}
static void note(const char *name,int64_t size,int64_t at){
    const int k=at<0?-1:seat(name);if(k<0)return;struct timespec t;clock_gettime(CLOCK_REALTIME,&t);if(known[k].turn!=knownTurn){known[k].turn=knownTurn;strcpy(known[k].name,name);nKnown++;}
    static int wait=-1;if(wait<0)wait=getenv("DM_SAVE_SETTLED")?0:20000000;known[k].size=size;known[k].at=t.tv_sec*10000000ll+t.tv_nsec/100-at>=wait?at:-1;      // DM_SAVE_SETTLED：走查用，不等那两秒
}
static int still(const char *name,int64_t size,int64_t at){const int k=at<0?-1:seat(name);return k>=0&&known[k].turn==knownTurn&&known[k].at==at&&known[k].size==size;}
static void note_all(void){                                  // 副本刚照正本抄好：两边一样
    forget();DIR *d=opendir(work);if(!d)return;char p[LONGEST];for(struct dirent *e;(e=readdir(d));){int64_t z=0;if(dots(e->d_name)||under(p,work,e->d_name))continue;const int64_t at=port_stamp(p,&z);note(e->d_name,z,at);}closedir(d);
}
// 照副本做出要换上去的那一夹，做完就是落了盘的。没变过的，直接把正本里那一份再挂个名字（硬链接）：它早落过盘，正本又从不原地改写。
// 只有变过的才抄、才落盘。整夹抄、整夹落盘在机械盘和 Windows 上一回要三百毫秒，每次停下来自动存都把游戏卡住（内测 某位玩家）。盘不认硬链接就照旧抄
static int tieless,spare;                                    // tieless：这儿挂不上硬链接；spare：.new 里留着对调下来的上一夹，是全的、落过盘的
static int renew(int *moved){
    if(mkdir(fresh,0755))return -1;DIR *d=opendir(work);if(!d)return -1;
    int bad=0,tied=0,cut=0;char p[LONGEST],q[LONGEST],r[LONGEST];struct stat s;struct dirent *e;
    while(!bad&&(errno=0,e=readdir(d))){
        if(dots(e->d_name))continue;if((bad=under(p,work,e->d_name)||under(q,home,e->d_name)||under(r,fresh,e->d_name)||lstat(p,&s)))break;
        int64_t z=0;const int64_t at=port_stamp(p,&z);const int old=still(e->d_name,z,at);note(e->d_name,z,at);      // 时刻要在抄之前问
        if(S_ISREG(s.st_mode)&&(old||same(p,q))){if(!link(q,r)){tied++;continue;}cut++;}
        ++*moved;if((bad=clonefile(p,r,0)))break;if(S_ISDIR(s.st_mode)){bad=firm_tree(r);continue;}
        const int fd=open(r,O_RDONLY|O_CLOEXEC);bad=fd<0||fsync(fd);const int why=errno;if(fd>=0)close(fd);errno=why;
    }
    if(!bad)bad=errno!=0;const int why=errno;closedir(d);errno=why;if(bad||STEP("flush"))return -1;
    if(cut&&!tied&&!tieless){tieless=1;LOG("save commit: 这儿挂不上硬链接，换成留着上一夹来改");}
    if(!(d=opendir(fresh)))return -1;bad=fsync(dirfd(d));const int not=errno;closedir(d);errno=not;return bad?-1:0;
}
// 挂不上硬链接的地方（安卓不许应用挂，优盘那种 exFAT 也没有）：对调下来的上一夹不删，下回拿它改。它早落过盘，只有和副本不一样的才抄、才落盘；副本里没有的拿掉。
// 改到一半断了也不要紧：正本没人碰，.new 开机时一律清掉。几百个文件从一回几百毫秒降到只看变了几个
static int amend(int *moved){
    DIR *d=opendir(work);if(!d)return -1;int bad=0;char p[LONGEST],r[LONGEST];struct stat s;struct dirent *e;
    while(!bad&&(errno=0,e=readdir(d))){
        if(dots(e->d_name))continue;if((bad=under(p,work,e->d_name)||under(r,fresh,e->d_name)||lstat(p,&s)))break;
        if(S_ISREG(s.st_mode)&&same(p,r))continue;
        ++*moved;if((unlink(r)&&errno!=ENOENT&&wipe(r))||clonefile(p,r,0)){bad=1;break;}if(S_ISDIR(s.st_mode)){bad=firm_tree(r);continue;}
        const int fd=open(r,O_RDONLY|O_CLOEXEC);bad=fd<0||fsync(fd);const int why=errno;if(fd>=0)close(fd);errno=why;
    }
    if(!bad)bad=errno!=0;int why=errno;closedir(d);errno=why;
    for(int some=1;!bad&&some;){                             // 边列边删会漏，删到一遍下来没有为止
        some=0;if(!(d=opendir(fresh)))return -1;
        while(!bad&&(errno=0,e=readdir(d))){
            if(dots(e->d_name))continue;if((bad=under(p,work,e->d_name)||under(r,fresh,e->d_name)))break;if(!lstat(p,&s))continue;
            if(errno!=ENOENT||(unlink(r)&&errno!=ENOENT&&wipe(r)))bad=1;else some=1,++*moved;
        }
        if(!bad)bad=errno!=0;why=errno;closedir(d);errno=why;
    }
    if(bad||STEP("flush")||!(d=opendir(fresh)))return -1;bad=fsync(dirfd(d));why=errno;closedir(d);errno=why;return bad?-1:0;
}
static void firm_above(const char *dir){                     // 上一层落盘，对调才算写下去了。没成只记一笔：换都换了，还是存成了
    char p[LONGEST];strlcpy(p,dir,sizeof p);char *cut=strrchr(p,'/');if(cut)cut[cut==p]=0;else strcpy(p,".");
    DIR *d=opendir(p);if(STEP("above")||!d||fsync(dirfd(d)))LOG("[RED] save commit: 上一层夹子没落盘 %s：%s",p,strerror(errno));
    if(d)closedir(d);
}
// 攥住这份存档：回 0 攥住了，1 有人在用，-1 别的错；文件号不关，程序没了系统自己松开
static int save_mine(const char *dir){
    char p[1100];snprintf(p,sizeof p,"%s.lock",dir);const int fd=STEP("lock")?-1:open(p,O_RDWR|O_CREAT|O_CLOEXEC,0644);if(fd<0)return -1;
    if(flock(fd,LOCK_EX|LOCK_NB)){const int why=errno;close(fd);errno=why;return why==EWOULDBLOCK?1:-1;}
    return 0;
}

// ---------- 开着的文件 ----------
// 句柄是“第几回用＋第几格”：原程序关过、没开成都还会拿旧的来写，要认得出来，不能写进别人的文件
static struct slot{int used,fd,writes;uint32_t turn;}slots[8];static unsigned nWrites;
static struct slot *slot(uint64_t h){const uint64_t i=(h&255)-1;return i<sizeof slots/sizeof *slots&&slots[i].used&&slots[i].turn==h>>8?slots+i:NULL;}
static int shut(struct slot *s){s->used=0;return close(s->fd);}
void dm_fs_poison_save(int why){int none=0;atomic_compare_exchange_strong(&spoiled,&none,why?why:EIO);}
static Result answer(int why){return why==ENOENT?NOT_FOUND:why==EEXIST?EXISTS:RES_FAIL;}
static Result lost(const char *what,int why){dm_fs_poison_save(why);LOG("[RED] save write: %s没成：%s，这次存档作废",what,strerror(why));return answer(why);}
static int place(char *p,const char *path){                  // save:/ 后面只认一个平常名字
    const char *n=path+5;if(mode&&*n++=='/'&&*n&&*n!='.'&&strlen(n)<64&&!strpbrk(n,"/\\"))return under(p,mode==WRITABLE?work:home,n);
    errno=ENOENT;return -1;
}
Result dm_save_type(int32_t *out,const char *path){
    HOLD;char p[LONGEST];struct stat s;if(place(p,path)||stat(p,&s))return answer(errno);
    *out=!S_ISDIR(s.st_mode);return RES_OK;
}
Result dm_save_create(const char *path,int64_t size){
    dm_fs_save_settle();HOLD;if(mode!=WRITABLE)return RES_FAIL;
    char p[LONGEST];if(place(p,path))return NOT_FOUND;
    const int fd=open(p,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0644);if(fd<0)return errno==EEXIST?EXISTS:lost("新建",errno);
    int why=ftruncate(fd,size)?errno:0;if(close(fd)&&!why)why=errno;
    if(why){unlink(p);return lost("定大小",why);}
    return RES_OK;
}
Result dm_save_delete(const char *path){
    dm_fs_save_settle();HOLD;if(mode!=WRITABLE)return RES_FAIL;
    char p[LONGEST];return !place(p,path)&&!unlink(p)?RES_OK:errno==ENOENT?NOT_FOUND:lost("删",errno);
}
Result dm_save_open(uint64_t *out,const char *path,int how){
    if(how&2)dm_fs_save_settle();HOLD;const int writes=how&2;if(writes&&mode!=WRITABLE)return RES_FAIL;
    struct slot *s=slots,*end=slots+sizeof slots/sizeof *slots;while(s<end&&s->used)s++;
    char p[LONGEST];int fd=-1;if(s==end)errno=EMFILE;else if(!place(p,path))fd=open(p,(writes?O_RDWR:O_RDONLY)|O_CLOEXEC);
    if(fd<0)return writes?lost("以写打开",errno):answer(errno);
    *s=(struct slot){1,fd,writes,s->turn+1};*out=(uint64_t)s->turn<<8|(uint64_t)(s-slots+1);return RES_OK;
}
Result dm_save_size(int64_t *out,uint64_t h){HOLD;struct slot *f=slot(h);struct stat s;const int ok=f&&!fstat(f->fd,&s);*out=ok?s.st_size:0;return ok?RES_OK:RES_FAIL;}
Result dm_save_read(size_t *got,uint64_t h,int64_t at,void *to,size_t n){
    HOLD;struct slot *s=slot(h);if(!s)return RES_FAIL;size_t done=0;
    while(done<n){const ssize_t k=pread(s->fd,(char *)to+done,n-done,at+(int64_t)done);if(!k)break;if(k>0)done+=(size_t)k;else if(errno!=EINTR)return RES_FAIL;}
    *got=done;return RES_OK;
}
Result dm_save_write(uint64_t h,int64_t at,const void *from,size_t n){
    dm_fs_save_settle();HOLD;if(mode!=WRITABLE)return RES_FAIL;struct slot *s=slot(h);size_t done=0;nWrites++;
    int why=!s||!s->writes?EBADF:0;const char *t=getenv("DM_TEST_FS_FAIL");unsigned nth=0;int as=ENOSPC;if(t&&sscanf(t,"write:%u:%d",&nth,&as)>0&&nth==nWrites)why=as;
    while(!why&&done<n){const ssize_t k=pwrite(s->fd,(const char *)from+done,n-done,at+(int64_t)done);if(k>0)done+=(size_t)k;else if(!k)why=ENOSPC;else if(errno!=EINTR)why=errno;}
    return why?lost("写",why):RES_OK;
}
void dm_save_close(uint64_t h){HOLD;struct slot *s=slot(h);if(s&&shut(s)&&s->writes&&errno!=EINTR)lost("关",errno);}

// ---------- 挂上、提交、补救 ----------
__attribute__((weak)) void front_save_failed(int why){LOG("[RED] 存档没写成：%s",strerror(why));}      // 真身在 front.m，告诉玩家。叫它时不能攥着锁；后台存的，在后台线程上叫
static int copy_anew(void){spare=0;                          // 扔掉上回剩下的，照正本做一份副本
    if((!mkdir(home,0755)||errno==EEXIST)&&!STEP("mountwipe")&&!wipe(work)&&!wipe(fresh)&&!wipe(redo)&&!STEP("mountclone")&&!clonefile(home,work,0)){atomic_store(&spoiled,0);note_all();spare=tieless&&!clonefile(home,fresh,0)&&!firm_tree(fresh);if(!spare)wipe(fresh);return 0;}      // 早知道挂不上的，先备一夹：不然头一回自动存还是全抄
    const int why=errno?errno:EIO;wipe(work);errno=why;return -1;      // 抄了半截的不能留：小账看见 .work 在，就会去读它
}
static int copy_again(void){                                 // 作废了：副本照正本换一份。换之前开的句柄一律不认了
    forget();
    for(size_t i=0;i<sizeof slots/sizeof *slots;i++)if(slots[i].used)shut(slots+i);
    if(!STEP("rewipe")&&!wipe(redo)&&!STEP("reclone")&&!clonefile(home,redo,0)&&!STEP("reswap")&&!renamex_np(redo,work,RENAME_SWAP)){if(!STEP("redrop"))wipe(redo);return 0;}
    const int why=errno;wipe(redo);errno=why;return -1;
}
Result dm_save_mount(void){
    const char *d=getenv("DM_SAVE");if(!d||!*d)die("没设 DM_SAVE，不知道存档放哪");if(strlen(d)>=1000)die("存档夹的路径太长：%s",d);
    int why=0;{
        HOLD;if(mode)return RES_OK;
        snprintf(home,sizeof home,"%s",d);snprintf(work,sizeof work,"%s.work",d);snprintf(fresh,sizeof fresh,"%s.new",d);snprintf(redo,sizeof redo,"%s.work.re",d);
#ifdef __ANDROID__
        tieless=1;                                           // 系统按规矩拦（SELinux 不给应用 link），问一回记一条，别去碰
#else
        tieless=getenv("DM_SAVE_TIELESS")!=NULL;             // 走查用
#endif
        if((unheld=save_mine(home))>0){LOG("[RED] 别的程序正开着这份存档：%s",home);return IN_USE;}
        if(unheld)LOG("[RED] 锁攥不上 %s.lock：%s。照样开",home,strerror(errno));      // 不能回失败，原程序会停机
        if(copy_anew()){why=errno;LOG("[RED] save transaction: %s opened read-only instead：%s",home,strerror(why));}
        mode=why?READ_ONLY:WRITABLE;
    }
    if(why)front_save_failed(why);
    return RES_OK;
}
// 原程序存一份要提交两回（这一格、系统记录）。bookSave 前后各叫一声，两回并成一回办：少落一次盘，断在哪儿也不会只存进一半
static int batch,owed;
static int commit(void){                                     // 回 0 或错误号
    HOLD;if(batch){owed=1;return 0;}if(mode!=WRITABLE)return 0;                         // 回成，可提交次数不涨，ledger.h 看得出没存上
    const uint64_t t0=now_ns();uint64_t t1=0,t2=0;static int slow=-1;if(slow<0)slow=getenv("SLOW_DISK")?atoi(getenv("SLOW_DISK")):0;if(slow)usleep(slow*1000);      // SLOW_DISK=毫秒 装作硬盘慢，和 scribe.h 一个意思
    for(size_t i=0;i<sizeof slots/sizeof *slots;i++)if(slots[i].used)LOG("[RED] save commit: 还有存档文件没关");
    int why=atomic_exchange(&spoiled,0);
    if(why){const int stuck=copy_again();if(stuck)dm_fs_poison_save(why);LOG("[RED] save commit: 这次作废，正本没动：%s%s",strerror(why),stuck?"。副本也没换成，下次再换":"");return why;}
    struct stat had;if(spare&&(lstat(fresh,&had)||!S_ISDIR(had.st_mode)))spare=0;      // Windows 的对调分三步，末一步没成时旧的一夹就没了：照头一回那样全抄
    int bad=STEP("wipe")||(!spare&&wipe(fresh))||STEP("clone"),moved=-1;
#ifdef __APPLE__
    static int each=-1;if(each<0)each=getenv("DM_SAVE_EACH")!=NULL;      // 苹果的盘整夹克隆、落盘不到一毫秒，照旧；走查用这个开关走别家那条路
    if(!each){bad=bad||clonefile(work,fresh,0);if(!bad){t1=now_ns();bad=STEP("flush")||firm_tree(fresh);t2=now_ns();}}
    else
#endif
    if(!bad){t1=now_ns();moved=0;bad=spare?amend(&moved):renew(&moved);t2=now_ns();}      // 先落盘后对调，反过来断电会换上来一堆空文件
    if(bad||STEP("swap")||renamex_np(fresh,home,RENAME_SWAP)){why=errno?errno:EIO;forget();spare=0;wipe(fresh);LOG("[RED] save commit: 没换成，正本没动：%s",strerror(why));return why;}      // 副本是好的，留着，下次一起带上
    firm_above(home);if(!(spare=tieless)&&!STEP("drop"))wipe(fresh);      // 删不掉不要紧，下次提交、下次开机都会再删
    LOG("save commit #%llu: %llu us, flushing %llu us (%u save writes, 换了 %d 个)",(unsigned long long)atomic_fetch_add(&commits,1)+1,(unsigned long long)(now_ns()-t0)/1000,(unsigned long long)(t2-t1)/1000,nWrites,moved);return 0;
}
static void *carry(void *x){(void)x;const int why=commit();if(why)front_save_failed(why);pthread_mutex_lock(&afterGate);atomic_store(&after,0);pthread_cond_broadcast(&afterDone);pthread_mutex_unlock(&afterGate);return NULL;}
Result dm_save_commit(void){dm_fs_save_settle();const int why=commit();if(why)front_save_failed(why);return why?RES_FAIL:RES_OK;}
// on：1 开头，0 收尾、当场提交，-1 收尾、交给后台。后台的成没成，等 dm_fs_save_busy 回 0 再看提交次数
void dm_fs_save_batch(int on){
    {HOLD;if(on>0){batch++;return;}if(!batch||--batch||!owed)return;owed=0;}
    pthread_t t;if(on<0&&!atomic_exchange(&after,1)){if(!pthread_create(&t,NULL,carry,NULL)){pthread_detach(t);return;}carry(NULL);return;}      // 线程开不出来就当场办
    dm_save_commit();}
// ---------- 删一格 ----------
// 玩家删存档：副本里拿掉这一格的原档和小账，照常提交一回，所以断在哪儿，正本不是整格都在就是整格都没有。没删成，副本照正本换回来，不许下一次提交把它悄悄带走。
// 动手之前先留底：旁边的 .gone/时刻-第几格/，最多十份，早的先清。界面上不提，误删了来找我们时能救。
// 留底是给正本里的文件再挂个名字，不占地方：盘满了来删档腾地方的也删得掉。正本从不原地改写，挂着的不会跟着变；盘不认硬链接就抄一份
enum{GONE=10};
static int each_mine(const char *dir,int (*mine)(const char *),const char *to){      // 名字对得上的：给了 to 就在那边挂一份，没给就删掉。边列边删会漏，删到一遍下来没有为止
    char p[LONGEST],q[LONGEST];for(int some=1;some;){
        some=0;DIR *d=opendir(dir);if(!d)return -1;int bad=0;struct dirent *e;
        while(!bad&&(errno=0,e=readdir(d))){
            if(dots(e->d_name)||!mine(e->d_name))continue;if((bad=under(p,dir,e->d_name)))break;
            if(to)bad=under(q,to,e->d_name)||(link(p,q)&&clonefile(p,q,0));else if(unlink(p)&&errno!=ENOENT)bad=1;else some=1;
        }
        if(!bad)bad=errno!=0;const int why=errno;closedir(d);errno=why;if(bad)return -1;
    }
    return 0;
}
static int bin_it(int slot,int (*mine)(const char *),char *to){
    char bin[LONGEST],part[LONGEST];struct timespec t;clock_gettime(CLOCK_REALTIME,&t);
    if(STEP("bin")||snprintf(bin,sizeof bin,"%s.gone",home)>=LONGEST||snprintf(part,sizeof part,"%s/part",bin)>=LONGEST||snprintf(to,LONGEST,"%s/%013lld-%02d",bin,(long long)t.tv_sec*1000+t.tv_nsec/1000000,slot+1)>=LONGEST)return -1;
    if((mkdir(bin,0755)&&errno!=EEXIST)||wipe(part)||mkdir(part,0755)||each_mine(home,mine,part)||rename(part,to)){const int why=errno;wipe(part);*to=0;errno=why;return -1;}
    return 0;
}
static void bin_thin(void){                                  // 只留最近十份。清不掉不要紧，下回再清
    char bin[LONGEST],p[LONGEST];snprintf(bin,sizeof bin,"%s.gone",home);
    for(;;){DIR *d=opendir(bin);if(!d)return;int n=0;char old[64]="";
        for(struct dirent *e;(e=readdir(d));)if(e->d_name[0]>='0'&&e->d_name[0]<='9'&&strlen(e->d_name)<sizeof old){n++;if(!*old||strcmp(e->d_name,old)<0)strcpy(old,e->d_name);}
        closedir(d);if(n<=GONE||under(p,bin,old)||wipe(p))return;}
}
int dm_fs_save_remove(int slot,int (*mine)(const char *)){   // 回 0 删掉了，或错误号：没删，一样不少
    dm_fs_save_settle();
    char kept[LONGEST]="";int why=0;
    {HOLD;if(mode!=WRITABLE)return EROFS;if(bin_it(slot,mine,kept)||STEP("strip")||each_mine(work,mine,NULL))why=errno?errno:EIO;}
    if(!why)why=commit();
    HOLD;if(!why){bin_thin();LOG("save remove: 第 %d 格删掉了，留底 %s",slot+1,kept);return 0;}
    if(copy_again())dm_fs_poison_save(why);if(*kept)wipe(kept);
    LOG("[RED] save remove: 第 %d 格没删掉：%s",slot+1,strerror(why));return why;
}
uint64_t dm_fs_commit_count(void){return atomic_load(&commits);}
int dm_fs_save_sealed(void){return mode==READ_ONLY;}
// 动笔存盘之前叫，在小账之前，这时换副本冲不掉谁。上回没挂成可写的、作废了副本没换成的，这里再试一遍：玩家可能刚腾出地方
void dm_fs_save_revive(void){
    dm_fs_save_settle();
    if(!mode||(mode==WRITABLE&&!spoiled))return;
    HOLD;
    if(mode==WRITABLE){const int why=atomic_exchange(&spoiled,0);if(!copy_again())LOG("save transaction: 作废的副本换好了");else{dm_fs_poison_save(why);LOG("[RED] save transaction: 作废的副本还是换不成：%s",strerror(errno));}}
    else if(unheld&&(unheld=save_mine(home))>0)LOG("[RED] 别的程序正开着这份存档：%s",home);      // 开机时锁没攥成，这中间可能有人开了：不能去动他的副本
    else if(copy_anew())LOG("[RED] save transaction: %s 还是只能读：%s",home,strerror(errno));
    else{mode=WRITABLE;LOG("save transaction: %s is writable again",home);}
}
