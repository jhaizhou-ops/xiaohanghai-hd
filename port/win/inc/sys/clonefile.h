// 整份克隆：Windows 上老老实实拷（文件、文件夹都行），在 port/win/apple.c
#pragma once
#ifdef __cplusplus
extern "C"
#endif
int clonefile(const char *a,const char *b,int f);
static inline int fclonefileat(int a,int b,const char *c,int f){return -1;}
#define CLONE_NOFOLLOW 1
