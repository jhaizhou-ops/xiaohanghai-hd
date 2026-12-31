// port/win/inc、unix.h 里那些 Unix 接口在 Windows 上的实现
#include <windows.h>
#include <sys/mman.h>
#include <errno.h>
#include <malloc.h>
#include <locale.h>
#include <stdio.h>
#include <signal.h>
// 素材可能在资源包里，先问 pack.cpp。别的程序（对拍那几个）不带它
#include "pack.h"
#pragma weak pack_view
#pragma weak pack_ours
#pragma weak pack_stat
#pragma weak pack_list
#pragma weak pack_real
extern int _fmode;
__attribute__((constructor(101))) static void up(void){_fmode=_O_BINARY;_setmode(0,_O_BINARY);_setmode(1,_O_BINARY);_setmode(2,_O_BINARY);setlocale(LC_ALL,".UTF8");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);}      // 文件一律按原样读写，文件名按 UTF-8，出事不弹窗
// ---------- 内存 ----------
size_t w_lack;unsigned long long w_lackAt;static void lack(size_t n){const DWORD e=GetLastError();if(e==ERROR_COMMITMENT_LIMIT||e==ERROR_NOT_ENOUGH_MEMORY||e==ERROR_NO_SYSTEM_RESOURCES||e==ERROR_COMMITMENT_MINIMUM)w_lack=n,w_lackAt=GetTickCount64();}      // 系统不肯再给：头一次要多少没要到，弹框要说（port/gpu/room_win.inc）
static DWORD prot_(int p){return p&PROT_EXEC?p&PROT_WRITE?PAGE_EXECUTE_READWRITE:PAGE_EXECUTE_READ:p&PROT_WRITE?PAGE_READWRITE:p&PROT_READ?PAGE_READONLY:PAGE_NOACCESS;}
void *mmap(void *at,size_t n,int prot,int flags,int fd,int64_t off){
    if(!n){errno=EINVAL;return MAP_FAILED;}
    size_t z;const char *v=fd>=0&&pack_view?pack_view(fd,&z):0;      // 资源包早就整个映射着：只读的直接给那一段，要写的另抄一份
    if(v){v+=off;if(!(prot&PROT_WRITE)&&!(flags&MAP_FIXED)&&!((uintptr_t)v&4095))return (void*)v;char *p=mmap(at,n,PROT_READ|PROT_WRITE,(flags&MAP_FIXED)|MAP_PRIVATE|MAP_ANON,-1,0);if(p==MAP_FAILED)return p;if((size_t)off<z)memcpy(p,v,n<z-off?n:z-off);mprotect(p,n,prot);return p;}
    if(fd>=0&&!(flags&MAP_ANON)){                          // 文件：对齐到 64 KB 映射；固定地址的读进来
        if(!(flags&MAP_FIXED)&&!(off&0xffff)){
            HANDLE h=(HANDLE)_get_osfhandle(fd),m=CreateFileMappingW(h,0,PAGE_WRITECOPY,0,0,0);if(m){void *p=MapViewOfFileEx(m,FILE_MAP_COPY,(DWORD)(off>>32),(DWORD)off,0,0);CloseHandle(m);if(p){DWORD o;VirtualProtect(p,n,prot&PROT_WRITE?PAGE_WRITECOPY:PAGE_READONLY,&o);return p;}}
        }
        void *p=mmap(at,n,PROT_READ|PROT_WRITE,flags|MAP_ANON,-1,0);if(p==MAP_FAILED)return p;for(size_t k=0;k<n;){int64_t r=pread(fd,(char*)p+k,n-k,off+(int64_t)k);if(r<0){const int e=errno;munmap(p,n);errno=e?e:EIO;return MAP_FAILED;}if(!r)break;k+=(size_t)r;}mprotect(p,n,prot);return p;/* 读不到要报错。从前悄悄给一块全零的，上头以为是文件坏了 */
    }
    const int none=prot==PROT_NONE;
    if(flags&MAP_FIXED){
        MEMORY_BASIC_INFORMATION q;if(VirtualQuery(at,&q,sizeof q)&&q.State!=MEM_FREE){                     // 落在早先留好的一片里
            if(none){VirtualFree(at,n,MEM_DECOMMIT);return at;}
            VirtualFree(at,n,MEM_DECOMMIT);if(VirtualAlloc(at,n,MEM_COMMIT,prot_(prot)))return at;lack(n);errno=ENOMEM;return MAP_FAILED;}
        void *p=VirtualAlloc(at,n,MEM_RESERVE|(none?0:MEM_COMMIT),prot_(prot));if(p!=at){if(p)VirtualFree(p,0,MEM_RELEASE);else lack(n);errno=ENOMEM;return MAP_FAILED;}return p;
    }
    void *p=at?VirtualAlloc(at,n,MEM_RESERVE|(none?0:MEM_COMMIT),prot_(prot)):0;
    if(!p&&n>=1ull<<24)for(uint64_t b=0x1000000000ull;!p&&b<0x8000000000ull;b+=0x800000000ull)p=VirtualAlloc((void*)b,n,MEM_RESERVE|(none?0:MEM_COMMIT),prot_(prot));      // 大块往低处放：Switch 的地址不超过 39 位，原程序有地方会截
if(!p)p=VirtualAlloc(0,n,MEM_RESERVE|(none?0:MEM_COMMIT),prot_(prot));if(!p){lack(n);errno=ENOMEM;return MAP_FAILED;}return p;
}
int munmap(void *at,size_t n){
    if(pack_ours&&pack_ours(at))return 0;
    MEMORY_BASIC_INFORMATION q;if(!VirtualQuery(at,&q,sizeof q))return -1;if(q.Type==MEM_MAPPED)return UnmapViewOfFile(q.AllocationBase)?0:-1;
    if(q.AllocationBase==at&&q.RegionSize>=n&&VirtualFree(at,0,MEM_RELEASE))return 0;return VirtualFree(at,n,MEM_DECOMMIT)?0:-1;      // 只还一截：内容还掉，地址留着
}
int mprotect(void *at,size_t n,int prot){
    if(pack_ours&&pack_ours(at)){if(!(prot&PROT_WRITE))return 0;errno=EACCES;return -1;}
    char *p=(char*)((uintptr_t)at&~4095ull),*e=(char*)(((uintptr_t)at+n+4095)&~4095ull);
    while(p<e){MEMORY_BASIC_INFORMATION q;if(!VirtualQuery(p,&q,sizeof q)||q.State==MEM_FREE){errno=ENOMEM;return -1;}size_t k=(char*)q.BaseAddress+q.RegionSize-p;if(k>(size_t)(e-p))k=(size_t)(e-p);
        DWORD o;if(q.State==MEM_RESERVE){if(prot!=PROT_NONE&&!VirtualAlloc(p,k,MEM_COMMIT,prot_(prot))){lack(k);errno=ENOMEM;return -1;}}else if(!VirtualProtect(p,k,prot_(prot),&o)){errno=EACCES;return -1;}p+=k;}
    if(prot&PROT_EXEC)FlushInstructionCache(GetCurrentProcess(),at,n);return 0;
}
int madvise(void *at,size_t n,int how){return 0;}int msync(void *at,size_t n,int how){return 0;}int mlock(const void *p,size_t n){return 0;}int munlock(const void *p,size_t n){return 0;}
// Windows 会检查整块缓冲区，不只是真要写的那截：先按文件大小收短
int64_t pread(int fd,void *p,size_t n,int64_t off){size_t k;const char *v=pack_view?pack_view(fd,&k):0;if(v){if(off<0){errno=EINVAL;return -1;}if((size_t)off>=k)return 0;if(n>k-off)n=k-off;memcpy(p,v+off,n);return n;}OVERLAPPED o={0};o.Offset=(DWORD)off;o.OffsetHigh=(DWORD)(off>>32);DWORD got=0;LARGE_INTEGER z;if(GetFileSizeEx((HANDLE)_get_osfhandle(fd),&z)){if(off>=z.QuadPart)return 0;if((int64_t)n>z.QuadPart-off)n=(size_t)(z.QuadPart-off);}if(n>1u<<30)n=1u<<30;if(!ReadFile((HANDLE)_get_osfhandle(fd),p,(DWORD)n,&got,&o)&&GetLastError()!=ERROR_HANDLE_EOF){errno=EIO;return -1;}return got;}
int64_t pwrite(int fd,const void *p,size_t n,int64_t off){OVERLAPPED o={0};o.Offset=(DWORD)off;o.OffsetHigh=(DWORD)(off>>32);DWORD got=0;if(!WriteFile((HANDLE)_get_osfhandle(fd),p,(DWORD)n,&got,&o)){errno=EIO;return -1;}return got;}
// ---------- 信号：把出事的线程改道到 land，在正常环境里叫处理函数 ----------
static struct sigaction act[32];static __thread struct{_Alignas(64) unsigned char room[4096];CONTEXT *c;siginfo_t i;int sig;}hit;
// 现场连 AVX 的扩展区一起抄：标志里说有、内容却没给，系统会拒绝恢复
static CONTEXT *keep(unsigned char *room,CONTEXT *from){DWORD n=4096;CONTEXT *k=0;if(!InitializeContext(room,from->ContextFlags,&k,&n)||(from->ContextFlags&0x40&&!SetXStateFeaturesMask(k,XSTATE_MASK_AVX))||!CopyContext(k,from->ContextFlags,from))abort();return k;}
void w_crash(int,siginfo_t*,const void*,void(*)(int,siginfo_t*,void*)) __attribute__((weak));      // 宿主层要看寄存器，在 apple.c；对拍程序不带
static void land(void){_Alignas(64) unsigned char room[4096];CONTEXT *c=keep(room,hit.c);siginfo_t i=hit.i;const int s=hit.sig;if(w_crash)w_crash(s,&i,c,act[s].sa_sigaction);else act[s].sa_sigaction(s,&i,0);RtlRestoreContext(c,0);abort();}
static void detour(CONTEXT *c){c->Rsp=((c->Rsp-512)&~15ull)-8;c->Rip=(DWORD64)land;}      // 让过现场的栈
static LONG take(EXCEPTION_POINTERS *e){
    const DWORD k=e->ExceptionRecord->ExceptionCode;const int s=k==EXCEPTION_ACCESS_VIOLATION||k==EXCEPTION_IN_PAGE_ERROR||k==EXCEPTION_DATATYPE_MISALIGNMENT||k==EXCEPTION_STACK_OVERFLOW?SIGSEGV:k==EXCEPTION_ILLEGAL_INSTRUCTION||k==EXCEPTION_PRIV_INSTRUCTION?SIGILL:k==EXCEPTION_BREAKPOINT?SIGTRAP:k==EXCEPTION_INT_DIVIDE_BY_ZERO||k==EXCEPTION_INT_OVERFLOW?SIGFPE:0;
    if(!s||!act[s].sa_sigaction)return EXCEPTION_CONTINUE_SEARCH;hit.c=keep(hit.room,e->ContextRecord);hit.sig=s;hit.i.si_signo=s;hit.i.si_code=0;hit.i.si_addr=(void*)(s==SIGSEGV?e->ExceptionRecord->ExceptionInformation[1]:e->ContextRecord->Rip);detour(e->ContextRecord);return EXCEPTION_CONTINUE_EXECUTION;
}
// 当场拦的只有我们自己程序里出的事。反外挂、录屏、杀毒会把自己塞进来，里头常有自己接得住的小异常；这一道排在所有人前面，
// 不分是谁的一律当崩，游戏就一打开就退（2026-12-26 内测，nProtect GameGuard 的 npggNT64.des）。别人模块里的先让它自己处理，没人接的走 last
extern IMAGE_DOS_HEADER __ImageBase;
static LONG CALLBACK veh(EXCEPTION_POINTERS *e){static size_t size;if(!size)size=((IMAGE_NT_HEADERS*)((char*)&__ImageBase+__ImageBase.e_lfanew))->OptionalHeader.SizeOfImage;return (size_t)e->ExceptionRecord->ExceptionAddress-(size_t)&__ImageBase<size?take(e):EXCEPTION_CONTINUE_SEARCH;}
static LPTOP_LEVEL_EXCEPTION_FILTER prior;static LONG WINAPI last(EXCEPTION_POINTERS *e){const LONG r=take(e);return r==EXCEPTION_CONTINUE_SEARCH&&prior?prior(e):r;}
int sigaction(int s,const struct sigaction *a,struct sigaction *old){static int once;if(!once++)AddVectoredExceptionHandler(1,veh),prior=SetUnhandledExceptionFilter(last);if(old)*old=act[s];if(a)act[s]=*a;return 0;}
static DWORD WINAPI bell(void *s){Sleep((DWORD)(uintptr_t)s*1000);if(act[SIGALRM].sa_handler)act[SIGALRM].sa_handler(SIGALRM);return 0;}
unsigned alarm(unsigned s){if(s)CreateThread(0,0,bell,(void*)(uintptr_t)s,0,0);return 0;}      // 只有崩溃记录用：几秒没写完就退
static HANDLE timed;static volatile LONG64 due;typedef __typeof__(hit) Hit;static Hit *timedHit;
static DWORD WINAPI clockwork(void *p){for(;;){Sleep(2);LONG64 d=due;if(!d||(LONG64)GetTickCount64()<d)continue;if(InterlockedCompareExchange64(&due,0,d)!=d)continue;
    SuspendThread(timed);CONTEXT c;c.ContextFlags=CONTEXT_ALL;if(GetThreadContext(timed,&c)){timedHit->c=keep(timedHit->room,&c);timedHit->sig=SIGALRM;timedHit->i.si_signo=SIGALRM;timedHit->i.si_addr=0;detour(&c);SetThreadContext(timed,&c);}ResumeThread(timed);}return 0;}
int setitimer(int which,const struct itimerval *v,struct itimerval *old){
    if(!timed){timedHit=&hit;DuplicateHandle(GetCurrentProcess(),GetCurrentThread(),GetCurrentProcess(),&timed,0,0,DUPLICATE_SAME_ACCESS);CreateThread(0,0,clockwork,0,0,0);}
    const LONG64 ms=v->it_value.tv_sec*1000ll+v->it_value.tv_usec/1000;InterlockedExchange64(&due,ms?(LONG64)GetTickCount64()+ms:0);return 0;
}

int w_timedwait(pthread_cond_t *c,pthread_mutex_t *m,const struct timespec *t){      // 先粗等到差一毫秒多，剩下的零头用高精度定时器补齐
    LARGE_INTEGER f,a,b;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&a);const long long want=t->tv_sec*1000000000ll+t->tv_nsec,rough=want-2200000;
    if(rough>=1000000){struct timespec r={rough/1000000000,rough%1000000000/1000000*1000000};const int e=pthread_cond_timedwait_relative_np(c,m,&r);if(e!=ETIMEDOUT)return e;}
    QueryPerformanceCounter(&b);const long long left=want-(long long)((b.QuadPart-a.QuadPart)*1e9/f.QuadPart);if(left<=0)return ETIMEDOUT;
    pthread_mutex_unlock(m);struct timespec r={left/1000000000,left%1000000000};w_nanosleep(&r,0);pthread_mutex_lock(m);return ETIMEDOUT;}
