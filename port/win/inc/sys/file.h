#pragma once
enum{LOCK_SH=1,LOCK_EX=2,LOCK_NB=4,LOCK_UN=8};
#ifdef __cplusplus
extern "C"
#endif
int flock(int f,int h);
      // 真身在 port/win/apple.c
