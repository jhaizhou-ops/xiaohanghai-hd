// 存档提交在真盘上的走查：hle_save.c 原样包进来，照原程序的次序一批一批存，由 savewin.py 那边的 savedrill.py 随机时刻杀掉、再开、逐字节核。
// save 存档夹 从第几批起 存几批 每批之间歇几毫秒。每个文件的字节照名字和批号填，savedrill.py 按同一条公式另算
#include "hle_save.c"
#include <windows.h>
void port_heal(const char*,int);
enum{SLOT=107520};static const char *const BOOKS[6]={"crest","love","casino","lamp","site","wonder"};
static void fill(uint8_t *b,const char *name,unsigned ver,size_t n){uint32_t k=ver*2654435761u;for(;*name;name++)k=k*31+(uint8_t)*name;for(size_t i=0;i<n;i++)b[i]=(uint8_t)((k>>i%4*8)+i*7+(i>>8)*13);}
static int put(const char *name,unsigned ver,size_t n){static uint8_t b[SLOT];char p[80];snprintf(p,sizeof p,"save:/%s",name);uint64_t h=0;int64_t z=0;int32_t t;fill(b,name,ver,n);
    if(dm_save_type(&t,p))dm_save_create(p,(int64_t)n);if(dm_save_open(&h,p,2))return 1;const int bad=dm_save_write(h,0,b,n);dm_save_close(h);return bad;}
static unsigned pick(unsigned i){return (i*2654435761u>>16)%50;}      // 第 i 批存进哪一格
int main(int n,char **v){
    setvbuf(stdout,0,_IONBF,0);setvbuf(stderr,0,_IONBF,0);char up[1024];snprintf(up,sizeof up,"%s",v[1]);char *cut=strrchr(up,'/');*cut=0;port_heal(up,1);
    static char e[1100];snprintf(e,sizeof e,"DM_SAVE=%s",v[1]);_putenv(e);const int bad=dm_save_mount();printf("挂上 %d 样子 %d\n",bad,(int)mode);if(mode!=WRITABLE)return 2;
    const unsigned from=atoi(v[2]),most=atoi(v[3]);const int rest=atoi(v[4]),late=getenv("LATE")!=0;      // LATE=1：交给后台，“等”是游戏那头站了几毫秒
    LARGE_INTEGER f,a,z;QueryPerformanceFrequency(&f);
    for(unsigned i=from;i<from+most;i++){
        char s[40];dm_fs_save_batch(1);snprintf(s,sizeof s,"sc_slot%02u",pick(i));int bad=put(s,i,SLOT);for(int k=0;k<6;k++){snprintf(s,sizeof s,"%s_%02u",BOOKS[k],pick(i));bad|=put(s,i,300+40*k);}
        dm_save_commit();bad|=put("system",i,256);dm_save_commit();const uint64_t was=dm_fs_commit_count();QueryPerformanceCounter(&a);dm_fs_save_batch(late?-1:0);QueryPerformanceCounter(&z);const LONGLONG wait=z.QuadPart-a.QuadPart;dm_fs_save_settle();QueryPerformanceCounter(&z);if(late)printf("等 %.1f\n",wait*1e3/f.QuadPart);
        printf("%s %u %.1f\n",!bad&&dm_fs_commit_count()>was?"成":"没成",i,(z.QuadPart-a.QuadPart)*1e3/f.QuadPart);if(rest)Sleep(rest);}
    puts("完");return 0;}
void dm_log(const char *f,...){va_list a;va_start(a,f);vfprintf(stderr,f,a);va_end(a);fputc('\n',stderr);}
uint64_t now_ns(void){LARGE_INTEGER f,a;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&a);return (uint64_t)(a.QuadPart*1e9/f.QuadPart);}
// posix.c 里这两个还管资源包，牵着一大串；这儿只要盘上的，照它的写法
#include <io.h>
int64_t pread(int fd,void *p,size_t n,int64_t off){OVERLAPPED o={0};o.Offset=(DWORD)off;o.OffsetHigh=(DWORD)(off>>32);DWORD k=0;if(!ReadFile((HANDLE)_get_osfhandle(fd),p,(DWORD)n,&k,&o)&&GetLastError()!=ERROR_HANDLE_EOF){errno=EIO;return -1;}return k;}
int64_t pwrite(int fd,const void *p,size_t n,int64_t off){OVERLAPPED o={0};o.Offset=(DWORD)off;o.OffsetHigh=(DWORD)(off>>32);DWORD k=0;if(!WriteFile((HANDLE)_get_osfhandle(fd),p,(DWORD)n,&k,&o)){errno=GetLastError()==ERROR_DISK_FULL?ENOSPC:EIO;return -1;}return k;}
