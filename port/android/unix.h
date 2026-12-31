// 编安卓版时排在每个文件最前（-include）：补上安卓的 C 库没有、苹果有的那些小东西
#pragma once
#ifndef __ASSEMBLER__
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <malloc.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#undef HZ                                                 /* 系统头里的老常数，和我们的变量撞名 */
#include <sys/mman.h>
#ifdef __cplusplus
extern "C" {
#endif
#define st_mtimespec st_mtim
#define st_atimespec st_atim
#define st_ctimespec st_ctim
#define st_birthtimespec st_ctim
#define malloc_size(p) malloc_usable_size((void*)(p))
#ifndef RENAME_EXCL
enum{RENAME_SWAP=2,RENAME_EXCL=4,F_GETPATH=5050,F_FULLFSYNC,F_NOCACHE,F_RDAHEAD,F_PUNCHHOLE,F_PREALLOCATE,F_ALLOCATECONTIG=2,F_ALLOCATEALL=4,F_PEOFPOSMODE=3,MINCORE_INCORE=1,MINCORE_MODIFIED=4,_CS_DARWIN_USER_CACHE_DIR=65538,_CS_DARWIN_USER_TEMP_DIR=65537,F_GETPROTECTIONCLASS=5063,kAudioUnitSubType_RemoteIO=1919512419};
#endif
typedef struct{unsigned fst_flags;int fst_posmode;off_t fst_offset,fst_length,fst_bytesalloc;}fstore_t;typedef struct{unsigned fp_flags,reserved;off_t fp_offset,fp_length;}fpunchhole_t;
int renamex_np(const char*,const char*,unsigned),clonefile(const char*,const char*,int),a_fcntl(int,int,...);size_t a_confstr(int,char*,size_t);
int pthread_cond_timedwait_relative_np(pthread_cond_t*,pthread_mutex_t*,const struct timespec*);
#define statfs a_statfs                                    /* 苹果的结构，字段不同 */
#define fstatfs a_fstatfs
#define fcntl a_fcntl
#define confstr a_confstr
#define w_malloc_size malloc_usable_size
#define w_stat stat
#define _aligned_malloc(n,a) memalign(a,n)
#define _aligned_free free
#define __stdcall
#define __argc 1
#define __argv (*w_argv())
char ***w_argv(void);int getdtablesize(void),open_dprotected_np(const char*,int,int,int,...);
#ifndef MAP_JIT
#define MAP_JIT 0
#define MAP_NOCACHE 0
#endif
#ifndef MAXPATHLEN
#define MAXPATHLEN 4096
#endif
#ifdef __cplusplus
}
#endif
#endif
