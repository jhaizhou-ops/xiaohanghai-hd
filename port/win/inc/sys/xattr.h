#pragma once
#include <errno.h>
#define ENOATTR 93
#include <stddef.h>
#include <sys/types.h>
enum{XATTR_NOFOLLOW=1};static inline ssize_t getxattr(const char *p,const char *n,void *v,size_t z,unsigned o,int f){errno=ENOTSUP;return -1;}static inline int setxattr(const char *p,const char *n,const void *v,size_t z,unsigned o,int f){return 0;}static inline int removexattr(const char *p,const char *n,int f){return 0;}
