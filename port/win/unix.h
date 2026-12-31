// 编 Windows 版时排在每个文件最前（-include）：补上 mingw 没有的那些 Unix 小东西
#pragma once
#ifndef __ASSEMBLER__
#define _GNU_SOURCE 1
#include <stdint.h>
#include <stddef.h>
#define _CRT_RAND_S
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <io.h>
#include <direct.h>
#include <fcntl.h>
#ifdef __cplusplus
extern "C" {
#endif
#include <stdio.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/stat.h>
// 线程槽：原程序按“数组起点＋编号×8”直接取，所以要一条线程一排连着的格子，不能用系统自带的
typedef unsigned long long w_key_t;int w_key_create(w_key_t*,void(*)(void*));int w_key_delete(w_key_t);int w_setspecific(w_key_t,const void*);void *w_getspecific(w_key_t);
#ifndef PORT_WIN_POSIX                                     // apple.c 自己要用系统原来的
#define pthread_key_t w_key_t                              // 宿主层拿它当 64 位数读
#define pthread_key_create w_key_create
#define pthread_key_delete w_key_delete
#define pthread_setspecific w_setspecific
#define pthread_getspecific w_getspecific
#endif
#define flockfile(f) _lock_file(f)
#define funlockfile(f) _unlock_file(f)
static inline int ftrylockfile(FILE *f){_lock_file(f);return 0;}
static inline int getpagesize(void){return 4096;}
#define _SC_PAGESIZE 30
#define _SC_NPROCESSORS_ONLN 84
long sysconf(int);int setenv(const char*,const char*,int);int unsetenv(const char*);size_t strlcpy(char*,const char*,size_t),strlcat(char*,const char*,size_t);
int w_fsync(int);
#define fsync(f) w_fsync(f)
#ifndef EDQUOT
#define EDQUOT 10069
#endif
#define tell host_tell
#define O_CLOEXEC _O_NOINHERIT
#define O_NOFOLLOW 0
#define O_DIRECTORY 0
#define st_blocks st_size/512
#define F_GETPATH F_GETPATH
enum{F_GETFD=1,F_SETFD,F_GETFL,F_SETFL,F_GETPATH=50,F_FULLFSYNC,F_NOCACHE,F_RDAHEAD,F_PUNCHHOLE,F_PREALLOCATE,FD_CLOEXEC=1,MINCORE_INCORE=1,MINCORE_MODIFIED=4,RENAME_EXCL=4,RENAME_SWAP=2,_CS_DARWIN_USER_TEMP_DIR=1};enum{F_ALLOCATEALL=4,F_ALLOCATECONTIG=2,F_PEOFPOSMODE=3};typedef struct{unsigned fst_flags;int fst_posmode;long long fst_offset,fst_length,fst_bytesalloc;}fstore_t;typedef struct{unsigned fp_flags,reserved;long long fp_offset,fp_length;}fpunchhole_t;
int fcntl(int,int,...);int mincore(const void*,size_t,char*);size_t confstr(int,char*,size_t);int renamex_np(const char*,const char*,unsigned);static inline int getdtablesize(void){return 8192;}static inline int kill(int p,int s){return -1;}
#define S_ISSOCK(m) 0
#define SS_DISABLE 4
unsigned alarm(unsigned s);
// 和苹果的一样，每个参数只算一次：写成最简单的那种，MAX(1,k[i++]) 会多走一格，读到数组外头
#define ONE_OF_(op,a,b,n) ({__typeof__(a) x_##n=(a);__typeof__(b) y_##n=(b);x_##n op y_##n?x_##n:y_##n;})
#define ONE_OF(op,a,b,n) ONE_OF_(op,a,b,n)
#define MIN(a,b) ONE_OF(<,a,b,__COUNTER__)
#define MAX(a,b) ONE_OF(>,a,b,__COUNTER__)
#define S_ISLNK(m) 0
#define lstat w_stat
#define mkdir(p,m) mkdir(p)
#define mkstemps(t,n) mkstemp(t)
// 换掉改名：Unix 的改名会顶掉已有的那个，Windows 自带的不会
int w_rename(const char*,const char*);
// posix_memalign 出来的要能用普通 free 还
void w_free(void*);void *w_realloc(void*,size_t);
#ifndef PORT_WIN_POSIX
#define free w_free
#define rename w_rename
#define realloc w_realloc
#endif
void *memmem(const void*,size_t,const void*,size_t);int mergesort(void*,size_t,size_t,int(*)(const void*,const void*));ssize_t getline(char**,size_t*,FILE*);
static inline struct tm *localtime_r(const time_t *t,struct tm *o){return localtime_s(o,t)?0:o;}static inline struct tm *gmtime_r(const time_t *t,struct tm *o){return gmtime_s(o,t)?0:o;}
#define localtime_r localtime_r
#define gmtime_r gmtime_r
#ifndef ENOATTR
#define ENOATTR 93
#endif
void Sleep_(int ms);
static inline int rand_r(unsigned *s){return (int)((*s=*s*1103515245u+12345u)>>1);}      // Windows 的 C 库没有。只有验证台用（talecheck.h）
uint32_t arc4random(void),arc4random_uniform(uint32_t);void arc4random_buf(void*,size_t);char *realpath(const char*,char*);
static inline const char *w_zone(const struct tm *t){return _tzname[t->tm_isdst>0];}static inline long long w_gmtoff(const struct tm *t){struct tm a=*t;return _mkgmtime(&a)-({struct tm b=*t;mktime(&b);});}
#ifndef timegm
#define timegm _mkgmtime
#endif
int w_memalign(void **p,size_t align,size_t n);
#define posix_memalign w_memalign
int w_usleep(unsigned long long);int w_nanosleep(const struct timespec*,struct timespec*);int w_stat(const char*,void*);
#if defined(_FILE_OFFSET_BITS)&&!defined(__cplusplus)
_Static_assert(sizeof(struct stat)==sizeof(struct _stat64)&&offsetof(struct stat,st_size)==offsetof(struct _stat64,st_size)&&offsetof(struct stat,st_mtime)==offsetof(struct _stat64,st_mtime),"两种 stat 要一样");
#endif

#ifndef PORT_WIN_POSIX
#define usleep w_usleep
#define nanosleep w_nanosleep
#define sleep(s) w_usleep((s)*1000000ull)
#endif
int link(const char*,const char*);int futimens(int,const struct timespec*);
int64_t pread(int fd,void *p,size_t n,int64_t off);int64_t pwrite(int fd,const void *p,size_t n,int64_t off);
// 信号：只有测试和崩溃报告用。处理函数在出事的那条线程上、正常环境里跑，返回就接着原来的地方走，也可以跳走
#ifndef SIGBUS
#define SIGBUS 10
#define SIGTRAP 5
#define SIGALRM 14
#define SIGUSR2 31
#define SIGUSR1 30
#define SIGPIPE 13
#define SIGKILL 9
#endif
enum{BUS_ADRALN=1,SA_SIGINFO=0x40,SA_ONSTACK=1,SA_NODEFER=0x10,SA_RESTART=2,ITIMER_REAL=0};
typedef struct{int si_signo,si_code;void *si_addr;}siginfo_t;
struct sigaction{union{void(*sa_handler)(int);void(*sa_sigaction)(int,siginfo_t*,void*);};int sa_flags,sa_mask;};
typedef int sigset_t;
#define sigaddset(s,n) (*(s)|=1<<(n))
#define pthread_sigmask(how,a,b) 0
#define SIG_UNBLOCK 2
#define sigemptyset(s) (*(s)=0)
#define SIG_IGN ((__p_sig_fn_t)1)
typedef struct{void *ss_sp;size_t ss_size;int ss_flags;}stack_t;
int sigaction(int s,const struct sigaction *a,struct sigaction *old);static inline int sigaltstack(const stack_t *a,stack_t *b){return 0;}
struct itimerval{struct{long tv_sec,tv_usec;}it_interval,it_value;};int setitimer(int which,const struct itimerval *v,struct itimerval *old);
// 跳转点，说明见 port/rt/entry.S
typedef unsigned long long sigjmp_buf[30];int port_set(void *j) __attribute__((returns_twice));__attribute__((noreturn)) void port_jump(void *j,int v);
#define sigsetjmp(j,save) port_set(j)
#define siglongjmp(j,v) port_jump(j,v)
static inline int pause(void){Sleep_(1000);return -1;}
#ifdef __cplusplus
}
#endif
#include <pthread.h>
#ifdef __cplusplus
extern "C"{
#endif
int w_timedwait(pthread_cond_t *c,pthread_mutex_t *m,const struct timespec *t);      // 自带的只精确到一两毫秒，内核出声线程每 4.5 毫秒一等，备料就赶不上
#ifndef PORT_WIN_POSIX
#define pthread_cond_timedwait_relative_np w_timedwait
#endif
double erand48(unsigned short x[3]);
#ifdef __cplusplus
}
#endif
#endif
