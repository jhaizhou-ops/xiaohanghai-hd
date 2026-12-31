// Windows 上的 mmap 一族，实现在 port/win/posix.c
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
enum{PROT_NONE=0,PROT_READ=1,PROT_WRITE=2,PROT_EXEC=4,MAP_SHARED=1,MAP_PRIVATE=2,MAP_FIXED=16,MAP_ANON=0x1000,MAP_ANONYMOUS=0x1000,MAP_NORESERVE=0x40,MAP_JIT=0x800,MADV_FREE=5,MADV_DONTNEED=4,MADV_WILLNEED=3,MADV_SEQUENTIAL=2,MADV_FREE_REUSABLE=7,MADV_FREE_REUSE=8,MS_SYNC=0x10,MS_ASYNC=1,MS_INVALIDATE=2};
#define MAP_FAILED ((void*)-1)
#ifdef __cplusplus
extern "C" {
#endif
void *mmap(void *at,size_t n,int prot,int flags,int fd,int64_t off);int munmap(void *at,size_t n);int mprotect(void *at,size_t n,int prot);int madvise(void *at,size_t n,int how);int msync(void *at,size_t n,int how);int mlock(const void*,size_t);int munlock(const void*,size_t);
#ifdef __cplusplus
}
#endif
