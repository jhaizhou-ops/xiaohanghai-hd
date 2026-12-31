#pragma once
#include <sys/time.h>
struct rusage{struct timeval ru_utime,ru_stime;long ru_maxrss,ru_nvcsw,ru_nivcsw,ru_minflt,ru_majflt;};typedef unsigned long long rlim_t;struct rlimit{unsigned long long rlim_cur,rlim_max;};enum{RUSAGE_SELF=0,RLIMIT_NOFILE=8,RLIMIT_CORE=4,RLIMIT_STACK=3,PRIO_PROCESS=0,PRIO_DARWIN_THREAD=3};static inline int getrusage(int w,struct rusage *r){__builtin_memset(r,0,sizeof *r);return 0;}static inline int getrlimit(int w,struct rlimit *r){r->rlim_cur=r->rlim_max=8192;return 0;}static inline int setrlimit(int w,const struct rlimit *r){return 0;}static inline int setpriority(int a,int b,int c){return 0;}static inline int getpriority(int a,int b){return 0;}
#define RLIM_INFINITY (~0ull)
